// Optional desktop inbox. Separate minimal document and an allowlisted bridge.
// No automation, file, terminal, service or shell action from this surface.
namespace desk::fly {
Surface pane;
enum class Kind { Hidden, Hover, Active };
Kind kind=Kind::Hidden;
RECT anchor{};
bool onBar{};
ULONGLONG leftAt{},releaseAt{},generation{};
bool keyAnchor=false,showSettings=false,menuOpen=false;
unsigned lastSent{};
// Reopening the warm controller must never replay actions or expose a
// sensitive frame from another visit. The OS window stays hidden until the
// renderer acknowledges the new, already filtered document.
struct Visit {
    DWORD counter{},id{};
    ULONGLONG deadline{};
    bool exposed{};
    void end(){id=0;deadline=0;}
    void dispose(){end();exposed=false;}
    bool recycle(bool privacy)const{return exposed&&privacy;}
    bool current(DWORD value)const{return id!=0&&value==id;}
    bool expired(ULONGLONG now)const{return deadline&&now>=deadline;}
    void start(ULONGLONG now){
        if(++counter==0)++counter;
        id=counter;deadline=now+3000;
    }
    bool accept(DWORD value,ULONGLONG now){
        if(!current(value)||!deadline||expired(now))return false;
        deadline=0;return true;
    }
} entryCycle;
void release();
void enter(Kind,bool,bool,bool fromBar=false);
void privacyChanged(){
    if(!entryCycle.recycle(mail::feed.prefs.privateText))return;
    const auto state=kind;
    const bool byKey=keyAnchor,options=showSettings,byBar=onBar;
    release();
    if(state!=Kind::Hidden)enter(state,byKey,options,byBar);
}

#ifdef PULSE_TEST
// The extra test mode is an offscreen hover only. Never activate a window
// or consult the real taskbar to position it in this harness.
std::optional<RECT> testDisplay;
#endif
bool presentation(){
#ifdef PULSE_TEST
    if(testDisplay)return false;
#endif
    QUERY_USER_NOTIFICATION_STATE state{};
    return FAILED(SHQueryUserNotificationState(&state))||state==QUNS_PRESENTATION_MODE||state==QUNS_NOT_PRESENT;
}
bool visible(){return pane.window&&IsWindowVisible(pane.window)&&kind!=Kind::Hidden;}
bool place(){
    if(!pane.window||kind==Kind::Hidden)return false;
    if(onBar){if(!islands::window||!IsWindowVisible(islands::window)||!GetWindowRect(islands::window,&anchor))return false;}
    else if(!keyAnchor){
        if(!IsWindowVisible(strip)||bell::start<0||!GetWindowRect(strip,&anchor))return false;
        anchor.left+=MulDiv(bell::start,dpi,96);
    }
    MONITORINFO m{sizeof(m)};
#ifdef PULSE_TEST
    if(testDisplay)m.rcWork=*testDisplay;
    else
#endif
    if(!GetMonitorInfoW(MonitorFromRect(&anchor,MONITOR_DEFAULTTONEAREST),&m))return false;
    auto r=onBar?airrow::placeMail(anchor,m.rcWork,dpi,kind==Kind::Hover):bell::placement(anchor,m.rcWork,dpi,kind==Kind::Hover);
    if(IsRectEmpty(&r))return false;
#ifdef PULSE_TEST
    if(testDisplay&&(kind!=Kind::Hover||MonitorFromRect(&r,MONITOR_DEFAULTTONULL)))return false;
#endif
    RECT previous{};if(GetWindowRect(pane.window,&previous)&&EqualRect(&r,&previous))return true;
    return SetWindowPos(pane.window,HWND_TOPMOST,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE)!=FALSE;
}
J snapshot(bool privacy){
    auto snapshot=mail::payload(true);
    auto& letters=snapshot.at("rows");
    if(privacy){
        for(auto& row:letters){
            auto& e=row.at("e");e[3]="";e[4]="";
            for(auto k:{"text","title","by","progress","client","project","thread","urgent"})row.erase(k);
        }
    }
    return snapshot;
}
void refresh(bool focus=false,bool rejected=false){
    if(!pane.ready||kind==Kind::Hidden)return;
    if(entryCycle.recycle(mail::feed.prefs.privateText)){privacyChanged();return;}
    const bool privacy=mail::feed.prefs.privateText;
    auto data=snapshot(privacy);
    data["rejected"]=rejected;
    entryCycle.exposed|=!privacy;
    pane.send({{"mail",std::move(data)},{"peek",kind==Kind::Hover},{"ru",russian},
        {"settings",showSettings},{"focus",focus},{"visit",entryCycle.id},{"ack",entryCycle.deadline!=0}});
    lastSent=mail::feed.revision;
    showSettings=false;
}
void hide(bool force){
    if(kind==Kind::Hidden||(!force&&kind==Kind::Active))return;
    kind=Kind::Hidden;onBar=false;showSettings=false;entryCycle.end();
    if(pane.ready)pane.send({{"suspend",true}});
    if(pane.window){
        KillTimer(pane.window,19);
        ShowWindow(pane.window,SW_HIDE);
        if(pane.controller){pane.controller->put_IsVisible(FALSE);pane.economize(true);}
        releaseAt=GetTickCount64()+20000;
    }
}
void release(){
    hide(true);++generation;releaseAt=0;lastSent=0;
    entryCycle.dispose();pane.detach();
    if(pane.window){auto h=pane.window;pane.window=nullptr;DestroyWindow(h);}
}
void presentVisit(){
    if(!pane.ready||kind==Kind::Hidden||!pane.window||!entryCycle.id||entryCycle.deadline)return;
    if(!awake::unlocked||presentation()||!place()){hide(true);return;}
    if(entryCycle.recycle(mail::feed.prefs.privateText)){privacyChanged();return;}
    const bool focus=kind==Kind::Active;
    SetWindowLongPtrW(pane.window,GWL_EXSTYLE,WS_EX_TOPMOST|WS_EX_TOOLWINDOW|(focus?0:WS_EX_NOACTIVATE));
    ShowWindow(pane.window,focus?SW_SHOW:SW_SHOWNOACTIVATE);
    if(focus){
        SetForegroundWindow(pane.window);
        pane.controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
    }
    SetTimer(pane.window,19,160,nullptr);
}
void displayReady(){
    if(!pane.ready||kind==Kind::Hidden||!pane.window)return;
    if(!awake::unlocked||presentation()||!place()){hide(true);return;}
    if(entryCycle.recycle(mail::feed.prefs.privateText)){privacyChanged();return;}
    const bool hidden=!IsWindowVisible(pane.window);
    if(hidden)entryCycle.start(GetTickCount64());
    pane.economize(false);pane.bounds();
    pane.controller->put_IsVisible(TRUE);
    SetTimer(pane.window,19,160,nullptr);
    refresh(kind==Kind::Active);
    if(!hidden)presentVisit();
}
void fallback(){
    bool expand=kind==Kind::Active&&awake::unlocked&&!presentation()&&!mail::feed.prefs.privateText;
    release();if(expand)openMail();
}
void navigate(const J& j){
    auto where=j.value("where","");
    if(where=="full"){hide(true);openMail();return;}
    if(mail::feed.prefs.privateText||(where!="jump"&&where!="history"))return;
    auto data=mail::payload(true);
    for(auto& row:data.at("rows"))if(j.at("id")==row.at("id")&&row.at("e").at(1)<mail::agents){
        J visit={{"where",where},{"e",row.at("e")}};
        hide(true);
        if(show(-1)){
            if(primary.ready)primary.send({{"mailVisit",visit}});
            else mail::pendingVisit=visit;
        }
        return;
    }
}
void process(){
    while(!pane.inbox.empty()){
        auto j=std::move(pane.inbox.front());pane.inbox.pop_front();
        try{
            auto type=j.at("cmd").get<string>();
            if(type=="ready"&&!pane.ready){pane.ready=true;displayReady();continue;}
            if(!pane.ready||kind==Kind::Hidden||!entryCycle.current(j.value("visit",0u)))continue;
            if(type=="painted"){
                if(entryCycle.accept(j.at("visit").get<DWORD>(),GetTickCount64()))presentVisit();
                continue;
            }
            if(entryCycle.deadline)continue;
            if(type=="hide"){hide(true);continue;}
            if(!awake::unlocked||presentation()){hide(true);continue;}
            if(type=="pin"||type=="options"){
                kind=Kind::Active;showSettings=type=="options";displayReady();continue;
            }
            if(kind!=Kind::Active)continue;
            if(type=="visit"){navigate(j);continue;}
            if(type=="edit"){
                auto op=j.at("op").get<string>();
                if(!connections::oneOf(op,{"clear","seen","read","later","pin","reply","remove","test","settings"}))continue;
                if(mail::feed.prefs.privateText&&!connections::oneOf(op,{"seen","settings","test"}))continue;
                if(!mail::initialized||IsUserAnAdmin())continue;
                if(op=="settings"&&entryCycle.exposed&&j.at("prefs").value("private",false))showSettings=true;
                if(op=="test")mail::handle(j);
                else{
                    if(!letterbox::edit(j)&&!mail::feed.edit(j,graphs::now())){refresh(false,true);continue;}
                    if(op=="settings"||op=="clear")mail::flush();
                    mail::publish();
                }
                refresh();
            }
        }catch(...){refresh(false,true);}
    }
}
void hoverTimer(){
    auto now=GetTickCount64();
    if(!awake::unlocked){release();return;}
    if(kind!=Kind::Hover)return;
#ifdef PULSE_TEST
    if(testDisplay&&bell::highlight)return;
#endif
    POINT pt{};
    if(!GetCursorPos(&pt)||(!inside(pane.window,pt)&&!(onBar?inside(islands::window,pt):(inside(strip,pt)&&bell::highlight)))){
        if(!leftAt)leftAt=now;
        if(now-leftAt>=360)hide();
    }else leftAt=0;
}
LRESULT CALLBACK procedure(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
      case WM_MOUSEACTIVATE:if(kind!=Kind::Active)return MA_NOACTIVATE;break;
      case WM_ACTIVATE:if(LOWORD(wp)==WA_INACTIVE&&kind==Kind::Active&&!menuOpen)hide(true);break;
      case WM_SIZE:if(h==pane.window)pane.bounds();return 0;
      case WM_DPICHANGED:case WM_DISPLAYCHANGE:case WM_SETTINGCHANGE:
        if(h==pane.window&&visible()&&!place())hide(true);
        return 0;
      case WM_KEYDOWN:if(wp==VK_ESCAPE){hide(true);return 0;}break;
      case WM_TIMER:if(wp==19){hoverTimer();return 0;}break;
      case WM_CLOSE:hide(true);return 0;
      case WM_APP+88:if(h==pane.window&&wp==pane.incarnation)fallback();return 0;
      case WM_APP+89:if(h==pane.window)process();return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
bool create(){
    auto instance=GetModuleHandleW(nullptr);
    WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=procedure;cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    cls.lpszClassName=L"WslPulseNotificationView";cls.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    RegisterClassW(&cls);
    auto h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"Airkeep",
       WS_POPUP|WS_CLIPCHILDREN,0,0,200,200,nullptr,nullptr,instance,nullptr);
    if(!h)return false;
    pane.window=h;pane.auxiliary=113;pane.persistView=false;
    if(!place())return false;
    PWSTR folder{};
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&folder)))return false;
    wstring data=wstring(folder)+L"\\WSL Pulse\\WebView";CoTaskMemFree(folder);
