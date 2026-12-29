// Stand-alone measurement. Closes only the controller owned by the inert
// WebView2 fixture. No login, tray helper, service or other app is launched.
if(benchMode==-4){
    using Clock=std::chrono::steady_clock;
    auto elapsed=[](auto start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();};
    auto wait=[&](int ms){
        const auto start=Clock::now();
        assert(pump([&]{return elapsed(start)>=ms;}));
    };
    auto ordered=[&]{
        return evaluate(LR"(typeof createPulseStudio==='undefined'&&airStudioPack===true&&typeof PulseInbox==='function'&&!!document.querySelector('[data-nav="0"][aria-current]')&&!!document.querySelector('[data-widget]'))")==true;
    };
    auto memory=[](std::vector<DWORD> ids){
        pulse::PulseCosts local;
        local.web=std::move(ids);
        local.begin(GetCurrentProcessId(),0,GetTickCount64(),1);
        assert(pulse::resident(nullptr,&local).has_value()&&local.good);
        auto& part=local.parts[pulse::PulseCosts::Web];
        return J{{"processes",part.count},{"private",part.privateBytes/1048576.},{"working",part.working/1048576.}};
    };
    auto cost=[&]{return memory(desk::meter::webProcesses(surface.web.Get()));};
    J initData={{"init",{{"pace",1},{"interval",5},{"idleView",true},{"idleMinutes",1}}},{"page",0},{"config",config}};
    auto enter=[&]{
        surface.ready=true;surface.send(initData);assert(ordered());
        assert(surface.opening);
        surface.present(surface.incarnation);
        assert(!surface.opening);
        auto request=command("view");
        assert(request.at("page")==0&&request.at("idleView")==true&&request.at("idleMinutes")==1);
        surface.view=0;surface.idle.configure(true,request.at("idleMinutes").get<int>());surface.idle.restoring=false;
    };
    enter();
    for(int i=0;i<5;i++){
        wait(1300);
        J result={{"pass",i+1},{"visible",cost()}};
        surface.message(surface.window,WM_SHOWWINDOW,FALSE,0);
        wait(2000);
        result["low"]=cost();
        ComPtr<ICoreWebView2_3> suspend;
        if(SUCCEEDED(surface.web.As(&suspend))){
            bool complete=false,asleep=false;
            const auto sleepCb=Callback<ICoreWebView2TrySuspendCompletedHandler>(
              [&](HRESULT resultCode,BOOL ok)->HRESULT{
                asleep=SUCCEEDED(resultCode)&&ok;complete=true;return S_OK;
              });
            if(SUCCEEDED(suspend->TrySuspend(sleepCb.Get())))assert(pump([&]{return complete;}));
            if(asleep){
                wait(2000);result["suspend"]=cost();
                auto t=Clock::now();
                assert(SUCCEEDED(suspend->Resume()));assert(ordered());result["warmMs"]=elapsed(t);
            }
            suspend.Reset();
        }
        const auto ids=desk::meter::webProcesses(surface.web.Get());
        surface.inbox.clear();
        assert(evaluate(L"document.hidden")==true);
        auto event=[&]{
            surface.idle.due=GetTickCount64();
            surface.inspectIdle(GetTickCount64());
            assert(surface.idle.until);
            auto reply=command("idleState");
            assert(reply.at("ok")==true);
            return reply;
        };
        assert(surface.canPark());
        auto first=event();
        surface.freeze=true;
        surface.dispatch(first);
        assert(!surface.idle.parked&&surface.web);
        surface.freeze=false;
        surface.dispatch(first);
        assert(!surface.idle.parked);
        auto finalReply=event();
        surface.dispatch(finalReply);
        assert(surface.idle.parked&&!surface.web&&!surface.ready&&surface.window);
        wait(2000);
        result["detached"]=memory(ids);
        auto t=Clock::now();
        surface.wakeDisplay();
        assert(!surface.idle.parked&&surface.idle.restoring);
        auto generation=surface.incarnation;surface.wakeDisplay();assert(surface.incarnation==generation);
        command("ready");enter();
        result["returnMs"]=elapsed(t);
        std::cout<<result.dump()<<std::endl;
    }
    // Route a real WM_CLOSE through the inert renderer. No reply from an old
    // dialog can close a controller on a new ticket.
    surface.inbox.clear();
    surface.message(surface.window,WM_CLOSE,0,0);
    auto stale=command("closeState");
    assert(stale.at("choice")=="clean"&&surface.window);
    surface.message(surface.window,WM_CLOSE,0,0);
    auto recentReply=command("closeState");
    surface.dispatch(stale);
    assert(surface.window&&surface.ready);
    surface.dispatch(recentReply);
    assert(!surface.window&&!surface.web&&!surface.ready);
    std::cout<<"Close intent on a new controller and stale reply rejection passed."<<std::endl;
    return 0;
}
