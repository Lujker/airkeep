// One Microsoft list and at most eight user-selected sources. The stable
// ordering of sources also determines which copy of a package wins.
constexpr auto cacheKey=L"CatalogCache.v1";
J cachedOffline=J::array(),sourceStates=J::array();
string sourceLabel(const string& url){
    auto repo=repository(url);
    return repo.empty()?url.substr(0,url.find_first_of("?#")):repo;
}
string sourceKey(string url){
    // GitHub owner/repository names are case insensitive. Do not lowercase
    // case-sensitive paths or query strings of ordinary HTTPS manifests.
    auto edge=repository(url).empty()?url.find_first_of("/?",8):string::npos;
    for(size_t i=0;i<std::min(edge,url.size());++i)url[i]=char(tolower(static_cast<unsigned char>(url[i])));
    return url;
}
// Never expose malformed old configuration to the editor. Recovery is
// read-only, and editing still requires every submitted row to be valid.
J validFeeds(const J& input){
    J result=J::array();
    if(!input.is_array())return result;
    std::set<string> unique;
    for(const auto& row:input)try{
        if(result.size()>=8)break;
        const auto url=row.at("url").get<string>();
        if(!row.at("on").is_boolean()||!https(wide(url))||!unique.insert(sourceKey(url)).second)continue;
        result.push_back({{"url",url},{"on",row.at("on")}});
    }catch(const std::exception&){continue;}
    return result;
}
struct CatalogSource {
    int index=-1;
    string url,status="pending";
    int rejected{};
    J rows=J::array();
    string label()const{return index<0?"WSL":sourceLabel(url);}
};
Output readCatalogSource(const wstring& url){
#ifdef PULSE_TEST
    if(lab)return lab->catalog?lab->catalog(url):Output{};
#endif
    if(url.empty())return capture(systemFile(L"wsl.exe"),L"wsl.exe --list --online",true,false,35000);
    return capture(systemFile(L"curl.exe"),L"curl.exe -q -fsSL --proto =https --proto-redir =https --max-time 15 --max-filesize 1048576 "+quotedArg(url),true,true,20000);
}
void parseMicrosoft(CatalogSource& src,const std::vector<wstring>& data){
    for(auto& line:data){
        std::wistringstream in(line);wstring id,title;
        if(!(in>>id)||id==L"NAME"||!bootName(id))continue;
        std::getline(in>>std::ws,title);
        if(title.empty()||title.size()>240||line.find(L"  ")==wstring::npos)continue;
        src.rows.push_back({{"id",utf(id)},{"title",utf(title)},{"source","WSL"}});
        if(src.rows.size()==500)break;
    }
}
void parseCatalog(CatalogSource& src,const J& document){
    for(const auto& hint:suggestions)if(api(hint)==src.url){
        src.rows.push_back(releaseImage(hint,document));return;
    }
    auto repo=repository(src.url);
    if(!repo.empty()){
        src.rows=communityImages(repo,document);return;
    }
    const auto& manifest=document.at("ModernDistributions");require(manifest.is_object());
    for(const auto& group:manifest)if(group.is_array())for(const auto& row:group){
        if(src.rows.size()>=500)return;
        if(!row.contains("Amd64Url"))continue;
        try{
            const auto& x64=row.at("Amd64Url");
            auto id=wide(row.at("Name")),link=wide(x64.at("Url")),sha=wide(x64.at("Sha256"));
            if(sha.starts_with(L"0x"))sha.erase(0,2);
            require(bootName(id)&&https(link)&&checksum(sha));
            auto title=row.value("FriendlyName",utf(id));
            // Never cut an encoded character in half or display control characters.
            if(title.empty()||title.size()>560||title.find_first_of("\n\r\t")!=string::npos||title.find('\0')!=string::npos)title=utf(id);
            src.rows.push_back({{"id",utf(id)},{"title",title},{"source",src.url},{"url",utf(link)},{"sha",utf(sha)}});
        }catch(const std::exception&){++src.rejected;}
    }
}
void requestCatalog(CatalogSource& src){
    try{
        auto data=readCatalogSource(wide(src.url));
        if(!data){src.status="offline";return;}
        if(src.index<0)parseMicrosoft(src,*data);
        else{
            string raw;
            for(const auto& line:*data){
                raw+=utf(line);raw+='\n';
                require(raw.size()<=1100000);
            }
            // Bound nesting before allocating a deep manifest.
            auto doc=J::parse(raw,[](int depth,J::parse_event_t,J&){require(depth<=40);return true;});
            parseCatalog(src,doc);
        }
        src.status=src.rows.empty()?(src.rejected?"invalid":"incompatible"):"ok";
    }catch(const std::exception&){src.rows=J::array();src.status="invalid";}
}
J listOnline(const J& urls){
    std::vector<CatalogSource> requests(1);
    std::set<string> seen;
    if(urls.is_array())for(const auto& feed:urls){
        if(requests.size()>=9)break;
        auto& src=requests.emplace_back();
        src.index=int(requests.size())-2;
        try{
            src.url=feed.at("url").get<string>();
            require(https(wide(src.url)));
            if(!feed.at("on").get<bool>())src.status="disabled";
            else if(!seen.insert(sourceKey(src.url)).second)src.status="duplicate";
        }catch(const std::exception&){src.url.clear();src.status="invalid";}
    }
    // A single slow source must not postpone all others. Two readers at
    // most, including the thread which already owns this operation.
    int n=int(std::count_if(requests.begin(),requests.end(),[](auto& x){return x.status=="pending";}));
    progress.catalog(0,n);
    std::atomic<size_t> cursor{};
    std::atomic<int> completed{};
    auto collect=[&]{
        for(;;){
            size_t i=cursor.fetch_add(1);
            if(i>=requests.size())return;
            auto& src=requests[i];if(src.status!="pending")continue;
            requestCatalog(src);progress.catalog(++completed,n);
        }
    };
    std::future<void> other;
    if(n>1)other=std::async(std::launch::async,collect);
    collect();
    if(other.valid())other.get();
    J entries=J::array(),errors=J::array(),summaries=J::array();
    for(auto& src:requests){
        if(src.status!="ok"&&src.status!="disabled"&&src.status!="duplicate")errors.push_back(src.label());
        for(auto& image:src.rows){
            image["slot"]=src.index;
            entries.push_back(std::move(image));
        }
    }
    auto unique=uniqueImages(entries);
    for(const auto& src:requests){
        auto count=std::count_if(unique.begin(),unique.end(),[&](const auto& x){return x.at("slot")==src.index;});
        summaries.push_back({{"slot",src.index},{"state",src.status},{"available",count},
                             {"skipped",src.rejected},{"matches",src.rows.size()}});
    }
    return {{"ok",!unique.empty()},{"items",std::move(unique)},{"errors",errors},{"sources",summaries}};
}
// Offline rows are display data only. Do not copy URLs, query strings,
// digests or any install parameters to the cache. Filter disabled sources
// even when migrating an older cache or handling an interrupted save.
J cached(){
    J out=J::array();
    auto list=load(cacheKey,J::array());
    if(!list.is_array()||list.size()>500)return out;
    for(const auto& row:list)try{
        string id=row.at("id"),title=row.at("title"),origin=sourceLabel(row.at("source").get<string>());
        if(!bootName(wide(id))||title.empty()||title.size()>960||origin.empty())continue;
        int slotId=-1;
        if(origin!="WSL"){
            bool match=false;
            for(size_t i=0;i<feeds.size();++i){
                const auto& f=feeds.at(i);
                if(f.at("on")==true&&sourceLabel(f.at("url").get<string>())==origin&&row.value("slot",int(i))==int(i)){
                    slotId=int(i);match=true;break;
                }
            }
            if(!match)continue;
        }else if(row.value("slot",-1)!=-1)continue;
        out.push_back({{"id",id},{"title",title},{"source",origin},{"slot",slotId},{"seen",row.value("seen",0LL)}});
    }catch(const std::exception&){continue;}
    return out;
}
void publishCatalog(J& result){
    sourceStates=result.value("sources",J::array());
    result.erase("sources");
    items=J::array();
    if(result.contains("items"))items=std::move(result.at("items"));
    result.erase("items");
    auto prior=cached();
    cachedOffline=J::array();
    J summaryList=J::array();
    std::set<std::pair<string,string>> listedPackages;
    const auto now=graphs::now();
    for(const auto& x:items){
        listedPackages.emplace(x.at("id").get<string>(),x.at("title").get<string>());
        summaryList.push_back({{"id",x.at("id")},{"title",x.at("title")},
            {"source",sourceLabel(x.at("source").get<string>())},{"slot",x.at("slot")},{"seen",now}});
    }
    for(const auto& row:prior){
        if(summaryList.size()>=500)break;
        const auto slotId=row.at("slot").get<int>();
        auto status=std::find_if(sourceStates.begin(),sourceStates.end(),[&](const auto& rec){return rec.at("slot")==slotId;});
        if(status!=sourceStates.end()&&status->at("state")!="offline"&&status->at("state")!="invalid")continue;
        if(!listedPackages.emplace(row.at("id").get<string>(),row.at("title").get<string>()).second)continue;
        cachedOffline.push_back(row);summaryList.push_back(row);
    }
    auto text=dump(summaryList);
    if(text.size()<360000)storeText(cacheKey,text);
    else storeText(cacheKey,L"[]");
}
