// Exercise the shipping show/hide and metrics paths without showing a real
// window, dispatching a request or writing a preference. The independent
// idle test covers closing the controller completely and recovering it.
if(benchMode==-5||benchMode==-6){
    // Use a longer optional run to distinguish one-off allocations from a
    // persistent rise. Compare separate host and WebView numbers after the
    // same hidden interval. Runtime-dependent cache sizes are observations.
    const bool soak=benchMode==-6;
    const int rounds=soak?1000:100;
    using Clock=std::chrono::steady_clock;
    auto process=GetCurrentProcess();
    auto cycleSample=[&](int pass){
        if(soak){
            const auto deadline=GetTickCount64()+3000;
            assert(pump([&]{return GetTickCount64()>=deadline;}));
        }
        DWORD handles=0;
        assert(GetProcessHandleCount(process,&handles));
        pulse::PulseCosts local;
        local.web=desk::meter::webProcesses(surface.web.Get());
        local.begin(GetCurrentProcessId(),0,GetTickCount64(),1);
        assert(pulse::resident(nullptr,&local).has_value()&&local.good);
        double bytes=0;
        for(auto& part:local.parts)bytes+=part.privateBytes;
        auto state=evaluate(LR"([qaErrors.length,document.querySelectorAll('*').length,document.hidden])");
        assert(state[0]==0&&state[2]==true);
        J result={{"pass",pass},{"handles",handles},{"gdi",GetGuiResources(process,GR_GDIOBJECTS)},
                  {"user",GetGuiResources(process,GR_USEROBJECTS)},{"privateMiB",bytes/1048576.},
                  {"web",local.web.size()},{"elements",state[1]}};
        if(soak){
            // This is a point-in-time memory measurement. The first CPU
            // interval is always partial, even with a complete PID list.
            assert(desk::meter::available&&!local.web.empty());
            assert(size_t(local.parts[pulse::PulseCosts::Web].count)==local.web.size());
            assert(local.parts[pulse::PulseCosts::MonitorApp].count==1);
            result["airMiB"]=local.parts[pulse::PulseCosts::MonitorApp].privateBytes/1048576.;
            result["webMiB"]=local.parts[pulse::PulseCosts::Web].privateBytes/1048576.;
            double working=0;
            for(const auto& part:local.parts)working+=part.working;
            result["workingMiB"]=working/1048576.;
        }
        std::cout<<(soak?"SOAK ":"CYCLE ")<<result.dump()<<std::endl;
        return result;
    };
    listenForLayout();
    surface.view=1;
    J baseline;
    std::vector<double> visits;
    for(int pass=-9;pass<=rounds;pass++){
        const auto t=Clock::now();
        surface.message(surface.window,WM_SHOWWINDOW,TRUE,0);
        BOOL showing=FALSE;
        assert(!surface.backgrounded&&SUCCEEDED(surface.controller->get_IsVisible(&showing))&&showing);
        // Use different values and row identities to defeat stale snapshots.
        J data={{"total",16},{"memory",10},{"cpu",29},{"up",1},{"down",0},
                {"disk",0},{"gpu",2},{"icons",J::object()}};
        dashboard::ProcessRows stream;
        dashboard::ProcessTable list(400,&stream);
        for(unsigned i=0;i<400;i++){
            auto n="Demo"+std::to_string(i%64),exe=n+".exe";
            auto programIndex=list.program(exe,n,"C:\\Demo\\"+exe);
            list.add("p"+std::to_string(i+500)+"-"+std::to_string(10+pass/10),i+500,programIndex,30+(10+pass+i)%80,1.);
        }
        list.finish(data);
        auto packet=desk::DashboardFrame::encode(std::move(data),1,surface.frameGeneration,false,&stream);
        assert(surface.deliver(std::move(packet)));
        waitForLayout(pass+10);
        if(pass>0)visits.push_back(std::chrono::duration<double,std::milli>(Clock::now()-t).count());
        // Leaving Resources intentionally discards process snapshots. Check
        // for rows before leaving. The next delivery must repopulate them.
        const auto navigation=evaluate(LR"((()=>{
            const go=p=>document.querySelector('[data-nav="'+p+'"]').click()
            const active=p=>!!document.querySelector('[data-nav="'+p+'"][aria-current]')&&document.body.offsetHeight>0
            if(!active(1)||!document.querySelector('[data-row]'))return 'frame'
            go(0)
            if(!active(0)||!document.querySelector('[data-widget]'))return 'home'
            go(2)
            if(!active(2))return 'environment'
            go(1)
            if(!active(1))return 'resources'
            return qaErrors
        })())");
        if(navigation!=J::array())std::cerr<<"Restore "<<pass<<" "<<navigation.dump()<<std::endl;
        assert(navigation==J::array());
        surface.message(surface.window,WM_SHOWWINDOW,FALSE,0);
        assert(!IsWindowVisible(surface.window)&&surface.backgrounded);
        assert(SUCCEEDED(surface.controller->get_IsVisible(&showing))&&!showing);
        assert(pump([&]{return evaluate(L"document.hidden")==true;}));
        surface.inbox.clear();
        if(pass%(soak?100:10)==0){
            auto cycleState=cycleSample(pass);
            if(pass==0)baseline=cycleState;
            if(pass==rounds){
                for(auto field:{"handles","user","gdi","elements"}){
                    const auto growth=cycleState.at(field).get<int>()-baseline.at(field).get<int>();
                    // Leave room for WebView and Windows lazy initialisation.
                    assert(growth<=(std::string(field)=="handles"?32:16));
                }
            }
        }
    }
    std::sort(visits.begin(),visits.end());
    assert(visits.size()==static_cast<size_t>(rounds));
    std::cout<<rounds<<" hidden host restore cycles with 400 rows. Show to layout p50 "
             <<visits[rounds/2-1]<<" p95 "<<visits[rounds*95/100-1]<<" ms"<<std::endl;
    surface.shutdown();
    return 0;
}
