// Deterministic fixtures plus one read-only cross-check on this test process.
#include "air-power.cpp"
#include "chronicle.cpp"
#include "inbox.cpp"
#include "findings.cpp"
#include "scenes.cpp"
int efficiencyTests(){
    powerPlanChecks();
    chronicleTests();inboxTests();findingTests();sceneTests();
    {
        desk::CloseReview review;using Act=desk::CloseReview::Action;
        assert(review.reply(0,0,"clean")==Act::Stay);
        auto id=review.ask(200);
        assert(review.reply(300,id,"discard")==Act::Stay);
        assert(review.reply(301,id,"clean")==Act::Stay);
        id=review.ask(500);
        assert(review.reply(600,id,"review")==Act::Stay&&!review.timeOut(5000));
        assert(review.reply(5500,id,"discard")==Act::Release);
        assert(review.reply(5501,id,"discard")==Act::Stay);
        id=review.ask(5700);
        assert(review.reply(5800,id,"review")==Act::Stay);
        auto next=review.ask(5900);
        assert(review.reply(5950,id,"discard")==Act::Stay);
        assert(review.reply(5970,next,"clean")==Act::Release);
        id=review.ask(6100);
        assert(review.reply(9100,id,"clean")==Act::Minimize);
        id=review.ask(10000);review.reset();
        assert(review.reply(10001,id,"clean")==Act::Stay);
        id=review.ask(12000);
        assert(!review.timeOut(14999)&&review.timeOut(15000));
        assert(review.reply(15001,id,"clean")==Act::Stay);
    }
    {
        desk::IdleView v;
        assert(!v.ask(0,true)&&!v.ask(350000,true));
        v.allowed=true;
        assert(!v.ask(1,true)&&!v.ask(300000,true));
        auto n=v.ask(300001,true);
        assert(n&&!v.accept(304001,n,true,true)&&!v.accept(304002,n,true,true));
        assert(!v.ask(340000,true));
        auto m=v.ask(360001,true);
        assert(m&&m!=n&&!v.accept(360002,n,true,true));
        assert(!v.accept(360003,m,false,true)&&!v.accept(360004,m,true,true));
        n=v.ask(420001,true);
        assert(n&&!v.accept(420002,n,true,false));
        n=v.ask(480001,true);v.cancel();
        assert(n&&!v.accept(480002,n,true,true));
        assert(!v.ask(490000,true)&&!v.ask(780000,false)&&!v.ask(790000,true));
        n=v.ask(1090000,true);assert(n&&v.accept(1090001,n,true,true));
        assert(!v.accept(1090002,n,true,true));
        v.configure(true,1);
        assert(!v.ask(1100000,true)&&!v.ask(1159999,true));
        const auto vote=v.ask(1160000,true);assert(vote);
        v.configure(true,15);assert(!v.accept(1160001,vote,true,true));
        assert(!v.ask(1160001,true)&&!v.ask(2060000,true));
        assert(v.ask(2060001,true));
        v.configure(false,1);assert(!v.ask(2065000,true));
        v.configure(true,-1);assert(v.delay==300000);
        v.parked=true;assert(!v.ask(3065000,true));
    }
    {
        desk::DashboardCadence policy;
        assert(policy.period(10,100)==10);
        policy.select(2,100);
        assert(policy.period(10,30099)==2&&policy.period(10,30100)==5);
        assert(policy.passive(5000,30100)==10000&&policy.passive(0,30100)==0);
        policy.engage(30200);assert(policy.period(10,30200)==2);
        policy.battery=true;
        assert(policy.period(10,40199)==2&&policy.period(10,40200)==5);
        assert(policy.passive(5000,40200)==10000);
        policy.select(0,42000);assert(policy.period(1,92000)==1&&policy.passive(5000,92000)==5000);
        policy.battery=false;
        policy.select(1,31000);assert(policy.period(1,31000)==5&&policy.period(1,65000)==10);
        assert(policy.passive(5000,31000)==10000&&policy.passive(5000,65000)==15000);
        policy.select(3,66000);assert(policy.period(5,120000)==1);
        for(int i=0;i<80;i++)policy.sampleCost(true,true,67,211,240);
        policy.sampleCost(false,true,70,234,222);
        policy.sampleCost(false,true,-1,234,222);
        auto costs=policy.costs();
        assert(costs.size()==8&&costs[7]["n"]==60&&costs[7]["cpu"]==.67&&costs[6].is_null());
        policy.sampleCost(false,false,1,1,1);
        policy.sampleCost(false,true,55,1,1);
        assert(policy.costs()[6].is_null());
    }
    {
        // Only this disposable child may receive CPU changes.
        wchar_t file[MAX_PATH]{};GetModuleFileNameW(nullptr,file,MAX_PATH);
        wstring command=L"widget.exe --event-child";
        STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
        assert(CreateProcessW(file,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi));
        CloseHandle(pi.hThread);Handle disposable(pi.hProcess);
        FILETIME birth{},end{},kernel{},user{};
        assert(GetProcessTimes(disposable.value,&birth,&end,&kernel,&user));
        auto id=std::format("p{}-{}",pi.dwProcessId,value(birth));
        using namespace desk::inspector;
        Identity target(pi.dwProcessId,id,true);
        assert(target.live());
        auto original=Tuning::current(target);
        auto single=original.mask&(~original.mask+1);
        assert(!change(Identity(pi.dwProcessId,id+"9",true),0,single));
        assert(change(target,0,single));
        auto applied=Tuning::current(target);
        assert(applied.level()==0&&applied.mask==single);
        assert(!revert(Identity(pi.dwProcessId,id+"5",true)));
        assert(revert(target)&&undo.empty());
        auto restored=Tuning::current(target);
        assert(original.priority==restored.priority&&original.mask==restored.mask);
        auto time=GetTickCount64();
        int trialLevel=original.level()==1?2:1;
        assert(beginPriority(target,trialLevel,5,time)&&priorityLive());
        assert(Tuning::current(target).level()==trialLevel);
        assert(!beginPriority(target,trialLevel,15,time)&&finishPriority(false));
        assert(Tuning::current(target).priority==original.priority&&!priorityLive());
        assert(desk::diagnosis::trial.clear());
        auto diagnostic=inspectWindows(pi.dwProcessId,id,true);
        assert(diagnostic["locks"].is_array()||diagnostic["locks"].is_null());
        assert(diagnostic["count"]>=1&&!diagnostic["owner"].get<std::string>().empty());
        assert(inspectWindows(pi.dwProcessId,id+"2",false)["error"]=="gone");
        assert(WaitForSingleObject(disposable.value,9000)==WAIT_OBJECT_0&&!target.live());
        assert(!change(target,0,single));
    }
    using desk::guestQuery;
    using desk::GuestQuery;
    static_assert(guestQuery(2,2,true)==GuestQuery::processes&&guestQuery(2,3,true)==GuestQuery::processes);
    static_assert(guestQuery(2,0,true)==GuestQuery::summary&&guestQuery(2,4,true)==GuestQuery::disk);
    static_assert(guestQuery(2,11,true)==GuestQuery::none&&guestQuery(2,-2,true)==GuestQuery::none);
    static_assert(guestQuery(3,0,true)==GuestQuery::units&&guestQuery(5,-1,true)==GuestQuery::services);
    static_assert(desk::linuxPeriod(9,-1,true)==0&&desk::linuxPeriod(5,-1,false)==0);
    {
        using dashboard::J;
        J disk={{"vhdMB",3000},{"freeMB",14353},{"identity","id1"},{"location","Test"}};
        J first={{"name","Distro"},{"disk",disk},{"running",true}};
        J cfg={{"machines",J::array({first,{{"name","container"}}})},{"rules",J::array()},{"pressure",73}};
        for(int i=0;i<80;i++)cfg["rules"].push_back({{"name","Example"},{"step",i},{"enabled",true}});
        auto last=cfg;
        J patch;
        assert(desk::counterChanges(last,cfg,patch)&&patch.is_null());
        size_t full{},deltaBytes{};
        for(int i=0;i<28;++i){
            cfg["machines"][0]["disk"]["freeMB"]=14000-i;
            cfg["pressure"]=70+i%5;
            patch=nullptr;
            assert(desk::counterChanges(last,cfg,patch)&&last==cfg);
            assert(patch["diskSamples"].size()==1&&patch["diskSamples"][0]["machine"]=="Distro"&&patch["diskSamples"][0].size()==2);
            assert(!patch.contains("config")&&!patch.contains("rules")&&patch["pressure"]==70+i%5);
            full+=cfg.dump().size();deltaBytes+=patch.dump().size();
        }
        assert(deltaBytes<full/10);
        std::cout<<"Free space changes with 80 rules, 28 frames. Full "<<full<<", counters "<<deltaBytes<<std::endl;
        for(auto field:{"location","identity","freeMB"}){
            auto next=cfg;next["machines"][0]["disk"].erase(field);
            patch=nullptr;assert(!desk::counterChanges(last,next,patch));
        }
        auto next=cfg;next["machines"][0]["running"]=false;
        assert(!desk::counterChanges(last,next,patch));
        next=cfg;next["rules"][0]["enabled"]=false;
        assert(!desk::counterChanges(last,next,patch));
    }
    {
        using dashboard::J;
        J catalogRows=J::array();
        for(int i=0;i<400;++i)catalogRows.push_back({{"id","service-"+std::to_string(i)},{"name","Example system service"},
            {"state",4},{"pid",i+52},{"mode",2},{"stop",true},{"description","Sample service description"}});
        assert(dashboard::serviceDelta(catalogRows,catalogRows).empty());
        auto next=catalogRows;next[3]["pid"]=6789;next[117]["state"]=1;
        auto delta=dashboard::serviceDelta(catalogRows,next);
        assert(delta.is_array()&&delta.size()==2&&delta[0][0]==3&&delta[1][0]==117);
        assert(delta.dump().size()*100<catalogRows.dump().size());
        std::cout<<"400 services, two changes. Rows "<<catalogRows.dump().size()<<", delta "<<delta.dump().size()<<std::endl;
        next[1]["image"]="different";assert(dashboard::serviceDelta(catalogRows,next).is_null());
        next=catalogRows;std::swap(next[0],next[1]);assert(dashboard::serviceDelta(catalogRows,next).is_null());
        next.erase(1);assert(dashboard::serviceDelta(catalogRows,next).is_null());
        assert(dashboard::serviceDelta(catalogRows,nullptr).is_null());
        dashboard::ServiceImages images;
        images.images={{L"A","abc"},{L"B","def"}};
        images.active.insert(L"B");images.trim();
        assert(images.icons().size()==1&&images.icons()["B"]=="def");
    }
    {
        std::map<unsigned,std::string> ticks,pids;
        dashboard::readIdentities(std::vector<std::wstring>{L"217 988 1 415 worker.service",L"233 989 217 98 worker.service",L"16 991 1 912 server.service",L"corrupt"},ticks,pids);
        dashboard::J row={{"units",dashboard::J::array({{{"id","user/worker.service"}},{{"id","system/server.service"}},{{"id","user/worker.timer"}}})}};
        dashboard::addUnitPids(row,pids);
        assert(ticks.at(233)=="989"&&row["units"][0]["pid"]==217&&row["units"][1]["pid"]==16&&!row["units"][2].contains("pid"));
        assert(!row.contains("procs"));
    }
    using namespace pulse;
    using dashboard::J;
    Output sampleLines=std::vector<std::wstring>{L"2048 7.5 First",L"4096 23.5 Second app",L"ignored",L"::system::",L"eth0: 12 0 0 0 0 0 0 0 25",L"350.8 12.2"};
    auto guest=dashboard::summarizeGuest(sampleLines,true);
    assert(guest["totals"]["count"]==2&&guest["totals"]["mem"]==6&&guest["totals"]["cpu"]==31);
    assert(guest["totals"]["leader"]["exe"]=="Second app"&&guest["uptime"]==350&&guest["bytes"]==37);
    assert(!dashboard::summarizeGuest(sampleLines,false)["totals"].contains("leader"));
    sampleLines=std::vector<std::wstring>{L"::pages::",L"512",L"128",L"::system::",L"80.9 1.7"};
    auto leanFixture=dashboard::summarizeGuest(sampleLines,true);
    assert(leanFixture["totals"]["mem"]==2.5&&leanFixture["totals"]["cpu"].is_null()&&!leanFixture.contains("procs"));
    assert(dashboard::summarizeGuest(std::nullopt,true)["processScanFailed"]==true);
    assert(dashboard::summarizeGuest(std::vector<std::wstring>{L"124 0.1 invalid"},true)["processScanFailed"]==true);
    PulseCosts c;
    c.begin(1,2,10000,4);
    c.add(PulseCosts::MonitorApp,1,55,4000,123,111);
    c.add(PulseCosts::Service,2,92,2000,234,222);
    c.add(PulseCosts::Web,3,33,8000,200,190);c.web={3};c.finish(false);
    assert(c.parts[0].cpu<0&&c.parts[0].partial);
    c.begin(1,2,11000,4);
    c.add(PulseCosts::MonitorApp,1,55,4004000,112,110);
    c.add(PulseCosts::Service,2,192,802000,184,158); // PID reused
    c.add(PulseCosts::Web,3,33,8008000,330,225);c.finish(false);
    assert(c.parts[0].cpu==10.0&&c.parts[1].cpu<0&&c.parts[2].cpu==20.0);
    c.begin(1,2,40000,4);
    c.add(PulseCosts::Web,3,33,16008000,1,1);c.finish(false);
    assert(c.parts[2].cpu<0);
    c.begin(1,2,41000,4);c.finish(false);
    assert(c.parts[2].partial&&!c.parts[2].count);
    PulseCosts budget;
    budget.web={3};budget.actions({{3,78},{8,150}},1,true);
    assert(budget.actionBrowser.size()==1&&!budget.completeBrowser);
    SYSTEM_PROCESS_INFORMATION processRow{};
    wchar_t image[]=L"msedgewebview2.exe";
    processRow.ImageName.Buffer=image;processRow.ImageName.Length=USHORT(wcslen(image)*2);
    processRow.UniqueProcessId=HANDLE(ULONG_PTR(8));
    auto birthTime=[&](Number value){memcpy(reinterpret_cast<BYTE*>(&processRow)+32,&value,8);};
    budget.actions({{8,150}},1,true);
    budget.begin(1,2,10000,1);birthTime(151);budget.observe(processRow);budget.finish(false);
    assert(!budget.parts[PulseCosts::Actions].count&&budget.parts[PulseCosts::Actions].partial);
    budget.begin(1,2,11000,1);birthTime(149);budget.observe(processRow);budget.finish(false);
    assert(budget.parts[PulseCosts::Actions].count==1&&budget.parts[PulseCosts::Actions].partial);
    budget.actions({},0,true);budget.begin(1,2,12000,1);budget.observe(processRow);budget.finish(false);
    assert(!budget.parts[PulseCosts::Actions].count&&!budget.parts[PulseCosts::Actions].partial);
    PulseCosts live;
    live.begin(GetCurrentProcessId(),0,GetTickCount64(),1);
    PROCESS_MEMORY_COUNTERS_EX original{};
    auto process=GetCurrentProcess();
    assert(GetProcessMemoryInfo(process,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&original),sizeof(original)));
    ULONG hint{};
    assert(resident(nullptr,&live,&hint).has_value()&&live.good);
    auto self=live.parts[PulseCosts::MonitorApp];
    assert(self.count==1&&self.working>0&&self.privateBytes>0&&hint>=524288);
    assert(!live.parts[PulseCosts::Web].count&&!live.parts[PulseCosts::Service].count);
    // The short-lived NT buffer must not inflate the value on the dashboard.
    auto drift=[&](Number left,Number right){return std::max(left,right)-std::min(left,right);};
    assert(drift(self.privateBytes,original.PrivateUsage)<512ull*1024);
    assert(drift(self.working,original.WorkingSetSize)<512ull*1024);
    std::cout<<"Self sampler vs PSAPI: private difference "<<drift(self.privateBytes,original.PrivateUsage)/1024
             <<" KiB, WS difference "<<drift(self.working,original.WorkingSetSize)/1024<<" KiB"<<std::endl;
    using Reader=dashboard::Sampler;
    // Identical read-only Windows workload. Every handle belongs to this
    // fixture. Synthetic keys let us exercise a full cache without looking
    // at other applications or writing their names into the test output.
    Reader samplerFixture;
    auto pid=GetCurrentProcessId();
    FILETIME born{},finish{},kernel{},user{};
    assert(GetProcessTimes(process,&born,&finish,&kernel,&user));
    auto birth=value(born);
    SYSTEM_PROCESS_INFORMATION record{};
    record.UniqueProcessId=HANDLE(ULONG_PTR(pid));
    std::wstring name=L"Example.exe";
    record.ImageName.Buffer=name.data();record.ImageName.Length=USHORT(name.size()*sizeof(wchar_t));
    memcpy(reinterpret_cast<BYTE*>(&record)+32,&birth,8);
    bool inspected=false;
    Processes entries;
    entries.add(record,{},0,[&](DWORD id,Number time,HANDLE h){
        assert(id==pid&&time==birth&&GetProcessId(h)==pid);inspected=true;
    });
    assert(inspected&&entries.items.size()==1);
    auto stale=birth-1;
    memcpy(reinterpret_cast<BYTE*>(&record)+32,&stale,8);
    entries.add(record,{},0,[&](DWORD,Number,HANDLE){assert(false);});
    assert(entries.items.size()==1);
    using Timer=std::chrono::steady_clock;
    auto compare=[&](bool cached){
        auto at=Timer::now();
        decltype(samplerFixture.extra) records;
        for(DWORD j=1;j<=400;++j){
            Handle h(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid));
            assert(h.value&&GetProcessTimes(h.value,&born,&finish,&kernel,&user));
            if(cached)samplerFixture.enrich(records,j,value(born),h.value);
            else{
                h.reset();
                Handle second(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid));
                auto path=dashboard::pathOf(second.value);
                IO_COUNTERS c{};
                assert(!path.empty()&&GetProcessIoCounters(second.value,&c));
                auto& row=records[j];row.birth=value(born);row.path=path;row.io=c.ReadTransferCount+c.WriteTransferCount;
                if(path.size()>3&&path[1]==L':')GetDriveTypeW(path.substr(0,3).c_str());
            }
        }
        if(cached)samplerFixture.extra.swap(records);
        return std::chrono::duration_cast<std::chrono::microseconds>(Timer::now()-at).count();
    };
    compare(true);
    assert(samplerFixture.pathReads==400);
    bool localPath=!samplerFixture.extra.at(1).path.empty();
    std::vector<long long> fullTime,smallerTime;
    for(int k=0;k<15;++k){
        if(k%2){fullTime.push_back(compare(false));smallerTime.push_back(compare(true));}
        else{smallerTime.push_back(compare(true));fullTime.push_back(compare(false));}
    }
    std::sort(fullTime.begin(),fullTime.end());std::sort(smallerTime.begin(),smallerTime.end());
    if(localPath)assert(samplerFixture.pathReads==400&&samplerFixture.handleReads==6400);
    auto looked=samplerFixture.pathReads;
    samplerFixture.extra.at(37).birth--;
    compare(true);
    if(localPath)assert(samplerFixture.pathReads==looked+1);
    samplerFixture.detailUsed=100;samplerFixture.releaseDetails(60099);assert(!samplerFixture.extra.empty());
    samplerFixture.releaseDetails(60100);assert(samplerFixture.extra.empty());
    for(size_t k=0;k<Reader::maxImages;k++)samplerFixture.meta[std::to_wstring(k)]={"label","art",k+1};
    samplerFixture.extra[1].path=L"214";samplerFixture.extra[2].path=L"515";
    samplerFixture.trimImages();
    assert(samplerFixture.meta.size()==2&&samplerFixture.meta.at(L"214").token==215&&samplerFixture.meta.at(L"515").token==516);
    std::cout<<"Self, 400 lookups, median microseconds: two handles "<<fullTime[7]<<", one handle and cached path "<<smallerTime[7]<<std::endl;
    Reader::IconKeys keys,known;
    size_t before=0,after=0;
    for(int tick=0;tick<28;tick++){
        J full,delta;keys.clear();
        for(int i=0;i<400;++i){
            auto path=std::to_string(i%160);
            Reader::Meta item{"demo",std::string(4096,'x'),uint64_t(i%160+1)};
            full["icons"][path]=item.icon;
            Reader::attachIcon(delta,keys,known,path,item);
        }
        assert(keys.size()==160);
        if(tick==0)assert(full==delta);
        else assert(delta.is_null());
        before+=full.dump().size();after+=delta.dump().size();known=keys;
    }
    assert(after<before/20);
    J changed;
    keys.clear();Reader::attachIcon(changed,keys,known,"42",{"demo","new",180});
    assert(changed.at("icons").at("42")=="new");
    std::cout<<"PNG dictionary, same 28 frames. Full "<<before<<", incremental "<<after<<std::endl;
    return 0;
}
// Optional local benchmark. It never targets a stopped or held guest, never
// exports process data, and is intentionally not called by unattended QA.
int guestReadingCheck(const std::wstring& name){
    using namespace pulse;
    if(!eligible(name)||guestBlocked(name)||!runningNow(name))return 2;
    allowGuest=[](const std::wstring& x){return !guestBlocked(x);};
    long long sizes[2]{};
    std::vector<long long> elapsed[2];
    using Timer=std::chrono::steady_clock;
    for(int n=0;n<5;++n){
        for(int i=0;i<2;++i){
            int k=(i+n)%2;
            if(guestBlocked(name)||!runningNow(name))return 3;
            auto at=Timer::now();
            auto result=k?dashboard::guestSummary(name,false,true):dashboard::linuxData(name,false,false);
            elapsed[k].push_back(std::chrono::duration_cast<std::chrono::milliseconds>(Timer::now()-at).count());
            if(!result.contains("uptime")||result.value("processScanFailed",false))return 4;
            if(k){
                if(result.contains("procs")||!result.contains("totals")||result["totals"]["mem"]<=0)return 5;
            }else if(!result.contains("procs")||result["procs"].empty())return 6;
            sizes[k]+=result.dump().size();
        }
    }
    for(auto& measurements:elapsed)std::sort(measurements.begin(),measurements.end());
    std::cout<<"Guest samples, 5 pairs. Median ms (detail, summary) "<<elapsed[0][2]<<", "<<elapsed[1][2]
        <<". Total JSON bytes "<<sizes[0]<<", "<<sizes[1]<<std::endl;
    return 0;
}
