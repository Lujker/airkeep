// Included from the widget fixture. The installed monitor never runs here.
// Drive Surface::attach on a hidden, inert parent whose message procedure
// cannot dispatch a command. Compare embedded resources to the shipping EXE.
int packagedDashboard(int benchMode=-1,bool auxiliary=false,[[maybe_unused]] bool steadyCost=false,
                      [[maybe_unused]] bool defaultWindow=false,[[maybe_unused]] bool nativeMeter=false){
    using namespace Microsoft::WRL;
    using dashboard::J;
    const auto residencyStart=std::chrono::steady_clock::now();
#ifdef AIR_COST
    const auto bootAt=GetTickCount64();
    const auto startClock=std::chrono::steady_clock::now();
    auto elapsedBoot=[&](){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-startClock).count();};
    double environmentAt{},controllerAt{},attachAt{},listenerAt{},postedAt{};
#endif
    Apartment apartment;
    if(benchMode==-1&&!auxiliary){
    auto module=LoadLibraryExW(L"build\\WslPulse.exe",nullptr,LOAD_LIBRARY_AS_IMAGE_RESOURCE|LOAD_LIBRARY_AS_DATAFILE);
    assert(module);
    auto resource=[](HMODULE object,int id){
        auto handle=FindResourceW(object,MAKEINTRESOURCEW(id),RT_RCDATA);
        assert(handle);
        auto size=SizeofResource(object,handle);
        auto data=LockResource(LoadResource(object,handle));
        assert(size&&data);
        return std::string(static_cast<const char*>(data),size);
    };
    for(int id=101;id<=116;id++)assert(resource(module,id)==resource(GetModuleHandleW(nullptr),id));
    // Keep an aggregate budget even with separate script delivery.
    // The inert shell's navigation size has its own check below.
    size_t entryBytes=512;
    for(int id:{101,108,112,114})entryBytes+=resource(module,id).size();
    std::cout<<"Dashboard cold budget "<<entryBytes<<" / 1125000 bytes before board"<<std::endl;
    assert(entryBytes<=1125000);
    entryBytes+=resource(module,111).size();
    std::cout<<"Dashboard entry budget "<<entryBytes<<" / 1450000 bytes"<<std::endl;
    assert(entryBytes<=1450000);
    const auto tools=resource(module,116);
    assert(tools.find("function createAirTools(")!=std::string::npos&&tools.size()<=64000);
    auto packed=resource(module,115);
    std::string restored;
    assert(packed.size()>20000&&packed.size()<=airkeep::editor::packedLimit);
    assert(!airkeep::editor::append(restored,{})&&restored.empty());
    assert(!airkeep::editor::append(restored,std::string_view(packed).substr(0,8))&&restored.empty());
    assert(airkeep::editor::append(restored,packed)&&restored.size()<=airkeep::editor::limit);
    std::ifstream source("src/director.js",std::ios::binary);
    assert(source&&restored==std::string(std::istreambuf_iterator<char>{source},{}));
    std::cout<<"Action editor on demand "<<packed.size()<<" / "<<airkeep::editor::packedLimit
             <<" bytes, decoded "<<restored.size()<<" / "<<airkeep::editor::limit<<std::endl;
    FreeLibrary(module);
    std::cout<<"The monitor and test host have identical resources."<<std::endl;

    }
    auto pump=[](auto ready){
        const auto until=GetTickCount64()+20000;
        while(!ready()){
            MSG m;
            while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
                TranslateMessage(&m);DispatchMessageW(&m);
            }
            if(GetTickCount64()>until)return false;
            MsgWaitForMultipleObjectsEx(0,nullptr,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
        return true;
    };
    desk::Surface surface;
    surface.persistView=false;if(auxiliary)surface.auxiliary=113;
    int windowWidth=2080,windowHeight=1600;
    if(benchMode==-9){windowWidth=1080;windowHeight=850;}
#ifdef AIR_COST
    // Desktop's default logical size at 100%. The original stress viewport
    // remains the default so older measurements keep the same geometry.
    if(defaultWindow){windowWidth=1080;windowHeight=850;}
#endif
    surface.window=CreateWindowExW(WS_EX_NOACTIVATE,L"STATIC",L"Embedded UI fixture",WS_POPUP|WS_CLIPCHILDREN,
        0,0,windowWidth,windowHeight,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(surface.window&&!IsWindowVisible(surface.window));
    if(!auxiliary)surface.beginOpening();
    auto testPath=std::filesystem::absolute(L"build/fixtures/PackagedWeb").wstring();
    auto attached=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
        [&](HRESULT hr,ICoreWebView2Controller* ctrl)->HRESULT{
            assert(SUCCEEDED(hr)&&ctrl);
#ifdef AIR_COST
            controllerAt=elapsedBoot();
#endif
            auto result=surface.attach(surface.window,ctrl);
#ifdef AIR_COST
            attachAt=elapsedBoot();
#endif
            if(FAILED(result))std::cerr<<"Dashboard attach HRESULT "<<std::hex<<result<<std::dec<<std::endl;
            assert(SUCCEEDED(result));return S_OK;
        });
    auto opened=Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [&](HRESULT hr,ICoreWebView2Environment* env)->HRESULT{
            assert(SUCCEEDED(hr)&&env);
#ifdef AIR_COST
            environmentAt=elapsedBoot();
#endif
            return env->CreateCoreWebView2Controller(surface.window,attached.Get());
        });
    assert(SUCCEEDED(CreateCoreWebView2EnvironmentWithOptions(nullptr,testPath.c_str(),nullptr,opened.Get())));
    auto command=[&](std::string keyName){
        J message;
        assert(pump([&]{
            while(!surface.inbox.empty()){
                auto item=std::move(surface.inbox.front());surface.inbox.pop_front();
                if(item.at("cmd")==keyName){message=std::move(item);return true;}
            }
            return false;
        }));
        return message;
    };
    auto evaluate=[&](LPCWSTR code){
        J value;bool returned=false;
        auto handler=Callback<ICoreWebView2ExecuteScriptCompletedHandler>([&](HRESULT hr,LPCWSTR json)->HRESULT{
            assert(SUCCEEDED(hr)&&json);
            value=J::parse(dashboard::utf(json),nullptr,false);returned=true;return S_OK;
        });
        assert(SUCCEEDED(surface.web->ExecuteScript(code,handler.Get())));
        assert(pump([&]{return returned;}));return value;
    };
    command("ready");
