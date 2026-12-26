// Optional desktop inbox. Separate minimal document and an allowlisted bridge.
// No automation, file, terminal, service or shell action from this surface.
namespace desk::fly {
Surface pane;
enum class Kind { Hidden, Hover, Active };
Kind kind=Kind::Hidden;
RECT anchor{};
ULONGLONG leftAt{},releaseAt{},generation{};
bool keyAnchor=false,showSettings=false,menuOpen=false;
unsigned lastSent{};
bool presentation(){
    QUERY_USER_NOTIFICATION_STATE state{};
    return FAILED(SHQueryUserNotificationState(&state))||state==QUNS_PRESENTATION_MODE||state==QUNS_NOT_PRESENT;
}
bool visible(){return pane.window&&IsWindowVisible(pane.window)&&kind!=Kind::Hidden;}
bool place(){
    if(!pane.window||kind==Kind::Hidden)return false;
    if(!keyAnchor){
        if(!IsWindowVisible(strip)||bell::start<0||!GetWindowRect(strip,&anchor))return false;
        anchor.left+=MulDiv(bell::start,dpi,96);
    }
    MONITORINFO m{sizeof(m)};
    if(!GetMonitorInfoW(MonitorFromRect(&anchor,MONITOR_DEFAULTTONEAREST),&m))return false;
    auto r=bell::placement(anchor,m.rcWork,dpi,kind==Kind::Hover);
    if(IsRectEmpty(&r))return false;
    RECT previous{};if(GetWindowRect(pane.window,&previous)&&EqualRect(&r,&previous))return true;
    return SetWindowPos(pane.window,HWND_TOPMOST,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE)!=FALSE;
}
J snapshot(bool privacy){
    auto snapshot=mail::payload(true);
    auto& letters=snapshot.at("rows");
    if(privacy){
        for(auto& row:letters){
            auto& e=row.at("e");e[3]="";e[4]="";
            for(auto k:{"text","title","by","progress"})row.erase(k);
        }
    }
    return snapshot;
}
void refresh(bool focus=false,bool rejected=false){
    if(!pane.ready||kind==Kind::Hidden)return;
    auto data=snapshot(mail::feed.prefs.privateText);
    data["rejected"]=rejected;
    pane.send({{"mail",std::move(data)},{"peek",kind==Kind::Hover},{"ru",russian},{"settings",showSettings},{"focus",focus}});
    lastSent=mail::feed.revision;
    showSettings=false;
}
void hide(bool force){
    if(kind==Kind::Hidden||(!force&&kind==Kind::Active))return;
    kind=Kind::Hidden;showSettings=false;
    if(pane.window){
        KillTimer(pane.window,19);
        ShowWindow(pane.window,SW_HIDE);
        if(pane.controller){pane.controller->put_IsVisible(FALSE);pane.economize(true);}
        releaseAt=GetTickCount64()+20000;
    }
}
void release(){
    hide(true);++generation;releaseAt=0;lastSent=0;
    pane.ready=false;pane.inbox.clear();pane.initialUrl.clear();
    if(pane.controller)pane.controller->Close();
    pane.controller.Reset();pane.web.Reset();
    if(pane.window){auto h=pane.window;pane.window=nullptr;DestroyWindow(h);}
}
void displayReady(){
    if(!pane.ready||kind==Kind::Hidden||!pane.window)return;
    if(!awake::unlocked||presentation()||!place()){hide(true);return;}
    bool focus=kind==Kind::Active;
    SetWindowLongPtrW(pane.window,GWL_EXSTYLE,WS_EX_TOPMOST|WS_EX_TOOLWINDOW|(focus?0:WS_EX_NOACTIVATE));
    pane.economize(false);pane.bounds();
    pane.controller->put_IsVisible(TRUE);refresh(focus);
    ShowWindow(pane.window,focus?SW_SHOW:SW_SHOWNOACTIVATE);
    if(focus){
        SetForegroundWindow(pane.window);
        pane.controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
    }
    SetTimer(pane.window,19,160,nullptr);
}
void fallback(){
    bool expand=kind==Kind::Active;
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
            if(!pane.ready||kind==Kind::Hidden)continue;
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
    POINT pt{};
    if(!GetCursorPos(&pt)||(!inside(pane.window,pt)&&!(inside(strip,pt)&&bell::highlight))){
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
      case WM_APP+88:if(h==pane.window)fallback();return 0;
      case WM_APP+89:if(h==pane.window)process();return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
bool create(){
    auto instance=GetModuleHandleW(nullptr);
    WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=procedure;cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    cls.lpszClassName=L"WslPulseNotificationView";cls.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    RegisterClassW(&cls);
    auto h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"WSL Pulse",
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
                    if(FAILED(status)||!ctrl||FAILED(pane.attach(h,ctrl)))PostMessageW(h,WM_APP+88,0,0);
                    else if(kind==Kind::Hidden)ctrl->put_IsVisible(FALSE);
                    return S_OK;
                });
            if(FAILED(result)||!env||FAILED(env->CreateCoreWebView2Controller(h,connect.Get())))PostMessageW(h,WM_APP+88,0,0);
            return S_OK;
        });
    return SUCCEEDED(CreateCoreWebView2EnvironmentWithOptions(nullptr,data.c_str(),nullptr,opened.Get()));
}
ULONGLONG launched{};
void enter(Kind next,bool fromKey,bool settings=false){
    if(!awake::unlocked||IsUserAnAdmin()||presentation())return;
    if(next==Kind::Hover&&kind==Kind::Active)return;
    kind=next;keyAnchor=fromKey;showSettings=settings;
    leftAt=0;releaseAt=0;
    if(fromKey){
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
    if(releaseAt&&GetTickCount64()>=releaseAt){release();return;}
    if(kind==Kind::Hidden)return;
    if(!pane.ready&&GetTickCount64()>launched+12000){fallback();return;}
    if(!awake::unlocked||presentation()){release();return;}
    if(!keyAnchor&&(bell::start<0||!IsWindowVisible(strip))&&kind==Kind::Active){
        // A pinned flyout stays accessible while the taskbar auto-hides.
        keyAnchor=true;
    }
    if(!place()){hide(true);return;}
    if(lastSent!=mail::feed.revision)refresh();
}
}
