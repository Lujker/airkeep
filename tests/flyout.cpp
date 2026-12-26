// The production hover bridge and window on a synthetic taskbar outside the
// virtual desktop. No foreground activation, pointer moves or shell hooks.
int offscreenHover(){
    namespace fly=desk::fly;
    using Clock=std::chrono::steady_clock;
    Apartment apartment;
    if(IsUserAnAdmin())return 2;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const auto wait=[](auto condition){
        const auto until=GetTickCount64()+17000;
        while(!condition()){
            MSG message{};
            while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){
                TranslateMessage(&message);DispatchMessageW(&message);
            }
            if(GetTickCount64()>until)return false;
            if(!condition())MsgWaitForMultipleObjectsEx(0,nullptr,3,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
        return true;
    };
    const int edge=GetSystemMetrics(SM_XVIRTUALSCREEN)-800;
    if(edge<-28500)return 3;
    const RECT work{edge-3200,-2100,edge,-600};
    const RECT stripArea{edge-560,-600,edge-80,-534};
    assert(!MonitorFromRect(&work,MONITOR_DEFAULTTONULL)&&!MonitorFromRect(&stripArea,MONITOR_DEFAULTTONULL));
    fly::testDisplay=work;
    desk::awake::unlocked=true;bell::highlight=true;bell::start=65;
    desk::mail::feed={};
    desk::mail::feed.take({graphs::now(),desk::chronicle::Service,desk::chronicle::Failed,"demo-only","Fixture"});
    auto newAnchor=[&]{
        strip=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"Pulse test anchor",
            WS_POPUP,stripArea.left,stripArea.top,480,66,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        assert(strip&&!MonitorFromWindow(strip,MONITOR_DEFAULTTONULL));
        ShowWindow(strip,SW_SHOWNOACTIVATE);
    };
    newAnchor();
    auto visible=[](){
        return fly::visible()&&fly::pane.ready&&!fly::entryCycle.deadline;
    };
    auto check=[&]{
        assert(wait(visible));
        auto target=fly::pane.window;
        assert(target&&target!=GetForegroundWindow()&&GetFocus()!=target);
        assert((GetWindowLongW(target,GWL_EXSTYLE)&WS_EX_NOACTIVATE)!=0);
        assert(SendMessageW(target,WM_MOUSEACTIVATE,0,0)==MA_NOACTIVATE);
        assert(!MonitorFromWindow(target,MONITOR_DEFAULTTONULL));
        RECT position{};assert(GetWindowRect(target,&position));
        auto expected=bell::placement(fly::anchor,work,dpi,true);
        assert(EqualRect(&position,&expected));
        assert(fly::kind==fly::Kind::Hover&&fly::entryCycle.id);
    };
    auto start=Clock::now();
    fly::peek();check();
    auto elapsed=[](auto t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();};
    auto cold=elapsed(start);
    auto host=fly::pane.window;auto document=fly::pane.web.Get();
    std::vector<double> times;
    for(int pass=0;pass<100;pass++){
        const DWORD old=fly::entryCycle.id;
        fly::hide(true);assert(!IsWindowVisible(host));
        dpi=96+24*(pass%5);
        auto t=Clock::now();
        fly::peek();
        assert(!fly::visible()&&fly::entryCycle.deadline&&fly::entryCycle.id!=old);
        fly::pane.inbox.push_back({{"cmd","painted"},{"visit",old}});
        fly::process();assert(!fly::visible());
        check();times.push_back(elapsed(t));
        assert(fly::pane.web.Get()==document&&fly::pane.window==host);
        if(pass%20==0){
            DestroyWindow(strip);strip=nullptr;
            fly::tick();assert(!fly::visible());
            newAnchor();
        }
    }
    auto before=fly::generation;
    desk::mail::feed.prefs.privateText=true;desk::mail::publish();
    assert(fly::generation>before&&!fly::entryCycle.exposed);check();
    assert(!fly::entryCycle.exposed);
    desk::awake::unlocked=false;fly::tick();
    assert(!fly::pane.window&&!fly::pane.controller&&!fly::pane.web&&!fly::visible());
    DestroyWindow(strip);strip=nullptr;
    std::sort(times.begin(),times.end());
    std::cout<<"Offscreen hover: five scale inputs, five anchor restarts, 100 visits, privacy reset and simulated lock. "
        <<"Cold ms "<<cold<<", warm median "<<times[49]<<", warm p95 "<<times[94]<<std::endl;
    return 0;
}