#ifdef AIR_COST
    listenerAt=elapsedBoot();
#endif
    assert(evaluate(LR"((()=>{window.qaErrors=[];addEventListener('error',e=>qaErrors.push(String(e.message)+' '+e.lineno));return true})())")==true);
    surface.ready=true;
    if(!auxiliary){
        // No source for the board, inbox or renderer travels in navigation
        // metadata. The board remains offline until the user actually opens it.
        assert(surface.initialUrl.size()<500000);
        assert(evaluate(LR"(document.scripts.length===0&&!!document.getElementById('wpulse')&&typeof createPulseStudio==='undefined'&&airStudioPack===true&&typeof PulseInbox==='function'&&typeof PulseLookup.pick==='function')")==true);
    }
    if(auxiliary){
        assert(evaluate(L"typeof PulseInbox==='function'&&typeof createPulseStudio==='undefined'")==true);
        assert(!IsWindowVisible(surface.window));
        using namespace desk;
        auto originalFeed=mail::feed;
        auto at=graphs::now();
        mail::feed.take({at,chronicle::Service,chronicle::Failed,"demo-unit","Demo"});
        auto data=fly::snapshot(true);
        assert(data.dump().find("demo-unit")==std::string::npos);
        data=fly::snapshot(false);
        surface.send({{"mail",data},{"peek",true},{"ru",false}});
        auto preview=LR"((()=>document.querySelector('#panel')?.shadowRoot?.querySelector('article .title')?.textContent.includes('demo-unit')&&document.activeElement===document.body)())";
        bool shownPreview=false;
        for(int i=0;i<50&&!shownPreview;++i){shownPreview=evaluate(preview)==true;if(!shownPreview)Sleep(20);}
        assert(shownPreview);
        assert(surface.inbox.empty());
        surface.send({{"mail",data},{"peek",false},{"ru",false}});
        auto press=LR"((()=>{const btn=document.querySelector('#panel').shadowRoot.querySelector('[data-do="read"]');if(!btn)return false;btn.click();return true})())";
        bool sent=false;
        for(int i=0;i<50&&!sent;++i){sent=evaluate(press)==true;if(!sent)Sleep(20);}
        assert(sent);
        auto action=command("edit");assert(action.at("op")=="read"&&action.at("on")==true);
        assert(mail::feed.edit(action,at)&&mail::feed.unread()==0);mail::feed=originalFeed;
        // A tray-only launch has no dashboard controller. Verify both the
        // flyout-only case and sharing the same environment without counting it twice.
        assert(!primary.web&&!fly::pane.web);
        fly::pane.window=surface.window;fly::pane.web=surface.web;
        auto standalone=beginMeter()->web;
        if(meter::available)assert(meter::usingMail&&!standalone.empty());
        primary.web=surface.web;
        auto combined=beginMeter()->web;
        assert(!meter::usingMail&&combined.size()==std::set<DWORD>(combined.begin(),combined.end()).size());
        if(meter::available)assert(!combined.empty());
        primary.web.Reset();
        // Use only the hidden test parent. Intercept every acknowledgement
        // before the point that would make a native flyout visible.
        auto& cycle=fly::entryCycle;
        auto& popup=fly::pane;
        popup.ready=true;popup.controller=surface.controller;popup.auxiliary=113;
        cycle.start(10);auto stale=cycle.id;
        assert(!cycle.accept(stale,3010));cycle.end();
        assert(!cycle.current(stale));
        mail::feed.take({at,chronicle::Service,chronicle::Failed,"demo-unit","Demo"});
        for(int step=0;step<10;step++){
            fly::kind=fly::Kind::Hover;
            cycle.start(GetTickCount64());
            popup.inbox.push_back({{"cmd","hide"},{"visit",stale}});
            fly::process();
            assert(fly::kind==fly::Kind::Hover&&cycle.id!=stale);
            popup.controller->put_IsVisible(TRUE);
            fly::refresh();
            auto ack=command("painted");
            assert(!IsWindowVisible(surface.window)&&ack.at("visit")==cycle.id);
            assert(!cycle.accept(stale,GetTickCount64()));
            assert(cycle.accept(ack.at("visit"),GetTickCount64()));
            assert(evaluate(preview)==true);
            assert(!cycle.accept(cycle.id,GetTickCount64()));
            stale=cycle.id;
            fly::hide(true);
            assert(evaluate(L"document.body.inert&&document.body.style.visibility==='hidden'")==true);
        }
        assert(cycle.exposed&&!cycle.recycle(false)&&cycle.recycle(true));
        surface.controller.Reset();surface.web.Reset();auto previous=surface.window;surface.window=nullptr;
        // Enabling privacy retires the old controller even while it is hidden.
        mail::feed.prefs.privateText=true;
        mail::publish();
        assert(!cycle.exposed&&!popup.window&&!popup.ready&&!popup.web&&!IsWindow(previous));
        assert(beginMeter()->web.empty()&&!meter::hasDocument);
        mail::feed=originalFeed;
        std::cout<<"Embedded taskbar inbox: inert hover, privacy projection, shared actions and accessible controls passed."<<std::endl;
        return 0;
    }
    auto config=J::parse(R"({"known":true,"lang":0,"pulse":true,"widget":true,"login":"On",
        "machines":[{"name":"Demo","managed":true,"running":false,"start":true,"keep":true,"revision":"fixture","delay":15,"plan":[]}],
        "history":[],"held":[],"selected":"Demo","rules":[],"flow":{"steps":[],"runs":[]}})");
    if(benchMode!=-4){
        surface.send({{"init",J::object()},{"page",-1},{"config",config},{"presentWhenRendered",1}});
#ifdef AIR_COST
        // Same endpoint as preview.7, before waiting for the new render
        // acknowledgement. Report that new wait independently as well.
        postedAt=elapsedBoot();
#endif
        BOOL isPresented=TRUE;
        assert(surface.opening&&SUCCEEDED(surface.controller->get_IsVisible(&isPresented))&&!isPresented);
        surface.present(123);
        assert(surface.opening);
        const auto first=command("present");
        assert(first.at("token")==1);
        // attach() was called directly on an inert window, so its incarnation
        // is zero. Only the matching document may reveal this controller.
        surface.present(surface.incarnation);
        assert(!surface.opening&&SUCCEEDED(surface.controller->get_IsVisible(&isPresented))&&isPresented);
    }
    // The dashboard registers its message listener first. Read layout in a
    // second listener and return the sequence through the same WebView. The
    // hidden parent cannot dispatch commands. No frame or GPU timing implied.
    auto listenForLayout=[&]{
        assert(evaluate(LR"((()=>{
            document.querySelector('[data-a="page:1"]').click()
            window.measuredFrame=0
            window.confirmFixtureLayout=e=>{
                const text=typeof e.data==='string'
                if(!text&&!e.data.metrics)return
                window.measuredAsText=text
                const valid=document.body.offsetHeight>0&&!!document.querySelector('[data-row]')
                chrome.webview.postMessage({cmd:'fixtureLayout',seq:++window.measuredFrame,valid})
            }
            chrome.webview.addEventListener('message',window.confirmFixtureLayout)
            return true
        })())")==true);
    };
    auto waitForLayout=[&](int seq){
        const auto deadline=GetTickCount64()+20000;
        for(;;){
            while(!surface.inbox.empty()){
                auto msg=std::move(surface.inbox.front());surface.inbox.pop_front();
                if(msg.at("cmd")!="fixtureLayout")continue;
                assert(msg.at("seq")==seq&&msg.at("valid")==true);
                return;
            }
            assert(GetTickCount64()<deadline);
            MSG message;
            if(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){
                TranslateMessage(&message);DispatchMessageW(&message);
            }else if(surface.inbox.empty()){
                // Wake directly on delivery. The regular helper polls via
                // ExecuteScript and can add one or two scheduler ticks.
                auto wake=MsgWaitForMultipleObjectsEx(0,nullptr,500,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                assert(wake!=WAIT_FAILED);
            }
        }
    };
#ifdef AIR_COST
    const bool compactFrame=benchMode==10400||benchMode==16000;
    if(compactFrame)benchMode-=10000;
    if(benchMode==400||benchMode==6000){
#include "air-cost.cpp"
    }
#endif
    if(benchMode>=0){
#include "pace.cpp"
    }
    assert(evaluate(LR"(typeof createPulseStudio==='undefined'&&airStudioPack===true&&typeof PulseLookup.pick==='function'&&typeof Terminal==='undefined')")==true);
#include "air-cycles.cpp"
#include "air-residency.cpp"
#include "idle.cpp"
#include "frames.cpp"
    if(benchMode==-1){
        assert(evaluate(L"typeof createAirTools==='undefined'")==true);
        surface.loadModule(desk::Surface::Module::Tools);
        surface.loadModule(desk::Surface::Module::Tools);
        assert(pump([&]{return !surface.loadingTools;}));
        assert(surface.loadedTools&&evaluate(L"typeof createAirTools==='function'")==true);
    }
    surface.loadTerminal();
    assert(pump([&]{return !surface.loadingTerminal;}));
    assert(surface.loadedTerminal&&evaluate(LR"(typeof Terminal==='function'&&typeof FitAddon.FitAddon==='function')")==true);
    assert(evaluate(LR"((()=>{document.querySelector('[data-a="page:3"]').click();return true})())")==true);
    command("studioModule");
    command("studioLoad");
    surface.send({{"studio",J::object()}});
    assert(evaluate(L"typeof createPulseStudio==='undefined'&&!document.querySelector('#studioMount > div')")==true);
    surface.loadStudio();
    surface.loadStudio(); // coalesced, one module and one instance
    assert(pump([&]{return !surface.loadingStudio;}));
    assert(surface.loadedStudio&&evaluate(L"typeof createPulseStudio==='function'&&typeof studioEnglish==='function'&&typeof studioLocale==='function'")==true);
    auto stage=LR"((()=>!!document.querySelector('#studioMount > div')?.shadowRoot?.querySelector('[data-node="1"]'))())";
    bool mounted=false;
    for(int i=0;i<60&&!mounted;i++){
        mounted=evaluate(stage)==true;
        if(!mounted)Sleep(25);
    }
    if(!mounted){
        std::cerr<<evaluate(LR"([document.readyState,!!document.querySelector('#studioMount'),typeof studio,typeof studioState,document.querySelector('#studioMount')?.children.length])").dump()<<std::endl;
        return 2;
    }
    auto observation=evaluate(LR"((()=>{try{
        const root=document.querySelector('#studioMount > div').shadowRoot;
        root.querySelector('[data-a=routes]').click();
        const ready=root.querySelectorAll('.routes [data-visit]').length>=2;
        root.querySelector('[data-a=routes]').click();
        const library=root.querySelector('[data-a=add]');
        if(root.querySelector('[data-find]'))library.click();
        if(root.querySelector('[data-find]'))return 'library did not close';
        library.click();
        return [ready,root.querySelector('.libtop small')?.textContent.trim(),root.querySelectorAll('.items [data-type]').length]
    }catch(error){return String(error.message)}})())");
    std::cout<<"Event map and library "<<observation.dump()<<std::endl;
    const auto errors=evaluate(L"window.qaErrors");
    if(!errors.empty())std::cerr<<"Script errors "<<errors.dump()<<std::endl;
    assert(errors.empty()&&observation==J::array({true,"48",6}));
    assert(evaluate(L"typeof createActionGuide==='undefined'")==true);
    assert(evaluate(LR"((()=>{document.querySelector('#studioMount > div').shadowRoot.querySelector('.tools [data-guide="new"]').click();return true})())")==true);
    command("guideModule");
    surface.loadStudio(true);surface.loadStudio(true);
    assert(pump([&]{return !surface.loadingGuide;}));
    assert(surface.loadedGuide&&surface.loadedStudio&&evaluate(L"typeof createActionGuide==='function'")==true);
    auto initGuide=command("guide");
    assert(initGuide.at("op")=="init");
    auto ticket=initGuide.at("token");
    surface.send({{"guide",{{"op","init"},{"code","ok"},{"token",ticket}}}});
    assert(evaluate(LR"((()=>{
        window.guideButton=k=>document.querySelector('#actionGuide')?.shadowRoot?.querySelector('[data-g="'+k+'"]');
        guideButton('demo').click();guideButton('preset').click();guideButton('check').click();
        return document.querySelector('#actionGuide').shadowRoot.querySelectorAll('li[data-index]').length
    })())")==4);
    assert(evaluate(LR"((()=>{guideButton('review').click();guideButton('save').click();return !document.querySelector('#actionGuide')})())")==true);
    assert(command("guide").at("op")=="reset");
    assert(evaluate(L"qaErrors.length")==0);
