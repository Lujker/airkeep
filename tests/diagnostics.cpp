// Run the read-only MCP tool in a second process, as it runs for a real
// client. Both processes use volatile settings and test-only mapping names.
int readOptimizationFixture(){
    using dashboard::J;
    namespace api=desk::agent;
    remember(api::accessKey,1);
    api::Session client;
    J init={{"id",1},{"jsonrpc","2.0"},{"method","initialize"},{"params",{{"protocolVersion","2025-11-25"}}}};
    if(client.respond(init).contains("error"))return 1;
    client.respond({{"jsonrpc","2.0"},{"method","notifications/initialized"}});
    auto call=[&](int limit){
        J message={{"id",2},{"jsonrpc","2.0"},{"method","tools/call"},
                   {"params",{{"name","pulse_check_optimization"},{"arguments",{{"threshold",limit}}}}}};
        return J::parse(client.respond(message).at("result").at("content").at(0).at("text").get<std::string>());
    };
    try{
        auto high=call(85),normal=call(95);
        if(!high.at("available").get<bool>()||high.at("reading").at("pulse")!=331||high.at("reading").at("free")!=1200||
           high.at("memory").at("eligible")!=1||normal.at("memory").at("eligible")!=0||
           high.at("sampleToken")!=normal.at("sampleToken")||high.dump().find(".exe")!=std::string::npos)return 2;
    }catch(...){return 3;}
    return 0;
}
void verifyOptimizationReader(){
    wchar_t file[4096]{};
    auto n=GetModuleFileNameW(nullptr,file,4096);assert(n>0&&n<4096);
    auto cmd=L"\""+std::wstring(file)+L"\" --test-optimization-reader "+std::to_wstring(GetCurrentProcessId());
    STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
    assert(CreateProcessW(file,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi));
    CloseHandle(pi.hThread);
    auto state=WaitForSingleObject(pi.hProcess,15000);
    DWORD code=42;
    bool ok=GetExitCodeProcess(pi.hProcess,&code)!=FALSE;
    CloseHandle(pi.hProcess);
    assert(state==WAIT_OBJECT_0&&ok&&code==0);
    std::cout<<"Cross-process read-only MCP optimization snapshot passed"<<std::endl;
}
// Called only with HKCU redirected to the disposable test root.
void checkOptimization(){
    using dashboard::J;
    namespace opt=desk::diagnosis;
    namespace env=desk::modes;
    namespace api=desk::agent;
    auto bad=[](auto operation){try{operation();}catch(...){return true;}return false;};
    opt::Signal rule{85,10,60};
    opt::Trace log;
    auto add=[&](ULONGLONG t,int ram){log.append({t,ram,20,2400,670,160,63,100,430});};
    add(0,87);add(10000,85);add(11000,82);add(12000,87);add(24000,95);
    auto observations=log.report(rule);
    assert(observations["memory"]["episodes"]==1&&observations["memory"]["longest"]==12);
    add(25000,80);add(26000,89);add(36000,89);add(38000,-1);add(40000,96);
    add(65000,91);add(75000,91);
    observations=log.report(rule);
    auto m=observations.at("memory");
    assert(m["episodes"]==3&&m["eligible"]==2&&m["suppressed"]==1&&m["gaps"]==2);
    assert(m["longest"]==12&&m["above"]==42&&m["covered"]==46&&m["seconds"]==75);
    assert(observations["selfAvg"]==1.0&&observations["peakUs"]==430);
    add(75000,66);assert(log.report(rule)["memory"]["episodes"]==2);
    for(int k=0;k<501;k++)add(80000+3000ull*k,75);
    assert(log.rows.size()==301&&log.plot().front()[0]==900000);
    add(100,50);assert(log.rows.size()==1&&!log.report(rule)["memory"]["sufficient"].get<bool>());
    {
        opt::Trace baseline;
        for(int i=0;i<51;++i){
            opt::Point p{};
            p.t=100000+3000ull*i;p.pulse=205;p.cpu=22;
            p.appCpu=i==3?4000:i<11?120:50;
            baseline.append(p);
        }
        auto before=opt::CostWindow::read(baseline,130000),after=opt::CostWindow::read(baseline,250000);
        assert(before.count==11&&before.self==120&&before.spread==0);
        assert(opt::compareCost(before,after)["status"]=="lower");
        assert(opt::compareCost(after,before)["status"]=="higher");
        after.self=112;
        assert(opt::compareCost(before,after)["status"]=="similar");
        after.cpu=55;
        assert(opt::compareCost(before,after)["status"]=="mixed");
        baseline.rows[46].appCpu=-1;
        assert(opt::compareCost(before,opt::CostWindow::read(baseline,250000))["status"]=="missing");
        opt::Comparison timedTest;
        timedTest.begin({130000,70,20,1200});
        timedTest.observe({250000,70,20,1300},&baseline);
        assert(timedTest.state(250000).at("impact").at("status")=="missing");
    }
    {
        J first={{"serial",99},{"boot",24000},{"wait",5400},{"post",8700},{"updated",0}};
        J next=first;
        assert(opt::timing(next,first).at("state")=="waiting");
        next["serial"]=100;next["post"]=4200;
        assert(opt::timing(next,first).at("delta").at("post")==-4500);
        next["updated"]=1;assert(opt::timing(next,first).at("state")=="unavailable");
        next["updated"]=0;next["serial"]=12;assert(opt::timing(next,first).at("state")=="reset");
        next["post"]=-1;assert(!opt::timing(next,J(nullptr)).at("available").get<bool>());
    }
    opt::Comparison c;
    c.begin({100,70,20,1234});c.observe({29999,80,40,400});
    assert(c.state(30000)["checks"][0]["point"].is_null());
    c.observe({30100,77,21,2200});c.observe({125100,80,33,900});
    auto results=c.state(125100).at("checks");
    assert(results[0]["point"]["free"]==2200&&results[1]["actual"]==125);
    c.begin({0,50,5,1000});c.observe({48000,76,15,2340});c.observe({120000,56,22,1950});
    assert(c.missed[0]&&!c.missed[1]&&!c.after[0]&&c.after[1]);
    c.begin({100,50,5,1000});c.observe({31000,-1,-1,-1});
    assert(!c.after[0]&&c.state(45101)["checks"][0]["missed"]==true);
    opt::Trial trial;
    assert(!trial.begin(100,20,5)&&!trial.begin(100,15,4)&&!trial.begin(100,5,5,-2));
    assert(trial.begin(100,5,5)&&trial.delay(2,100)==5&&trial.delay(6,100)==6&&trial.delay(2,300100)==2);
    assert(!trial.begin(200,5,10)&&trial.clear()&&!trial.clear()&&trial.serial==2);
    J copy=env::data;
    assert(!copy.contains("cooldown")&&env::valid(copy)&&env::signal().cooldown==900);
    copy["cooldown"]=60;assert(env::valid(copy));
    for(auto invalid:J::array({20,3601,90.5,true,"60",nullptr})){copy["cooldown"]=invalid;assert(!env::valid(copy));}
    auto old=stored(env::storage),savedPrefs=stored(L"Desktop.v1");
    auto oldRate=desk::interval;desk::interval=2;
    auto trialArgs=[](int n,int pace){
        return J{{"op","trial"},{"index",n},{"pace",pace},{"minutes",5},{"serial",opt::trial.serial},
                 {"active",env::active()},{"rev",env::data.at("rev")}};
    };
    desk::busy=true;
    auto slow=trialArgs(-1,5);
    try{env::handle(slow);assert(false);}catch(const desk::Prompt& q){desk::accepted=q.text;}
    assert(!opt::trial.active()&&stored(env::storage)==old);
    env::handle(slow);
    assert(opt::trial.active()&&env::refresh(2)==5&&stored(L"Desktop.v1")==savedPrefs);
    assert(!env::canStartTrial(slow)&&bad([]{env::handle({{"op","undoTrial"},{"serial",0}});}));
    env::handle({{"op","undoTrial"},{"serial",opt::trial.serial}});
    assert(!opt::trial.active()&&env::refresh(2)==2&&!env::canStartTrial(slow));
    env::startTrial(trialArgs(-1,5),true);
    J retain={{"op","keepTrial"},{"serial",opt::trial.serial}};
    try{env::handle(retain);assert(false);}catch(const desk::Prompt& q){desk::accepted=q.text;}
    assert(stored(L"Desktop.v1")==savedPrefs&&opt::trial.active());
    auto edited=dashboard::load(L"Desktop.v1",J::object());
    edited["interval"]=7;
    storeText(L"Desktop.v1",dashboard::dump(edited));
    assert(bad([&]{env::handle(retain);})&&opt::trial.active());
    assert(dashboard::load(L"Desktop.v1",J::object())["interval"]==7);
    storeText(L"Desktop.v1",savedPrefs);
    try{env::handle(retain);}catch(const desk::Prompt& q){desk::accepted=q.text;env::handle(retain);}
    assert(!opt::trial.active()&&desk::interval==5);
    assert(dashboard::load(L"Desktop.v1",J::object()).at("interval")==5);
    assert(bad([&]{env::handle(retain);}));
    storeText(L"Desktop.v1",savedPrefs);desk::interval=2;
    desk::cadence.select(0,GetTickCount64());
    assert(!env::canStartTrial(trialArgs(30,0))&&!env::canStartTrial(trialArgs(0,0)));
    env::startTrial(trialArgs(4,0),true);assert(env::active()==4&&stored(env::storage)==old);
    env::nextCheck=0;env::pollModes(GetTickCount64());
    assert(opt::trial.active()&&env::active()==4);
    opt::trial.until=GetTickCount64();env::nextCheck=0;env::pollModes(GetTickCount64());
    assert(!opt::trial.active()&&stored(env::storage)==old&&env::active()==0&&env::temporary<0);
    env::startTrial(trialArgs(4,0),true);
    env::change(2);env::endTrial(true);
    assert(!opt::trial.active()&&env::active()==2&&env::initialState()["active"]==2);
    env::change(0);old=stored(env::storage);
    auto now=GetTickCount64();
    opt::trace={};opt::comparison={};
    for(int k=0;k<31;k++)opt::trace.append({now-(30-k)*3000ull,92,42,1200,820,331,71,34,1320});
    opt::comparison.begin(opt::trace.rows.front());
    opt::comparison.observe(opt::trace.rows[10]);
    opt::share(now);assert(!opt::publisher&&api::accessLevel()==0);
    remember(api::accessKey,1);opt::share(now);
    verifyOptimizationReader();
    auto check=[](J args){return api::invoke("pulse_check_optimization",args,api::accessLevel());};
    auto data=check(J::object());
    assert(data.at("available")==true&&data.at("queued")==false);
    assert(data["memory"]==opt::trace.report(env::signal())["memory"]&&data["memory"]["eligible"]==1);
    assert(data["comparison"]["checks"][0]["point"]["free"]==1200);
    assert(check({{"threshold",95}})["memory"]["episodes"]==0&&bad([&]{check({{"threshold",256}});}));
    assert(bad([&]{check({{"cooldown","10"}});})&&bad([&]{check({{"action","trial"}});}));
    assert(data.dump().find(".exe")==std::string::npos&&!data.contains("profiles"));
    opt::Snapshot frame;
    assert(opt::receive(frame)&&!opt::validShared(frame,now+12001));
    frame.count=346;assert(!opt::validShared(frame,now));
    if(now>opt::period){
        opt::trace.rows.push_front({now-opt::period-1,36});
        opt::share(now);
        assert(opt::receive(frame)&&frame.count==31);
        opt::trace.rows.pop_front();
    }
    InterlockedIncrement(&opt::publisher->sequence);assert(!opt::receive(frame));InterlockedIncrement(&opt::publisher->sequence);
    auto prepare=[&](std::string id,bool start){
        auto assessment=check(J::object());
        J req={{"action",start?"trial":"undoTrial"},{"revision",api::stamp()},{"sampleToken",assessment.at("sampleToken")},{"requestId",id}};
        if(start){req["minutes"]=5;req["pace"]=5;}return req;
    };
    auto submit=[](const J& request){return api::invoke("pulse_propose_optimization",request,api::accessLevel());};
    auto query=prepare("trial-limited",true);
    assert(bad([&]{submit(query);}));remember(api::accessKey,2);
    assert(bad([&]{submit(query);}));remember(api::runKey,1);
    for(auto invalid:J::array({4,6,9,25,"10",nullptr})){
        auto item=query;item["pace"]=invalid;assert(bad([&]{submit(item);}));
    }
    auto injected=query;injected["command"]="noop";assert(bad([&]{submit(injected);}));
    assert(stored(api::boxKey).empty()&&!opt::trial.active());
    desk::Surface fixture;fixture.ready=true;
    auto accept=[&](const J& req){
        auto before=opt::trial.serial;
        auto pending=submit(req);assert(pending["queued"]==true&&pending["applied"]==false);
        J confirm={{"cmd","agent"},{"op","confirmAction"},{"token",env::token("d",dashboard::utf(stored(api::boxKey)))}};
        try{fixture.dispatch(confirm);assert(false);}catch(const desk::Prompt& q){desk::accepted=q.text;}
        assert(!stored(api::boxKey).empty()&&before==opt::trial.serial);
        fixture.dispatch(confirm);assert(stored(api::boxKey).empty()&&before+1==opt::trial.serial);
    };
    accept(query);assert(opt::trial.active()&&opt::trial.requested&&env::refresh(2)==5);
    assert(bad([&]{submit(query);}));
    auto cancel=prepare("trial-revert",false);accept(cancel);
    assert(!opt::trial.active()&&env::refresh(2)==2&&env::active()==0&&stored(env::storage)==old);
    auto stale=query;stale["requestId"]="stale-trial";assert(bad([&]{submit(stale);}));
    env::startTrial(trialArgs(-1,5),true);opt::share(GetTickCount64());
    assert(bad([&]{submit(prepare("trial-owned-by-human",false));}));env::endTrial(true);
    opt::share(GetTickCount64());
    submit(prepare("trial-revoked",true));assert(!stored(api::boxKey).empty());
    api::handle({{"op","requests"},{"on",false}});assert(stored(api::boxKey).empty()&&!opt::trial.active());
    api::handle({{"op","access"},{"level",0}});assert(!opt::publisher&&!opt::receive(frame));
    assert(stored(L"Desktop.v1")==savedPrefs&&stored(env::storage)==old);
    desk::busy=false;desk::interval=oldRate;opt::comparison={};opt::trace={};
    std::cout<<"Optimization, gap handling, 30/120s comparison, expiry, manual priority, MCP review and revocation passed"<<std::endl;
}
int checkOptimizationCases(){
    using dashboard::J;
    namespace opt=desk::diagnosis;
    try{
        std::string line;
        while(std::getline(std::cin,line)){
            if(line.size()>60000)return 2;
            auto in=J::parse(line);
            opt::Trace log;
            opt::Signal rule{in.at("threshold"),in.at("duration"),in.at("cooldown")};
            if(!rule.valid())return 2;
            for(auto& row:in.at("series"))log.append({1000000ull-row.at(0).get<ULONGLONG>(),row.at(1)});
            std::cout<<log.report(rule).at("memory").dump()<<std::endl;
        }
        return 0;
    }catch(...){return 3;}
}
