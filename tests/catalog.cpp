// Called only while the widget test owns an isolated HKCU. Do not query
// the system WSL list, curl, a real user source, or a working distribution.
void catalogFixtures(){
    namespace c=desk::center;
    using dashboard::J;
    const auto previous=c::feeds;
    c::Lab fakeCatalog;
    assert(!c::lab);
    c::lab=&fakeCatalog;
    const std::string first="https://mirror.invalid/linux.json?token=hidden-marker";
    const std::string other="https://backup.invalid/catalog.json";
    const std::string disabled="https://disabled.invalid";
    const std::string broken="https://broken.invalid";
    const std::string unavailable="https://unavailable.invalid";
    const std::string wrong="https://wrong.invalid";
    auto feed=[](const std::string& u,bool on=true)->J{return {{"url",u},{"on",on}};};
    c::feeds=J::array({feed(first),feed(other),feed(disabled,false),feed(broken),feed(unavailable),feed(wrong),
        feed("https://MIRROR.invalid/linux.json?token=hidden-marker"),nullptr});
    auto normalized=c::validFeeds(c::feeds);
    assert(normalized.size()==6&&normalized.at(2).at("on")==false&&normalized.at(0).at("url")==first);
    assert(c::validFeeds(J::object()).empty()&&c::validFeeds(J::array({nullptr,feed("x"),{{"url",other},{"on",2}}})).empty());
    assert(c::validFeeds(normalized)==normalized);
    auto pkg=[](const char* id,char ch)->J{
        return {{"Name",id},{"FriendlyName","Linux · тест"},
            {"Amd64Url",{{"Url","https://mirror.invalid/fixture.wsl"},{"Sha256","0x"+std::string(64,ch)}}}};
    };
    J one=pkg("Alpha",'a'),two=pkg("Beta",'b');
    J invalid={{"Name","Bad"},{"Amd64Url",J::object()}};
    J manifest={{"ModernDistributions",{{"Samples",J::array({invalid,one})}}}};
    J mirror={{"ModernDistributions",{{"Samples",J::array({one,two})}}}};
    std::atomic<int> calls{},concurrentFetches{},peak{};
    pulse::Handle started(CreateEventW(nullptr,TRUE,FALSE,nullptr));
    assert(started.value);
    int round=0;
    fakeCatalog.catalog=[&](const std::wstring& address)->pulse::Output{
        ++calls;
        const int inUse=++concurrentFetches;
        assert(inUse<=2);
        if(!round){
            if(inUse==2){peak.store(2);SetEvent(started.value);}
            assert(WaitForSingleObject(started.value,4000)==WAIT_OBJECT_0);
        }
        --concurrentFetches;
        if(round==2)return {};
        if(address.empty())return std::vector<std::wstring>{L"NAME   FRIENDLY NAME",L"Demo  Demo distribution",L"Demo  Duplicate"};
        auto url=dashboard::utf(address);
        assert(url!=disabled);
        if(url==first&&(round==1||round==3))return {};
        if(url==broken)return std::vector<std::wstring>{L"{malformed"};
        if(url==unavailable)return {};
        if(url==wrong)return std::vector<std::wstring>{L"{\"ModernDistributions\":{\"Other\":[{\"Name\":\"arm64\"}]}}"};
        assert(url==first||url==other);
        auto data=url==first?manifest:mirror;
        if(round==1)data.at("ModernDistributions").at("Samples").erase(0);
        return std::vector<std::wstring>{dashboard::dump(data)};
    };
    auto refresh=[&]{
        calls=0;c::progress.set("list");
        auto info=c::listOnline(c::feeds);
        assert(calls==6&&concurrentFetches==0&&peak==2&&info.at("sources").size()==9);
        auto state=c::progress.snapshot();
        assert(state.at("checkedFeeds")==6&&state.at("totalFeeds")==6&&state.at("percent")==100);
        c::publishCatalog(info);
        assert(!info.contains("items")&&!info.contains("sources"));
        assert(info.dump().find("hidden-marker")==std::string::npos);
    };
    refresh();
    assert(c::items.size()==3&&c::items[0].at("id")=="Demo"&&c::items[1].at("id")=="Alpha"&&c::items[2].at("id")=="Beta");
    assert(c::sourceStates[1].at("skipped")==1&&c::sourceStates[2].at("available")==1&&c::sourceStates[2].at("matches")==2);
    const char* statuses[]={"ok","ok","ok","disabled","invalid","offline","incompatible","duplicate","invalid"};
    for(size_t i=0;i<std::size(statuses);++i)assert(c::sourceStates.at(i).at("state")==statuses[i]);
    auto copy=c::cached();assert(copy.size()==3&&c::cachedOffline.empty());
    assert(copy.dump().find("hidden-marker")==std::string::npos);
    for(auto& row:copy)assert(!row.contains("sha")&&!row.contains("url")&&row.at("seen")>0);
    round=1;refresh();
    assert(c::items.size()==2&&c::cachedOffline.size()==1&&c::cachedOffline.front().at("id")=="Alpha");
    assert(c::cachedOffline.front().at("seen")==copy.at(1).at("seen"));
    round=2;refresh();
    assert(c::items.empty()&&c::cachedOffline.size()==3);
    c::feeds.at(0)["on"]=false;
    assert(c::cached().size()==2);
    c::feeds.at(0)["on"]=true;
    round=3;refresh();
    assert(c::items.size()==3&&c::items[1].at("source")==other&&c::cachedOffline.empty()&&c::cached().size()==3);
    pulse::storeText(c::cacheKey,LR"([17,{"id":"Broken"}])");
    assert(c::cached().empty());
    pulse::storeText(c::cacheKey,L"[]");
    c::items=c::sourceStates=c::cachedOffline=J::array();c::feeds=previous;c::lab=nullptr;c::progress.set("");
    std::cout<<"Catalog: bounded parallelism, duplicate feeds, malformed records, unavailable sources, disabled entries and view-only fallback passed."<<std::endl;
}