#ifdef AIR_APP_GUIDE_TEST
    if(benchMode==-8)return windowGuideTrial(surface,command,evaluate,pump);
#endif
#ifdef AIR_GUIDE_TEST
    if(benchMode==-7){
#include "air-guide.cpp"
    }
#endif
    // A real save can exceed the old 320k bridge budget. Only the board
    // envelope qualifies. This parent never executes any application command.
    assert(evaluate(LR"((()=>{
        const text='a'.repeat(356000);
        chrome.webview.postMessage({cmd:'oversized',text});
        chrome.webview.postMessage({cmd:'studio',text});
        return true
    })())")==true);
    assert(pump([&]{return std::any_of(surface.inbox.begin(),surface.inbox.end(),[](auto& item){return item.at("cmd")=="studio";});}));
    for(auto& item:surface.inbox)assert(item.at("cmd")!="oversized");
    assert(command("studio").at("text").get<std::string>().size()==356000);
    assert(!IsWindowVisible(surface.window)&&!surface.visible());
    auto costOfRenderer=[&]{
        pulse::PulseCosts local;
        local.web=desk::meter::webProcesses(surface.web.Get());
        if(!desk::meter::available)return pulse::PulseCosts::Part{};
        assert(std::find(local.web.begin(),local.web.end(),GetCurrentProcessId())==local.web.end());
        local.begin(GetCurrentProcessId(),0,GetTickCount64(),1);
        assert(pulse::resident(nullptr,&local).has_value()&&local.good);
        assert(local.parts[pulse::PulseCosts::MonitorApp].count==1);
        return local.parts[pulse::PulseCosts::Web];
    };
    J fake={{"memory",69},{"cpu",12},{"total",16384},{"free",5079},{"vm",1080},{"active",0},{"title","Original"},
        {"series",J::array({J::array({3000,70,23,4782,1004,311,65,41}),J::array({0,69,12,5079,1080,304,62,18})})},
        {"details",{{"ready",true},{"pulse",304},{"appCpu",18}}},{"trial",{{"active",false},{"serial",0}}},{"comparison",nullptr}};
    // Some runtimes treat a hidden parent as a hidden document even when
    // the controller is active. Such documents intentionally skip UI timings.
    assert(SUCCEEDED(surface.controller->put_IsVisible(TRUE)));
    surface.send({{"modes",desk::modes::defaults()},{"targets",J::array()},{"modeStatus",fake}});
    assert(evaluate(LR"((()=>{
        document.querySelector('[data-a="page:9"]').click();
        document.querySelector('[data-a="dxScope:2"]').click();
        document.querySelector('#dxCompare [data-a="dxPlan"]').click();
        const sel=document.querySelector('#dxChoice');
        sel.value='s10';sel.dispatchEvent(new Event('change',{bubbles:true}));
        return document.querySelector('#dxScopes').innerText.includes('304 MiB')
            &&document.querySelectorAll('#dxTable > .dxRow.dxParts:not(.dxCol)').length===3
            &&(document.hidden||document.querySelectorAll('#dxTiming > .dxRow.dxTiming:not(.dxCol)').length>0)
    })())")==true);
    ComPtr<ICoreWebView2_19> modern;
    if(SUCCEEDED(surface.web.As(&modern))){
        auto settle=[&](DWORD ms){
            auto began=GetTickCount64();
            assert(pump([&]{return GetTickCount64()-began>=ms;}));
        };
        for(int run=0;run<3;++run){
            COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL level{};
            assert(SUCCEEDED(surface.controller->put_IsVisible(TRUE)));
            surface.economize(false);
            assert(SUCCEEDED(modern->get_MemoryUsageTargetLevel(&level))&&level==COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL);
            // Warm the same document, tab, data and settings before each pair.
            for(int i=0;i<5;++i){
                fake["memory"]=65+i;
                surface.send({{"modeStatus",fake}});
                settle(100);
            }
            settle(1500);
            auto normal=costOfRenderer();
            if(desk::meter::available)assert(normal.count>0&&normal.working&&normal.privateBytes);
            surface.message(surface.window,WM_SHOWWINDOW,FALSE,0);
            assert(SUCCEEDED(modern->get_MemoryUsageTargetLevel(&level))&&level==COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_LOW);
            settle(2000);
            auto quietCost=costOfRenderer();
            if(normal.count&&quietCost.count)std::cout<<"Isolated WebView2 before/hidden "<<run+1<<" (MiB): private "<<normal.privateBytes/1048576.<<" / "
                <<quietCost.privateBytes/1048576.<<", summed working sets "<<normal.working/1048576.<<" / "<<quietCost.working/1048576.
                <<", count "<<normal.count<<" / "<<quietCost.count<<std::endl;
            surface.message(surface.window,WM_SHOWWINDOW,TRUE,0);
            assert(SUCCEEDED(modern->get_MemoryUsageTargetLevel(&level))&&level==COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL);
            assert(evaluate(LR"(document.querySelector('#dxChoice').value==='s10')")==true);
            assert(evaluate(LR"(typeof createPulseStudio==='function'&&qaErrors.length===0)")==true);
        }
        std::cout<<"Dashboard memory target restored over three cycles without reloading the document."<<std::endl;
    }
    const auto birth=surface.incarnation;
    surface.message(surface.window,WM_APP+90,birth,COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_UNRESPONSIVE);
    assert(surface.ready&&surface.retryButton);
    auto alive=command("rendererAlive");surface.dispatch(alive);
    assert(!surface.retryButton&&surface.ready);
    surface.inbox.push_back({{"cmd","answer"},{"serial",17},{"yes",true}});
    surface.message(surface.window,WM_APP+90,birth,COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED);
    assert(!surface.ready&&surface.inbox.empty()&&surface.incarnation>birth);
    command("ready");surface.ready=true;
    surface.message(surface.window,WM_APP+90,birth,COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED);
    assert(surface.ready&&surface.failures==1);
    surface.send({{"init",J::object()},{"page",0},{"config",config}});
    command("view");
    assert(evaluate(LR"(document.querySelector('[data-nav="0"]').getAttribute('aria-current')==="page")")==true);
    surface.failures=2;surface.lastFailure=GetTickCount64();
    surface.retry(false);assert(!surface.web&&surface.retryButton);
    surface.retry(true);assert(!surface.retryButton&&surface.failures==1);
    command("ready");surface.ready=true;
    std::cout<<"Dashboard recovery, responsive probe, no stale replay, bounded retries and manual retry passed."<<std::endl;
    // Hidden test parent. Stale generations must not install a dictionary.
    surface.invalidateFrames();
    assert(!surface.deliver(desk::DashboardFrame::encode(J{{"iconKeys",J::array({4})}},1,0)));
    assert(!surface.deliver(desk::DashboardFrame::encode(J::object(),(surface.view==0?1:0),surface.frameGeneration)));
    assert(surface.knownIcons.empty());
    surface.controller->Close();surface.web.Reset();surface.controller.Reset();
    DestroyWindow(surface.window);surface.window=nullptr;
    std::cout<<"Packaged WebView2 navigation, Studio, 48 library entries and bridge budgets passed."<<std::endl;
    return 0;
}
