// An actual dashboard and a second InPrivate controller share one *hidden*
// native parent. The test adapter accepts loopback only. No UI command reaches
// the production dispatcher, the installed profile, or the user's desktop.
    namespace net=desk::connections;
    namespace ui=pulse::interactive;
    wchar_t textPort[8]{};
    auto length=GetEnvironmentVariableW(L"PULSE_VIEW_PORT",textPort,8);
    assert(length>0&&length<8&&_wtoi(textPort)>1024&&_wtoi(textPort)<=65535);
    wchar_t scenario[4]{};
    GetEnvironmentVariableW(L"AIR_TEST_TRIP",scenario,4);
    const bool reportTest=scenario[0]==L'2',tourTest=reportTest||scenario[0]==L'1';
    const auto url="http://127.0.0.1:"+std::to_string(_wtoi(textPort))+(reportTest?"/desk":tourTest?"/study":"/design");
    const auto request=[&](const char* op){
        J message;
        assert(pump([&]{
            while(!surface.inbox.empty()){
                auto item=std::move(surface.inbox.front());surface.inbox.pop_front();
                if(item.at("cmd")!="guide")continue;
                if(item.at("op")!=op)continue;
                message=std::move(item);return true;
            }
            return false;
        }));
        return message;
    };
    assert(!desk::primary.web&&!desk::primary.window&&!desk::primary.controller&&!desk::primary.ready);
    assert(!IsWindowVisible(surface.window));
    // Forward callback results to the real, isolated renderer. The fixture
    // controls desktop visibility and approvals, never the chosen selectors.
    desk::primary.web=surface.web;desk::primary.ready=true;
    desk::primary.controller=surface.controller;
    net::setup::Session session;
    assert(evaluate(LR"((()=>{
        window.guideRoot=()=>document.querySelector('#actionGuide')?.shadowRoot;
        if(document.hidden)Object.defineProperty(document,'hidden',{value:false,configurable:true});
        document.querySelector('#studioMount > div').shadowRoot.querySelector('.tools [data-guide="new"]').click()
        return !!guideRoot()
    })())")==true);
    session.handle(request("init"),false);
    auto fillUrl=dashboard::wide("(()=>{const a=guideRoot().querySelector('[data-field=url]');a.value='"+url+"';a.dispatchEvent(new Event('input',{bubbles:true}));guideButton('next').click();return true})()");
    if(reportTest)assert(evaluate(L"guideRoot().querySelector('[data-field=write]').click();true")==true);
    assert(evaluate(fillUrl.c_str())==true);
    auto startGuide=request("site");
    assert(startGuide.at("url")==url&&startGuide.at("write")==reportTest);
    assert(!desk::busy);
    desk::busy=true;
    session.halt=std::make_shared<std::atomic<bool>>(false);
    try{session.beginWeb(startGuide);assert(false);}catch(const desk::Prompt& q){
        assert(q.text.find(L"127.0.0.1")!=std::wstring::npos);
        assert(!session.working());desk::accepted=q.text;
    }
    session.beginWeb(startGuide);
    assert(session.working()&&desk::accepted.empty()&&session.berth&&session.page);
    const auto until=GetTickCount64()+30000;
    auto waitUpdate=[&](const char* code){
        while(GetTickCount64()<until){
            MSG msg;
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
            if(session.berth->item->requested)session.berth->item->parent=surface.window;
            bool available=false;
            {
                std::lock_guard lock(session.page->guard);
                if(!session.page->updates.empty()){
                    auto& update=session.page->updates.front();
                    std::cout<<"Attached controller: "<<code<<" / "<<update.code<<std::endl;
                    assert(update.code==code);
                    if(update.code=="checked"){
                        const std::vector<std::string> expected=reportTest?std::vector<std::string>{"route","route","ready","ready","ready"}:
                            tourTest?std::vector<std::string>{"route","route","ready"}:std::vector<std::string>{"ready"};
                        assert(update.results==expected);
                    }
                    if(update.code=="located")assert(update.status=="ready"&&update.options.empty());
                    available=true;
                }
            }
            if(available){
                if(tourTest&&session.learning.active()){
                    ui::Update next;
                    {std::lock_guard lock(session.page->guard);next=session.page->updates.front();session.page->updates.clear();}
                    session.webStudy(next);
                }else session.poll();
                return true;
            }
            if(session.job.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
                std::cerr<<"Unexpected private session exit "<<session.job.get().code<<std::endl;return false;
            }
            Sleep(8);
        }
        return false;
    };
    assert(waitUpdate("picking"));