#ifdef PULSE_TEST
    data=std::filesystem::absolute(L"build/fixtures/Bell").wstring();
#endif
    const auto token=++generation;
    auto opened=Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [h,token](HRESULT result,ICoreWebView2Environment* env)->HRESULT{
            if(h!=pane.window||token!=generation)return S_OK;
            auto connect=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                [h,token](HRESULT status,ICoreWebView2Controller* ctrl)->HRESULT{
                    if(h!=pane.window||token!=generation){if(ctrl)ctrl->Close();return S_OK;}
                    if(FAILED(status)||!ctrl||FAILED(pane.attach(h,ctrl)))PostMessageW(h,WM_APP+88,pane.incarnation,0);
                    else if(kind==Kind::Hidden)ctrl->put_IsVisible(FALSE);
                    return S_OK;
                });
            if(FAILED(result)||!env||FAILED(env->CreateCoreWebView2Controller(h,connect.Get())))PostMessageW(h,WM_APP+88,pane.incarnation,0);
            return S_OK;
        });
    return SUCCEEDED(CreateCoreWebView2EnvironmentWithOptions(nullptr,data.c_str(),nullptr,opened.Get()));
}
ULONGLONG launched{};
void enter(Kind next,bool fromKey,bool settings=false,bool fromBar){
    if(!awake::unlocked||IsUserAnAdmin()||presentation())return;
    if(next==Kind::Hover&&kind==Kind::Active)return;
    kind=next;onBar=fromBar;keyAnchor=fromKey;showSettings=settings;
    leftAt=0;releaseAt=0;
    if(fromKey&&!fromBar){
        POINT pt{};GetCursorPos(&pt);MONITORINFO info{sizeof(info)};
        if(GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&info))anchor={info.rcWork.right-8,info.rcWork.bottom,info.rcWork.right-8,info.rcWork.bottom};
        else anchor={pt.x,pt.y,pt.x,pt.y};
    }
    if(!pane.window){launched=GetTickCount64();if(!create()){fallback();return;}}
    if(pane.ready)displayReady();
    else SetTimer(pane.window,19,160,nullptr);
}
void peek(){enter(Kind::Hover,false);}
void toggle(bool fromKey){
    if(kind==Kind::Active){hide(true);return;}
    enter(Kind::Active,fromKey);
}
void context(){
    menuOpen=true;
    hide(true);auto m=CreatePopupMenu();
    AppendMenuW(m,MF_STRING,1,tr(L"Open notifications",L"Открыть уведомления"));
    AppendMenuW(m,MF_STRING|(mail::feed.prefs.quiet?MF_CHECKED:0),2,tr(L"Do not disturb",L"Не беспокоить"));
    AppendMenuW(m,MF_STRING,3,tr(L"Quiet hours and delivery",L"Тихие часы и доставка"));
    POINT pointer{};GetCursorPos(&pointer);SetForegroundWindow(panel);
    int picked=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pointer.x,pointer.y,0,panel,nullptr);
    DestroyMenu(m);PostMessageW(panel,WM_NULL,0,0);menuOpen=false;
    if(picked==1||picked==3)enter(Kind::Active,false,picked==3);
    if(picked==2){
        auto proposed=mail::feed.prefs.pack();proposed["quiet"]=!mail::feed.prefs.quiet;
        mail::handle({{"op","settings"},{"prefs",proposed}});
    }
}
void tick(){
    static unsigned seen=0;
    if(seen!=mail::feed.revision){
        auto counts=mail::payload(false);
        bell::unread=counts.at("unread");bell::waiting=counts.at("waiting");bell::muted=counts.at("muted");
        seen=mail::feed.revision;
        if(bell::enabled&&widget&&bell::start>=0)drawStrip();
    }
    if(!pane.window)return;
    if(entryCycle.recycle(mail::feed.prefs.privateText)){privacyChanged();return;}
    if(entryCycle.expired(GetTickCount64())){fallback();return;}
    if(releaseAt&&GetTickCount64()>=releaseAt){release();return;}
    if(kind==Kind::Hidden)return;
    if(!pane.ready&&GetTickCount64()>launched+12000){fallback();return;}
    if(!awake::unlocked||presentation()){release();return;}
    if(!keyAnchor&&(bell::start<0||!IsWindowVisible(strip))&&kind==Kind::Active){
        // A pinned flyout stays accessible while the taskbar auto-hides.
        keyAnchor=true;
    }
    if(!place()){hide(true);return;}
    if(lastSent!=mail::feed.revision&&!entryCycle.deadline)refresh();
}
}
