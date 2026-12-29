// Optional, session-local numeric snapshot for the separate stdio process.
// The publisher exists only while MCP is enabled. Never consume a shared
// reading as permission to act. The desktop rechecks every live setting.
namespace diagnosis {
struct Snapshot {
    static constexpr DWORD version=0x50553131;
    DWORD magic{};
    ULONGLONG updated{},session{},serial{},until{};
    int rate{},index{},pace{},requested{},count{},revision{};
    Signal rule{};
    Point points[301]{};
    Point before{},after[2]{};
};
static_assert(std::is_trivially_copyable_v<Snapshot>);
struct Shared {volatile LONG sequence;Snapshot payload;};
Handle mapping;
Shared* publisher{};
ULONGLONG session{};
wstring channelName(DWORD pid){
#ifdef PULSE_TEST
    return L"Local\\PulseTestDiagnostics-"+std::to_wstring(pid);
#else
    return L"Local\\PulseDiagnostics-v1-"+std::to_wstring(pid);
#endif
}
void disconnect(){
    if(publisher){
        InterlockedIncrement(&publisher->sequence);
        ZeroMemory(&publisher->payload,sizeof(Snapshot));
        InterlockedIncrement(&publisher->sequence);
        UnmapViewOfFile(publisher);publisher=nullptr;
    }
    mapping.reset();
    session=0;
}
void share(ULONGLONG now){
    if(!agent::accessLevel()){if(publisher)disconnect();return;}
    if(!publisher){
        auto id=channelName(GetCurrentProcessId());
        mapping.value=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Shared),id.c_str());
        if(!mapping.value||GetLastError()==ERROR_ALREADY_EXISTS){mapping.reset();return;}
        publisher=static_cast<Shared*>(MapViewOfFile(mapping.value,FILE_MAP_WRITE,0,0,sizeof(Shared)));
        if(!publisher){mapping.reset();return;}
        FILETIME birth{};GetSystemTimeAsFileTime(&birth);
        session=uint64_t(birth.dwHighDateTime)<<32|birth.dwLowDateTime;
    }
    auto& out=publisher->payload;
    InterlockedIncrement(&publisher->sequence);
    out.magic=Snapshot::version;out.updated=now;out.rule=modes::signal();
    out.session=session;out.serial=trial.serial;out.until=trial.until;out.pace=trial.seconds;
    out.rate=modes::regularRate(interval);out.index=modes::active();out.requested=trial.requested;
    out.revision=modes::data.at("rev");
    int n=0;
    // Confirmation and cancellation can publish between regular samples.
    // Do not let a single point just past 15 minutes invalidate the snapshot.
    for(auto& row:trace.rows)if(row.t<=now&&now-row.t<=period&&n<301)out.points[n++]=row;
    if(out.count>n)std::fill(out.points+n,out.points+std::min(out.count,301),Point{});
    out.count=n;
    out.before=comparison.open?comparison.start:Point{};
    for(int k=0;k<2;k++)out.after[k]=comparison.open&&comparison.after[k]?*comparison.after[k]:Point{};
    InterlockedIncrement(&publisher->sequence);
}
bool validShared(const Snapshot& value,ULONGLONG now){
    if(value.magic!=Snapshot::version||!value.session||value.updated>now||now-value.updated>12000||
       value.count<1||value.count>301||!value.rule.valid()||value.rate<1||value.rate>60||
       value.index<0||value.index>23||value.revision<0||(value.until&&value.until<=now))return false;
    ULONGLONG previous{};
    for(int i=0;i<value.count;++i){
        auto& p=value.points[i];
        if(p.t<=previous||p.t>value.updated||value.updated-p.t>period||p.ram< -1||p.ram>100||
           p.cpu< -1||p.cpu>100||p.appCpu< -1||p.appCpu>10000||p.cost< -1||p.cost>60000000)return false;
        previous=p.t;
    }
    return previous&&now-previous<=gap;
}
#ifdef PULSE_TEST
DWORD fixturePublisher{};
#endif
bool receive(Snapshot& value){
    if(!agent::accessLevel())return false;
    DWORD pid{};
#ifdef PULSE_TEST
    pid=fixturePublisher?fixturePublisher:GetCurrentProcessId();
#else
    auto owner=FindWindowW(panelClass,L"WSL Pulse");
    if(!owner||!GetWindowThreadProcessId(owner,&pid))return false;
#endif
    Handle sourceMap(OpenFileMappingW(FILE_MAP_READ,FALSE,channelName(pid).c_str()));
    if(!sourceMap.value)return false;
    auto source=static_cast<const Shared*>(MapViewOfFile(sourceMap.value,FILE_MAP_READ,0,0,sizeof(Shared)));
    if(!source)return false;
    bool ok=false;
    for(int i=0;i<3&&!ok;++i){
        auto a=source->sequence;
        if(!a||(a&1))continue;
        MemoryBarrier();
        memcpy(&value,&source->payload,sizeof(value));
        MemoryBarrier();
        ok=a==source->sequence;
    }
    UnmapViewOfFile(source);
    return ok&&validShared(value,GetTickCount64())&&agent::accessLevel()>0;
}
} // namespace diagnosis
namespace diagnosis {
string revision(const Snapshot& values){
    return modes::token("s",J::array({values.session,values.serial,values.rate,values.index,values.revision}));
}
string liveRevision(){
    return modes::token("s",J::array({session,trial.serial,modes::regularRate(interval),modes::active(),modes::data.at("rev")}));
}
J check(const J& args){
    using center::require;
    require(args.is_object());
    for(auto& [keyName,v]:args.items()){
        if(keyName=="threshold")require(modes::integer(v,50,99));
        else if(keyName=="duration")require(modes::integer(v,10,600));
        else if(keyName=="cooldown")require(modes::integer(v,60,3600));
        else require(false);
    }
    Snapshot value;
    if(!receive(value))return {{"available",false},{"queued",false}};
    auto rule=value.rule;
    rule.threshold=args.value("threshold",rule.threshold);
    rule.duration=args.value("duration",rule.duration);
    rule.cooldown=args.value("cooldown",rule.cooldown);
    Trace local;
    for(int k=0;k<value.count;k++)local.append(value.points[k]);
    Comparison compare;
    if(value.before.t){
        compare.begin(value.before);
        for(auto& p:value.after)if(p.t>=value.before.t)compare.observe(p,&local);
    }
    auto now=GetTickCount64();
    auto result=local.report(rule);
    result["available"]=true;result["queued"]=false;result["reading"]=figures(local.rows.back());
    result["ageMs"]=now-local.rows.back().t;result["sampleToken"]=revision(value);
    result["comparison"]=compare.state(now);
    result["trial"]={{"active",value.until!=0},{"seconds",value.pace},{"normal",value.rate},
        {"left",value.until>now?(value.until-now+999)/1000:0},{"requested",value.requested==1}};
    return result;
}
J proposal(const J& args){
    using center::require;
    require(agent::canRequest()&&args.at("revision")==agent::stamp()&&library::validName(args.at("requestId")));
    Snapshot v;
    require(receive(v)&&args.at("sampleToken")==revision(v));
    bool start=args.at("action")=="trial";
    require(start||args.at("action")=="undoTrial");
    J result={{"operation",args.at("action")},{"id",args.at("requestId")},{"serial",v.serial},
        {"rev",v.revision},{"active",v.index},{"index",-1},{"sampleToken",args.at("sampleToken")}};
    if(start){
        require(!v.until&&args.size()==6&&modes::integer(args.at("minutes"),5,60)&&modes::integer(args.at("pace"),5,10));
        Trial test;
        require(test.begin(GetTickCount64(),args.at("minutes"),args.at("pace"))&&test.seconds>v.rate);
        result["pace"]=test.seconds;result["minutes"]=args.at("minutes");
    }else require(args.size()==4&&v.until&&v.requested==1&&v.pace>0);
    return result;
}
void review(const J& draft){
    using center::require;
    require(agent::canRequest()&&draft.at("sampleToken")==liveRevision()&&session);
    bool start=draft.at("operation")=="trial";
    if(start){
        require(modes::canStartTrial(draft));
        require(approve(wstring(L"MCP\n")+modes::describeTrial(draft)));
        modes::startTrial(draft,true);trial.requested=true;
    }else{
        require(draft.at("operation")=="undoTrial"&&trial.active()&&trial.requested&&trial.seconds);
        require(approve(tr(L"End the temporary refresh requested by MCP?",L"Отменить временный интервал обновления, запрошенный через MCP?")));
        modes::endTrial(false);
    }
    share(GetTickCount64());
}
} // namespace diagnosis