#include "study-roundtrip.cpp"
    const auto pane=FindWindowExW(surface.window,nullptr,L"PulseScopedBrowser",nullptr);
    const auto cover=pane?FindWindowExW(pane,nullptr,L"AirkeepPageSelector",nullptr):nullptr;
    assert(cover&&GetParent(pane)==surface.window&&!IsWindowVisible(pane));
    RECT bounds{};assert(GetClientRect(cover,&bounds)&&bounds.right>=120&&bounds.bottom>85);
    if(!tourTest){
    for(auto line:{2,5}){
        LPARAM where=MAKELPARAM(bounds.right/4,(12*line+6)*bounds.bottom/100);
        assert(PostMessageW(cover,WM_MOUSEMOVE,0,where)&&PostMessageW(cover,WM_LBUTTONDOWN,MK_LBUTTON,where)&&PostMessageW(cover,WM_LBUTTONUP,0,where));
        assert(waitUpdate(line==2?"protected":"picked"));
        assert(evaluate(L"guideRoot().querySelectorAll('li[data-index]').length")==(line==2?0:1));
    }
    assert(evaluate(L"guideRoot().querySelector('[data-field=op]').value")=="read");
    assert(evaluate(L"guideButton('locate').click();true")==true);
    auto locateGuide=request("locate");
    assert(!locateGuide.contains("input")&&locateGuide.at("selector").get<std::string>().find("quantity")!=std::string::npos);
    session.webQuery(locateGuide);
    assert(waitUpdate("located"));
    }
    assert(evaluate(L"guideButton('check').click();true")==true);
    auto probeGuide=request("probe");
    auto checklist=session.list(probeGuide,"");
    if(tourTest){
        if(reportTest){
            assert(checklist.actions.size()==5&&checklist.actions[0].route=="/analytics"&&checklist.actions[1].route=="/reports");
            assert(checklist.actions[2].op=="select"&&checklist.actions[2].input=="This week"&&checklist.actions[3].op=="click");
        }else assert(checklist.actions.size()==3&&checklist.actions[0].route=="/orders"&&checklist.actions[1].route=="/history");
        assert(checklist.actions.back().op=="read"&&checklist.actions.back().condition==(reportTest?"changed":"positive")&&checklist.actions.back().waitSeconds==7);
    }else{
        assert(checklist.actions.size()==1&&checklist.actions.front().op=="read");
        assert(checklist.actions.front().selector.find("quantity")!=std::string::npos);
    }
    session.webQuery(probeGuide);
    assert(waitUpdate("checked"));
    assert(evaluate(L"guideButton('review').click();true")==true);
    session.handle(request("finish"),false);
    assert(pump([&]{session.poll();return !session.working();}));
    assert(!net::dock::active()&&!IsWindow(pane));
    assert(evaluate(L"guideButton('save').click();true")==true);
    auto saving=request("save");
    assert(saving.at("target").at("agent")==false&&saving.at("target").at("write")==tourTest);
    const auto branch=L"Software\\PulseGuideFixture-"+dashboard::wide(net::newId());
    HKEY fixture{};DWORD created{};
    assert(!RegCreateKeyExW(HKEY_CURRENT_USER,branch.c_str(),0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&fixture,&created));
    assert(created==REG_CREATED_NEW_KEY&&!RegOverridePredefKey(HKEY_CURRENT_USER,fixture));
    HKEY fixturePrefs{};
    assert(!RegCreateKeyExW(fixture,pulse::key,0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&fixturePrefs,nullptr));
    RegCloseKey(fixturePrefs);
    try{session.save(saving);assert(false);}catch(const desk::Prompt& q){
        assert(q.text.find(L"127.0.0.1")!=std::wstring::npos&&net::records().empty());desk::accepted=q.text;
    }
    session.save(saving);
    assert(desk::accepted.empty()&&net::catalog(true).empty()&&net::records().size()==1);
    desk::busy=false;
    assert(evaluate(LR"((()=>{
        if(guideRoot())return false
        document.querySelector('#studioMount > div').shadowRoot.querySelector('[data-a=apply]').click()
        return true
    })())")==true);
    auto payload=command("studio");
    auto resultRule=payload.at("rules").back();
    if(tourTest)assert(resultRule.at("graph").front().at("timeout")==127);
    assert(resultRule.at("on")==false&&resultRule.at("t")==7&&resultRule.at("graph").size()==1);
    for(auto privatePart:{"127.0.0.1","quantity","2149","omit-local","password","This week","private-option"})
        assert(resultRule.dump().find(privatePart)==std::string::npos);
    auto step=resultRule.at("graph").front();
    auto rec=net::records().at(step.at("connection").get<std::string>());
    assert(net::valid(step)&&net::allowedActions(rec,step));
    const auto action=net::control(rec,step.at("actions").front());
    assert(action.at("selector")==checklist.actions[0].selector);
    if(!tourTest){
        // Use the fixture hive and the already chosen loopback counter. The
        // value is constant, so a change must fail once, with a private trace.
        namespace graph=desk::flow;
        auto data=net::records();
        auto& watched=data.at(step.at("connection").get<std::string>()).at("controls").front();
        watched["condition"]="changed";watched["waitSeconds"]=1;
        assert(desk::vault::put(net::dbKey,data));
        auto monitored=resultRule;
        monitored["on"]=true;
        desk::rules=J::array({monitored});
        pulse::storeText(dashboard::ruleKey,dashboard::dump(desk::rules));
        graph::recent=J::array();
        assert(graph::beginChain(monitored,GetTickCount64()));
        assert(pump([&]{
            if(auto host=net::dock::pendingHost.load();host&&host->requested)host->parent=surface.window;
            graph::tick(GetTickCount64());
            return !graph::running;
        }));
        const auto waitHistory=graph::config().at("runs");
        assert(waitHistory.size()==1);
        auto& failed=waitHistory.back();
        if(!failed.contains("waits"))std::cerr<<"No waiting diagnostics: "<<failed.dump()<<std::endl;
        assert(failed.at("waits")==J::array({J::array({"1",1,"waitChange"})}));
        assert(failed.at("events").size()==1&&failed.at("events").front().at(1)=="timeout");
        assert(waitHistory==dashboard::load(graph::runsKey,J::array()));
        for(auto privatePart:{"127.0.0.1","quantity","2149","omit-local","password","This week","private-option"})
            assert(waitHistory.dump().find(privatePart)==std::string::npos);
#include "air-input-run.cpp"
        std::cout<<"Timed-out change reached the saved journal once without labels, selectors or values."<<std::endl;
    }
    assert(!RegOverridePredefKey(HKEY_CURRENT_USER,nullptr));
    RegCloseKey(fixture);
    assert(!RegDeleteTreeW(HKEY_CURRENT_USER,branch.c_str()));
    ui::Request replay;
    replay.target=dashboard::wide(rec.at("url"));
    replay.write=tourTest;
    for(auto& actionId:step.at("actions"))replay.actions.push_back(net::localAction(net::control(rec,actionId)));
    const auto deadline=GetTickCount64()+15000;
    auto roundtrip=std::async(std::launch::async,[&]{
        return ui::browser(replay,[&]{return GetTickCount64()<deadline;},[](int,auto&){});
    });
    assert(pump([&]{return roundtrip.wait_for(std::chrono::milliseconds(0))==std::future_status::ready;}));
    const auto readback=roundtrip.get();
    assert(readback.ok&&readback.value==(reportTest?187:tourTest?87:2149));
    assert(evaluate(L"window.qaErrors.length")==0);
    desk::primary.ready=false;desk::primary.controller.Reset();desk::primary.web.Reset();
    surface.controller->Close();surface.web.Reset();surface.controller.Reset();
    DestroyWindow(surface.window);surface.window=nullptr;
    if(reportTest)std::cout<<"Five-step report: found Analytics and Orders, local week only, one click and changed total 187 passed."<<std::endl;
    else if(tourTest)std::cout<<"Two WebViews, MCP consent, two navigation steps, proposed read, disabled draft, encrypted target and replay 87 passed."<<std::endl;
    else std::cout<<"Two WebViews, rejected password, read-only probe, local encrypted target, board draft and isolated replay 2149 passed."<<std::endl;
    return 0;
