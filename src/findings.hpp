// Session trends and longer personal baselines. Older RAM-peak buckets are
// intentionally excluded from the reference distribution.
namespace diagnosis {
struct Distribution {
    int count{},low=-1,mid=-1,high=-1;
    explicit Distribution(std::vector<int> readings){
        count=int(readings.size());if(count<5)return;
        std::sort(readings.begin(),readings.end());
        low=readings[(count-1)/10];mid=readings[(count-1)/2];high=readings[9*(count-1)/10];
    }
    J status()const{return {{"n",count},{"lo",low},{"median",mid},{"hi",high}};}
};
struct Trend {
    template<class Read> static J measure(const std::deque<Point>& history,Read read,int threshold,int margin,std::vector<int> minutes={}){
        bool personal=minutes.size()>=30;
        if(!personal)minutes.clear();
        std::array<std::vector<int>,5> blocks;
        int peaks{},latest=-1;ULONGLONG previous{};
        bool raised=false;
        if(!history.empty()){
            auto now=history.back().t;
            for(auto& row:history){
                auto age=now-row.t;int v=read(row);
                if(v<0||(previous&&row.t-previous>gap)){
                    for(auto& block:blocks)block.clear();
                    raised=false;previous=0;
                }
                latest=v;
                if(v<0)continue;
                if(!personal&&age>=120000)minutes.push_back(v);
                if(age<300000)blocks[4-age/60000].push_back(v);
                if(!raised&&threshold>0&&v>=threshold){++peaks;raised=true;}
                if(raised&&v<threshold-3)raised=false;
                previous=row.t;
            }
        }
        Distribution ref(std::move(minutes));
        int rising{},first=-1,step=-1,n=0;
        for(auto& block:blocks){
            if(block.size()<10){n=rising=0;first=step=-1;continue;}
            auto mid=Distribution(std::move(block)).mid;
            if(first<0)first=mid;
            if(step>=0&&mid>step)++rising;
            step=mid;++n;
        }
        int delta=n>=4?step-first:0;
        bool grew=n>=4&&rising>=n-2&&delta>=margin;
        bool enough=ref.count>=30&&latest>=0;
        string state=latest<0?"missing":grew?"growth":peaks>=3?"repeated":
            threshold>0&&latest>=threshold?"high":peaks>0?"spike":!enough?"short":latest>ref.high+margin?"above":"normal";
        return {{"state",state},{"baseline",ref.status()},{"personal",personal},{"enough",enough},{"current",latest},
            {"delta",delta},{"minutes",n},{"peaks",peaks},{"threshold",threshold}};
    }
};
int bootField(const wstring& xml,const wstring& field){
    auto token=L"Name='"+field+L"'>";
    auto pos=xml.find(token);
    if(pos==wstring::npos){token=L"Name=\""+field+L"\">";pos=xml.find(token);}
    if(pos==wstring::npos)return -1;
    pos+=token.size();
    auto last=xml.find(L'<',pos);
    if(last==wstring::npos||last<=pos||last-pos>8||xml.find_first_not_of(L"0123456789",pos)!=last)return -1;
    return _wtoi(xml.substr(pos,last-pos).c_str());
}
int rebootAfterUpdate(const wstring& xml){
    auto value=bootField(xml,L"BootIsRebootAfterInstall");
    if(value>=0)return value;
    for(auto marker:{L"Name='BootIsRebootAfterInstall'>",L"Name=\"BootIsRebootAfterInstall\">"}){
        auto pos=xml.find(marker);
        if(pos==wstring::npos)continue;
        auto raw=xml.substr(pos+wcslen(marker),6);
        if(!_wcsnicmp(raw.c_str(),L"true<",5))return 1;
        if(!_wcsnicmp(raw.c_str(),L"false<",6))return 0;
    }
    return -1;
}
J loginReadings(){
    J result;
    EVT_HANDLE log=EvtQuery(nullptr,L"Microsoft-Windows-Diagnostics-Performance/Operational",L"*[System[EventID=100]]",
                           EvtQueryChannelPath|EvtQueryReverseDirection);
    if(!log)return nullptr;
    std::vector<int> prior;
    for(int i=0;i<16;i++){
        EVT_HANDLE e{};DWORD count{},used{},props{};
        if(!EvtNext(log,1,&e,100,0,&count))break;
        EvtRender(nullptr,e,EvtRenderEventXml,0,nullptr,&used,&props);
        if(used&&used<131072){
            std::vector<wchar_t> text(used/2+1);
            if(EvtRender(nullptr,e,EvtRenderEventXml,used,text.data(),&used,&props)){
                wstring xml=text.data();
                auto wait=bootField(xml,L"UserLogonWaitDuration");
                if(!i)result={{"serial",bootField(xml,L"SystemBootInstance")},
                    {"updated",rebootAfterUpdate(xml)},{"boot",bootField(xml,L"BootTime")},{"wait",wait},{"post",bootField(xml,L"BootPostBootTime")}};
                else if(wait>=0)prior.push_back(wait);
            }
        }
        EvtClose(e);
    }
    EvtClose(log);
    if(result.is_object())result["before"]=Distribution(std::move(prior)).status();
    return result;
}
// Worker thread, at most once in five minutes while PC Diagnostics is open.
// A missing log or denied channel is unavailable, not a clean bill of health.
J recentIncidents(bool launch){
    const auto channel=launch?L"Microsoft-Windows-Diagnostics-Performance/Operational":L"Application";
    const auto selector=launch?
        L"*[System[EventID=101 and TimeCreated[timediff(@SystemTime) <= 86400000]]]":
        L"*[System[Provider[@Name='Application Hang'] and EventID=1002 and TimeCreated[timediff(@SystemTime) <= 86400000]]]";
    EVT_HANDLE log=EvtQuery(nullptr,channel,selector,EvtQueryChannelPath|EvtQueryReverseDirection);
    if(!log)return nullptr;
    J result=J::array();bool partial=true;
    int skipped=0;
    for(int i=0;i<24;i++){
        EVT_HANDLE e{};DWORD count{},used{},props{};
        if(!EvtNext(log,1,&e,100,0,&count)){
            partial=GetLastError()!=ERROR_NO_MORE_ITEMS;break;
        }
        EvtRender(nullptr,e,EvtRenderEventXml,0,nullptr,&used,&props);
        J entry;
        if(used&&used<131072){
            std::vector<wchar_t> text(used/2+1);
            if(EvtRender(nullptr,e,EvtRenderEventXml,used,text.data(),&used,&props))
                entry=observation::incident(text.data(),launch);
        }
        EvtClose(e);
        if(entry.is_object())result.push_back(std::move(entry));
        else ++skipped;
    }
    EvtClose(log);
    return {{"items",std::move(result)},{"partial",partial},{"skipped",skipped},{"at",graphs::now()}};
}
J volume(){
    wchar_t path[MAX_PATH]{};
    auto len=GetWindowsDirectoryW(path,MAX_PATH);
    if(len<3||len>=MAX_PATH)return nullptr;
    path[3]=0;ULARGE_INTEGER available{},capacity{};
    if(!GetDiskFreeSpaceExW(path,&available,&capacity,nullptr)||!capacity.QuadPart)return nullptr;
    return {{"free",available.QuadPart/1048576},{"total",capacity.QuadPart/1048576}};
}
std::future<J> machineJob;
J hardware;
// An explicit local reference contains only anonymous event timings. We never
// infer the cost of a specific startup source from the aggregate event.
constexpr auto signInKey=L"Airkeep.SignInTiming.v1";
inline bool comparableLogin(const J& v){
    if(!v.is_object())return false;
    for(auto fieldKey:{"serial","wait","post","boot","updated"}){
        if(!v.contains(fieldKey)||!v.at(fieldKey).is_number_integer()||v.at(fieldKey)<0||v.at(fieldKey)>99999999)return false;
    }
    return v.at("serial")>0&&v.at("updated")==0&&v.at("boot")>0;
}
inline J timing(const J& now,const J& saved){
    if(!comparableLogin(saved))return {{"state","empty"},{"available",comparableLogin(now)}};
    if(!comparableLogin(now))return {{"state","unavailable"},{"available",false}};
    int id=now.at("serial"),last=saved.at("serial");
    if(id<=last)return {{"state",id==last?"waiting":"reset"},{"available",id<last}};
    auto deltas=J::object();
    for(auto fieldKey:{"wait","post","boot"})deltas[fieldKey]=now.at(fieldKey).get<int>()-saved.at(fieldKey).get<int>();
    return {{"state","ready"},{"available",true},{"delta",deltas},{"baseline",saved},{"separate",id-last}};
}
J signInReference=load(signInKey,J(nullptr));
void markLogin(const J& request){
    bool erase=request.at("op")=="forget";
    if(!erase)center::require(request.at("op")=="mark"&&hardware.is_object()&&
         comparableLogin(hardware.at("login"))&&hardware.at("login").at("serial")==request.at("serial")&&
         request.at("wait")==hardware.at("login").at("wait"));
    auto copy=J(nullptr);
    if(!erase){
        for(auto fieldKey:{"serial","wait","post","boot","updated"})copy[fieldKey]=hardware.at("login").at(fieldKey);
    }
    auto encoded=erase?wstring():dump(copy);
    storeText(signInKey,encoded);
    center::require(stored(signInKey)==encoded);
    signInReference=std::move(copy);
    modes::status();
}
ULONGLONG nextHardware{},nextLogin{};
void checkMachine(ULONGLONG now){
    if(done(machineJob)){
        try{hardware=machineJob.get();}catch(...){hardware=nullptr;}
    }
    if(!machineJob.valid()&&now>=nextHardware&&primary.visible()&&view==9&&primary.diagnosticScope==0){
        bool first=hardware.is_null()||now>=nextLogin;
        if(first)nextLogin=now+300000;
        auto prior=first?J(nullptr):hardware.at("login");
        nextHardware=now+60000;
        auto delays=first?J(nullptr):hardware.value("delays",J(nullptr));
        auto hangs=first?J(nullptr):hardware.value("hangs",J(nullptr));
        machineJob=std::async(std::launch::async,[first,prior,delays,hangs]{
            return J{{"disk",volume()},{"login",first?loginReadings():prior},
                {"delays",first?recentIncidents(true):delays},{"hangs",first?recentIncidents(false):hangs}};
        });
    }
}
J findings(){
    std::vector<int> ram,cpu;
    if(timeline::enabled){
        auto minute=timeline::minute();
        for(auto& row:timeline::entries){
            auto age=minute-row.at(0).get<long long>();
            if(age<2||age>=120)continue;
            cpu.push_back(row.at(1));ram.push_back(row.at(2));
        }
    }
    auto& h=trace.rows;
    return {{"ram",Trend::measure(h,[](auto& p){return p.ram;},modes::signal().threshold,5,std::move(ram))},
        {"cpu",Trend::measure(h,[](auto& p){return p.cpu;},85,10,std::move(cpu))},
        {"vm",Trend::measure(h,[](auto& p){return p.vm;},0,192)},
        {"applications",timeline::activity.report(timeline::minute())},
        {"pulse",Trend::measure(h,[](auto& p){return p.pulse;},0,32)},{"system",hardware},{"signin",timing(hardware.is_object()?hardware.at("login"):J(nullptr),signInReference)}};
}
}
