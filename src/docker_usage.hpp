// Read-only usage is opt-in. The command format only requests public counters.
// Avoid loading container command lines, labels, mount points or environment.
namespace usage {
constexpr auto summary=L"system df --format \"{{.Type}}|{{.TotalCount}}|{{.Active}}|{{.Size}}|{{.Reclaimable}}\"";
constexpr auto details=L"system df --verbose --format \"{{range .Images}}I|{{.ID}}|{{.SharedSize}}|{{.UniqueSize}}|{{.Containers}}{{println}}{{end}}{{range .Volumes}}V|{{.Name}}|{{.Links}}|{{.Size}}{{println}}{{end}}{{range .BuildCache}}B|{{.ID}}|{{.CacheType}}|{{.Size}}|{{.UsageCount}}|{{.Shared}}{{println}}{{end}}\"";
std::vector<string> split(const wstring& line){
    if(line.size()>720)return {};
    std::vector<string> items;
    std::wistringstream data(line);
    for(wstring field;std::getline(data,field,L'|');){
        if(field.empty()||field.size()>255||items.size()>6)return {};
        for(wchar_t c:field)if(c<32||c>126)return {};
        items.push_back(utf(field));
    }
    return items;
}
J report(const Output& mainRows,const Output& verbose){
    J result={{"groups",J::array()},{"layers",J::array()},{"data",J::array()},{"build",J::array()}};
    if(mainRows)for(const auto& line:*mainRows){
        auto v=split(line);if(v.size()!=5)continue;
        if(!flow::graphOps::oneOf(v[0],{"Images","Containers","Local Volumes","Build Cache"}))continue;
        result["groups"].push_back({{"type",v[0]},{"total",v[1]},{"active",v[2]},{"size",v[3]},{"estimate",v[4]}});
        if(result["groups"].size()>=4)break;
    }
    if(!verbose){result["incomplete"]=true;return result;}
    for(const auto& line:*verbose){
        auto v=split(line);
        if(v.empty())continue;
        if(v.size()==5&&v[0]=="I"){
            auto id=wide(v[1]);
            if(id.starts_with(L"sha256:"))id.erase(0,7);
            if(!containerId(id)){result["incomplete"]=true;continue;}
            if(result["layers"].size()<750)result["layers"].push_back({{"id","sha256:"+utf(id)},{"shared",v[2]},
                {"unique",v[3]},{"refs",v[4]}});
            else result["incomplete"]=true;
        }else if(v.size()==4&&v[0]=="V"){
            if(result["data"].size()<750)result["data"].push_back({{"name",v[1]},{"refs",v[2]},{"size",v[3]}});
            else result["incomplete"]=true;
        }else if(v.size()==6&&v[0]=="B"){
            if(result["build"].size()<500)result["build"].push_back({{"id",v[1]},{"kind",v[2]},{"size",v[3]},
                {"uses",v[4]},{"shared",v[5]}});
            else result["incomplete"]=true;
        }else result["incomplete"]=true;
    }
    return result;
}
template<class Query>
J check(const J& input,Query& query){
    // Strict validation before even preparing a filter argument.
    auto action=input.at("action").get<string>();
    dockerChange(input);
    if(!action.starts_with("remove"))return {{"allowed",true}};
    auto target=wide(input.at("resource"));
    wstring selector=action=="removeVolume"?L"volume=":action=="removeImage"?L"ancestor=":L"network=";
    auto users=query(L"container ls --all --no-trunc --quiet --filter "+selector+target);
    if(!users)return {{"allowed",false},{"reason","unavailable"}};
    if(!users->empty())return {{"allowed",false},{"reason","used"},{"refs",users->size()}};
    if(action=="removeVolume"){
        auto info=query(L"volume inspect --format \"{{.Name}}|{{.Driver}}|{{.Scope}}|{{.CreatedAt}}\" "+target);
        if(!info||info->size()!=1)return {{"allowed",false},{"reason","unavailable"}};
        auto v=split(info->front());
        if(v.size()!=4||v[0]!=utf(target)||v[1]!="local"||v[2]!="local"||v[3].size()<10||v[3].starts_with("0001-"))
            return {{"allowed",false},{"reason","unavailable"}};
        return {{"allowed",true},{"proof",modes::token("v",v)}};
    }
    if(action=="removeNetwork"){
        auto info=query(L"network inspect --format \"{{.Name}}|{{.Scope}}|{{len .Containers}}\" "+target);
        if(!info||info->size()!=1)return {{"allowed",false},{"reason","unavailable"}};
        auto v=split(info->front());
        if(v.size()!=3||v[1]!="local"||v[2]!="0"||flow::graphOps::oneOf(v[0],{"none","host","bridge","ingress","docker_gwbridge"}))
            return {{"allowed",false},{"reason","protected"}};
    }
    return {{"allowed",true}};
}
} // namespace usage
