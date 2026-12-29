// Compare identical packaged WebView2 states on the same host. CPU is a
// fraction of the whole computer over a quiet interval and includes the harness.
// Measure the host separately, since shared pages can inflate total working set.
if(benchMode==-9){
    using Clock=std::chrono::steady_clock;
    const auto elapsed=[&](auto from){
        return std::chrono::duration<double,std::milli>(Clock::now()-from).count();
    };
    J run={{"presentMs",elapsed(residencyStart)}};
    auto pauseFor=[&](int ms){
        const auto start=Clock::now();
        assert(pump([&]{return elapsed(start)>=ms;}));
    };
    auto measureQuiet=[&](std::string name){
        pulse::PulseCosts local;
        auto observe=[&]{
            local.web=desk::meter::webProcesses(surface.web.Get());
            local.begin(GetCurrentProcessId(),0,GetTickCount64(),GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
            assert(pulse::resident(nullptr,&local).has_value()&&local.good&&desk::meter::available&&!local.web.empty());
        };
        pauseFor(350);
        observe(); pauseFor(1600);observe();
        auto part=[&](auto& stats){
            assert(stats.count>0);
            return J{{"processes",stats.count},{"cpu",stats.cpu},{"partial",stats.partial},
                     {"privateMiB",stats.privateBytes/1048576.},{"workingMiB",stats.working/1048576.}};
        };
        auto& host=local.parts[pulse::PulseCosts::MonitorApp];
        auto& pagePart=local.parts[pulse::PulseCosts::Web];
        assert(host.count==1&&pagePart.count>0&&evaluate(L"qaErrors.length")==0);
        run[name]={{"host",part(host)},{"web",part(pagePart)},{"hidden",evaluate(L"document.hidden")}};
    };
    measureQuiet("quiet");
    const auto openAt=Clock::now();
    assert(evaluate(LR"((()=>{document.querySelector('[data-a="page:3"]').click();return true})())")==true);
    command("studioModule");command("studioLoad");surface.send({{"studio",J::object()}});
    surface.loadStudio();
    assert(pump([&]{return !surface.loadingStudio;}));
    assert(surface.loadedStudio);
    const auto mounted=LR"(!!document.querySelector('#studioMount > div')?.shadowRoot?.querySelector('[data-node="1"]'))";
    for(int i=0;i<100&&evaluate(mounted)!=true;++i)pauseFor(20);
    assert(evaluate(mounted)==true);
    run["boardMs"]=elapsed(openAt);
    measureQuiet("board");
    surface.message(surface.window,WM_SHOWWINDOW,FALSE,0);
    measureQuiet("hidden");assert(run["hidden"]["hidden"]==true);
    const auto showAt=Clock::now();
    surface.message(surface.window,WM_SHOWWINDOW,TRUE,0);
    assert(evaluate(mounted)==true);
    run["showMs"]=elapsed(showAt);
    measureQuiet("return");
    surface.shutdown();
    std::cout<<"AIR_MEASURE "<<run.dump()<<std::endl;
    return 0;
}
