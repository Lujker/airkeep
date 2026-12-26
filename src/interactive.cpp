#include "interactive.hpp"
#include "transport.hpp"
#include <shlobj.h>
#include <shellapi.h>
#include <wrl.h>
#include <WebView2.h>
#include <json.hpp>
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <memory>
#include <optional>

namespace pulse::interactive {
namespace {
using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;
using std::wstring;
using std::string;
using J=nlohmann::json;
struct Apartment {
    HRESULT code=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    ~Apartment(){if(SUCCEEDED(code))CoUninitialize();}
};
struct WStr {
    LPWSTR p{};
    ~WStr(){CoTaskMemFree(p);}
};
#ifdef PULSE_WEB_FIXTURE
unsigned testClaimed{},testRetired{};
std::atomic<int> testLayoutWidth{};
struct BrowserWitness {
    DWORD pid{};
    HANDLE process{};
    void track(ICoreWebView2* view){
        UINT32 id{};
        if(FAILED(view->get_BrowserProcessId(&id))||!id||id==pid)return;
        if(process)CloseHandle(process);
        process=OpenProcess(SYNCHRONIZE,FALSE,id);pid=id;
    }
    ~BrowserWitness(){if(process)CloseHandle(process);}
} testBrowser;
#endif
struct WebSession {
    HWND window{},header{},site{},resume{},stop{};
    HFONT font{};UINT dpi{};
    std::shared_ptr<BrowserHost> host;
    bool docked=false;
    RECT attached{},rendered{};
    bool hasBounds=false,withBrowser=false;
    static HBRUSH background(){static auto brush=CreateSolidBrush(RGB(32,32,34));return brush;}
    bool arrange(){
        HWND owner=host?host->parent.load():nullptr;
        DWORD pid{};RECT rc{};
        if(!owner||!GetWindowThreadProcessId(owner,&pid)||pid!=GetCurrentProcessId()||!GetClientRect(owner,&rc))return false;
        if(!docked){
            // The private WebView keeps its own direct HWND parent and its own
            // STA. Only that native container joins the main window on demand.
            SetWindowLongPtrW(window,GWL_STYLE,WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS);
            SetParent(window,owner);
            if(GetParent(window)!=owner)return false;
            docked=true;hasBounds=false;
        }
        if(IsIconic(owner))return true;
        if(!EqualRect(&attached,&rc)||dpi!=GetDpiForWindow(owner)){
            attached=rc;
            int edge=IsZoomed(owner)?0:4;
            int top=edge+MulDiv(48,int(GetDpiForWindow(owner)),96);
            if(!SetWindowPos(window,HWND_TOP,edge,top,std::max(1L,rc.right-2*edge),std::max(1L,rc.bottom-top-edge),
                   SWP_NOACTIVATE|SWP_FRAMECHANGED))return false;
            size();
            if(!hasBounds)return false;
            if(controller)controller->NotifyParentWindowPositionChanged();
        }
        return true;
    }
    bool closed=false,continued=false,loading=true,blocked=false,failed=false,ru=false,ready=false;
    std::wstring origin;
    ComPtr<ICoreWebView2Controller> controller;
    // InPrivate protects site data, but Chromium still allocates a profile
    // directory. Retire only the exact temporary profile this step created.
    ComPtr<ICoreWebView2Profile8> temporary;
    bool claimProfile(const std::wstring& expected){
        ComPtr<ICoreWebView2_13> source;ComPtr<ICoreWebView2Profile> profile;
        WStr actual;BOOL privateSession=FALSE;
        if(!view||FAILED(view.As(&source))||FAILED(source->get_Profile(&profile))||!profile||
           FAILED(profile->get_ProfileName(&actual.p))||!actual.p||expected.size()!=36||
           _wcsicmp(actual.p,expected.c_str())!=0||FAILED(profile->get_IsInPrivateModeEnabled(&privateSession))||
           !privateSession||FAILED(profile.As(&temporary)))return false;
#ifdef PULSE_WEB_FIXTURE
        ++testClaimed;
        testBrowser.track(view.Get());
#endif
        return true;
    }
    ComPtr<ICoreWebView2> view;
    ComPtr<ICoreWebView2DevToolsProtocolEventReceiver> events;
    void size(){
        RECT rc{};
        if(!window||!header||!site||!stop||!resume||!GetClientRect(window,&rc))return;
        const UINT currentDpi=GetDpiForWindow(window);
        // SetWindowPos already sends WM_SIZE. Avoid a second layout and paint
        // when arrange() or WM_DPICHANGED follows the same resize.
        if(hasBounds&&font&&dpi==currentDpi&&withBrowser==bool(controller)&&EqualRect(&rendered,&rc))return;
        hasBounds=false;
        auto scale=[&](int n){return MulDiv(n,int(currentDpi),96);};
        if(!font||dpi!=currentDpi){
            auto next=CreateFontW(-scale(13),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
            if(next){
                for(auto ctrl:{header,site,resume,stop})if(ctrl)SendMessageW(ctrl,WM_SETFONT,reinterpret_cast<WPARAM>(next),TRUE);
                if(font)DeleteObject(font);
                font=next;dpi=currentDpi;
            }
        }
        int w=rc.right;
        bool stack=w<scale(690);
        int left=scale(12),gap=scale(8),actionWidth=std::min(scale(128),std::max(1,(w-left*2-gap)/2));
        int actionY=scale(stack?77:21);
        const int textWidth=std::max(1,w-2*left-(stack?0:(2*actionWidth+2*gap)));
        struct Place {HWND child;int x,y,width,height;};
        const std::array<Place,4> controls={{
            {site,left,scale(8),textWidth,scale(20)},
            {header,left,scale(29),textWidth,scale(46)},
            {resume,w-left-actionWidth,actionY,actionWidth,scale(32)},
            {stop,w-left-2*actionWidth-gap,actionY,actionWidth,scale(32)}
        }};
        // Commit the prompt and its buttons together to avoid showing half
        // the previous row while crossing the stacked layout breakpoint.
        auto batch=BeginDeferWindowPos(int(controls.size()));
        for(auto& pos:controls){
            if(!batch)break;
            batch=DeferWindowPos(batch,pos.child,nullptr,pos.x,pos.y,pos.width,pos.height,
                SWP_NOZORDER|SWP_NOACTIVATE);
        }
        if(!batch||!EndDeferWindowPos(batch)){
            for(auto& pos:controls)
                if(!MoveWindow(pos.child,pos.x,pos.y,pos.width,pos.height,TRUE))return;
        }
        rendered=rc;withBrowser=bool(controller);
        rc.top=std::min(rc.bottom,LONG(scale(stack?121:78)));
        if(controller&&FAILED(controller->put_Bounds(rc)))return;
        hasBounds=true;
#ifdef PULSE_WEB_FIXTURE
        if(docked)testLayoutWidth=w;
#endif
    }
    static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
        auto self=reinterpret_cast<WebSession*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(self){
            if(msg==WM_SIZE)self->size();
            if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==2)){self->closed=true;ShowWindow(h,SW_HIDE);return 0;}
            if(msg==WM_COMMAND&&LOWORD(wp)==1){self->continued=true;return 0;}
            if(msg==WM_DPICHANGED){
                auto r=reinterpret_cast<RECT*>(lp);
                SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOACTIVATE|SWP_NOZORDER);
                self->size();return 0;
            }
            if(msg==WM_CTLCOLORSTATIC){
                auto color=reinterpret_cast<HWND>(lp)==self->site?RGB(114,205,248):RGB(227,228,231);
                SetTextColor(reinterpret_cast<HDC>(wp),color);SetBkMode(reinterpret_cast<HDC>(wp),TRANSPARENT);
                return reinterpret_cast<LRESULT>(background());
            }
            if(msg==WM_DRAWITEM){
                auto item=reinterpret_cast<DRAWITEMSTRUCT*>(lp);
                if(item->CtlType!=ODT_BUTTON)return FALSE;
                bool accent=item->CtlID==1,down=(item->itemState&ODS_SELECTED)!=0;
                auto dc=item->hDC;
                auto saved=SaveDC(dc);
                auto brush=CreateSolidBrush(accent?(down?RGB(84,166,203):RGB(105,201,246)):(down?RGB(45,45,46):RGB(60,60,62)));
                SelectObject(dc,brush);SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,self->font);
                SetBkMode(dc,TRANSPARENT);SetTextColor(dc,accent?RGB(10,25,32):RGB(242,243,244));
                auto r=item->rcItem;int radius=MulDiv(10,int(GetDpiForWindow(h)),96);
                RoundRect(dc,0,0,r.right,r.bottom,radius,radius);
                wchar_t text[64]{};GetWindowTextW(item->hwndItem,text,64);
                DrawTextW(dc,text,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
                if(item->itemState&ODS_FOCUS){InflateRect(&r,-3,-3);DrawFocusRect(dc,&r);}
                RestoreDC(dc,saved);DeleteObject(brush);
                return TRUE;
            }
        }
        return DefWindowProcW(h,msg,wp,lp);
    }
    bool create(){
        auto h=GetModuleHandleW(nullptr);
        static const wchar_t name[]=L"PulseScopedBrowser";
        WNDCLASSW wc{};
        wc.hInstance=h;wc.lpfnWndProc=proc;wc.lpszClassName=name;
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=background();
        if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        RECT rc{};SystemParametersInfoW(SPI_GETWORKAREA,0,&rc,0);
        window=CreateWindowExW(0,name,(L"WSL Pulse · "+origin).c_str(),WS_POPUP|WS_CLIPCHILDREN,
           rc.left+12,rc.top+12,std::min(1040L,rc.right-rc.left-24),std::min(800L,rc.bottom-rc.top-24),nullptr,nullptr,h,nullptr);
        if(!window)return false;
        SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        auto child=[&](const wchar_t* type,const wchar_t* label,INT_PTR id){
            auto ctrl=CreateWindowExW(0,type,label,WS_CHILD|WS_VISIBLE|(id?(BS_OWNERDRAW|WS_TABSTOP):SS_NOPREFIX),
                 0,0,0,0,window,reinterpret_cast<HMENU>(id),h,nullptr);
            SendMessageW(ctrl,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),0);return ctrl;
        };
        site=child(L"STATIC",origin.c_str(),0);
        header=child(L"STATIC",L"",0);
        resume=child(L"BUTTON",ru?L"Продолжить":L"Continue",1);
        stop=child(L"BUTTON",ru?L"Отмена":L"Cancel",2);
        size();
        return header&&site&&resume&&stop;
    }
    ~WebSession(){
        events.Reset();
        // WebView2 accepts Delete only while this private view is still open.
        // Wait just for acknowledgement. The browser owns deferred file cleanup.
        if(temporary){
            auto deleted=std::make_shared<bool>(false);
            EventRegistrationToken token{};
            const auto watching=temporary->add_Deleted(Callback<ICoreWebView2ProfileDeletedEventHandler>(
                [deleted](ICoreWebView2Profile*,IUnknown*){*deleted=true;return S_OK;}).Get(),&token);
            const auto disposition=temporary->Delete();
            if(SUCCEEDED(disposition)&&SUCCEEDED(watching)){
                auto end=GetTickCount64()+300;
                while(!*deleted&&GetTickCount64()<end){
                    MSG m;
                    for(int i=0;i<32&&PeekMessageW(&m,nullptr,0,0,PM_REMOVE);++i){
                        TranslateMessage(&m);DispatchMessageW(&m);
                    }
                    if(!*deleted)MsgWaitForMultipleObjectsEx(0,nullptr,15,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                }
            }
#ifdef PULSE_WEB_FIXTURE
            if(SUCCEEDED(disposition))++testRetired;
#endif
            if(SUCCEEDED(watching))temporary->remove_Deleted(token);
            temporary.Reset();
        }
        if(controller)controller->Close();
        view.Reset();controller.Reset();
        if(window){SetWindowLongPtrW(window,GWLP_USERDATA,0);DestroyWindow(window);}
        if(font)DeleteObject(font);
    }
    bool allows(LPCWSTR url)const{
        http::Endpoint dest;
        return url&&http::parse(url,dest)&&origin==dest.origin();
    }
    bool pump(const Alive& alive){
        MSG msg;
        for(int i=0;i<64&&PeekMessageW(&msg,nullptr,0,0,PM_REMOVE);++i){
            if(msg.message==WM_QUIT){closed=true;break;}
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        return !(closed||failed||blocked)&&alive();
    }
    template<class Predicate> bool wait(const Alive& alive,Predicate test){
        while(pump(alive)){
            if(test())return true;
            MsgWaitForMultipleObjectsEx(0,nullptr,35,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
        return false;
    }
    bool rest(const Alive& alive,DWORD ms=130){
        auto until=GetTickCount64()+ms;return wait(alive,[&]{return GetTickCount64()>=until;});
    }
    Result error()const{
        return {false,closed?"cancelled":blocked?"origin":failed?"navigation":"timeout"};
    }
    bool prompt(const Alive& alive,const string& op){
        continued=false;
        SetWindowTextW(header,op=="snapshot"?(ru?L"Сохранить содержимое страницы в папку «Изображения»?":L"Save page image to Pictures?"):
            op=="file"?(ru?L"Выберите файл на странице и продолжите.":L"Choose a file on the page and continue."):
            (ru?L"Завершите вход на странице и продолжите.":L"Complete the sign-in on this page, then continue."));
        if(!host||host->cancelled)return false;
        host->requested=true;
        if(!wait(alive,[&]{return host->cancelled||host->parent.load()!=nullptr;})||
           host->cancelled||!arrange())return false;
        ShowWindow(window,SW_SHOWNOACTIVATE);
        SetWindowPos(window,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        if(controller)controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        auto ok=wait(alive,[&]{
            if(host->cancelled||!arrange()){closed=true;return true;}
            return continued&&!loading;
        });
        ShowWindow(window,SW_HIDE);host->requested=false;
        return ok&&!closed&&!host->cancelled;
    }
};
using Web=std::shared_ptr<WebSession>;
using Weak=std::weak_ptr<WebSession>;
#ifdef PULSE_WEB_FIXTURE
std::function<bool(const string&,const Web&)> promptFixture;
#endif
bool guard(const Web& s,ICoreWebView2Environment* env,bool write){
    auto web=s->view;
    ComPtr<ICoreWebView2Settings> settings;
    ComPtr<ICoreWebView2Settings4> privacy;
    ComPtr<ICoreWebView2_4> downloads;
    ComPtr<ICoreWebView2_22> requests;
    ComPtr<ICoreWebView2Controller4> drops;
    ComPtr<ICoreWebView2_18> scheme;
    if(FAILED(web->get_Settings(&settings))||FAILED(settings.As(&privacy))||FAILED(web.As(&downloads))||
        FAILED(web.As(&requests))||FAILED(web.As(&scheme))||FAILED(s->controller.As(&drops)))return false;
    if(FAILED(settings->put_IsWebMessageEnabled(FALSE))||FAILED(settings->put_AreHostObjectsAllowed(FALSE))||
       FAILED(settings->put_AreDevToolsEnabled(FALSE))||FAILED(settings->put_AreDefaultContextMenusEnabled(FALSE))||
       FAILED(settings->put_AreDefaultScriptDialogsEnabled(FALSE))||FAILED(privacy->put_IsGeneralAutofillEnabled(FALSE))||
       FAILED(privacy->put_IsPasswordAutosaveEnabled(FALSE))||FAILED(privacy->put_AreBrowserAcceleratorKeysEnabled(FALSE))||
       FAILED(drops->put_AllowExternalDrop(FALSE)))return false;
    EventRegistrationToken event{};
    Weak weak=s;
    if(FAILED(web->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
        [weak](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* a)->HRESULT{
            auto session=weak.lock();WStr uri;
            if(!session||FAILED(a->get_Uri(&uri.p))||!session->allows(uri.p)){
                a->put_Cancel(TRUE);if(session)session->blocked=true;
            }else session->loading=true;
            return S_OK;
        }).Get(),&event)))return false;
    if(FAILED(web->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
        [weak](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs* a)->HRESULT{
            if(auto session=weak.lock()){
                BOOL ok{};a->get_IsSuccess(&ok);session->loading=false;session->failed=!ok;
            }return S_OK;
        }).Get(),&event)))return false;
    if(FAILED(web->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>(
        [](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* a){return a->put_Handled(TRUE);}).Get(),&event))||
       FAILED(web->add_PermissionRequested(Callback<ICoreWebView2PermissionRequestedEventHandler>(
        [](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* a){return a->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);}).Get(),&event))||
       FAILED(downloads->add_DownloadStarting(Callback<ICoreWebView2DownloadStartingEventHandler>(
        [](ICoreWebView2*,ICoreWebView2DownloadStartingEventArgs* a){return a->put_Cancel(TRUE);}).Get(),&event))||
       FAILED(scheme->add_LaunchingExternalUriScheme(Callback<ICoreWebView2LaunchingExternalUriSchemeEventHandler>(
        [](ICoreWebView2*,ICoreWebView2LaunchingExternalUriSchemeEventArgs* a){return a->put_Cancel(TRUE);}).Get(),&event)))
        return false;
    if(FAILED(requests->AddWebResourceRequestedFilterWithRequestSourceKinds(L"*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL,
        COREWEBVIEW2_WEB_RESOURCE_REQUEST_SOURCE_KINDS_ALL)))return false;
    ComPtr<ICoreWebView2Environment> environment(env);
    return SUCCEEDED(web->add_WebResourceRequested(Callback<ICoreWebView2WebResourceRequestedEventHandler>(
        [weak,write,environment](ICoreWebView2*,ICoreWebView2WebResourceRequestedEventArgs* a)->HRESULT{
            auto session=weak.lock();WStr uri,method;
            ComPtr<ICoreWebView2WebResourceRequest> req;
            if(session&&SUCCEEDED(a->get_Request(&req))&&SUCCEEDED(req->get_Uri(&uri.p))&&session->allows(uri.p)&&
              SUCCEEDED(req->get_Method(&method.p))&&method.p&&
              (write||!wcscmp(method.p,L"GET")||!wcscmp(method.p,L"HEAD")))return S_OK;
            ComPtr<ICoreWebView2WebResourceResponse> response;
            if(FAILED(environment->CreateWebResourceResponse(nullptr,403,L"Forbidden",L"",&response))){
                if(session)session->blocked=true;return E_FAIL;
            }
            return a->put_Response(response.Get());
        }).Get(),&event));
}
// NavigationStarting can arrive after a 30x has already been followed.
// Gate redirects and subresources before Chromium dispatches them. Do not
// subscribe to cookies, response bodies, page logs, or credential events.
bool requests(const Web& s,const Alive& alive,bool write){
    auto weak=Weak(s);
    EventRegistrationToken token{};
    auto pause=Callback<ICoreWebView2DevToolsProtocolEventReceivedEventHandler>(
        [weak,write](ICoreWebView2* sender,ICoreWebView2DevToolsProtocolEventReceivedEventArgs* args)->HRESULT{
            auto window=weak.lock();
            if(!window)return E_ABORT;
            WStr info;
            try{
                if(FAILED(args->get_ParameterObjectAsJson(&info.p))||!info.p||wcsnlen_s(info.p,1048577)>1048576){
                    window->blocked=true;return E_ABORT;
                }
                auto request=J::parse(info.p,info.p+wcslen(info.p),[](int depth,J::parse_event_t event,const J& key){
                    if(depth>10)return false;
                    if(event!=J::parse_event_t::key)return true;
                    if(depth==1)return key=="requestId"||key=="request"||key=="resourceType"||
                        key=="redirectedRequestId"||key=="responseStatusCode"||key=="responseHeaders";
                    return (depth==2&&(key=="url"||key=="method"))||(depth==3&&(key=="name"||key=="value"));
                });
                auto& item=request.at("request");
                auto method=item.at("method").get<string>();
                auto url=item.at("url").get<string>();
                auto raw=url.substr(0,url.find('#'));
                bool allow=!raw.empty()&&raw.size()<=4096&&window->allows(wstring(raw.begin(),raw.end()).c_str())&&
                    (write||method=="GET"||method=="HEAD");
                auto status=request.value("responseStatusCode",0);
                bool redirect=status==301||status==302||status==303||status==307||status==308;
                if(allow&&redirect){
                    int locations=0;
                    for(auto& h:request.at("responseHeaders")){
                        if(_stricmp(h.at("name").get_ref<const string&>().c_str(),"location"))continue;
                        auto next=h.at("value").get<string>();
                        bool local=next.starts_with("/")&&!next.starts_with("//")&&next.find('\\')==string::npos;
                        if(!local&&!window->allows(wstring(next.begin(),next.end()).c_str()))allow=false;
                        ++locations;
                    }
                    if(locations!=1)allow=false;
                }
                bool end=!allow&&(request.value("resourceType","")=="Document"||request.contains("redirectedRequestId")||redirect);
                J reply={{"requestId",request.at("requestId")}};
                if(!allow){
                    reply["errorReason"]="BlockedByClient";
                }
                auto json=reply.dump(-1,' ',true);
                auto sent=sender->CallDevToolsProtocolMethod(allow?L"Fetch.continueRequest":L"Fetch.failRequest",
                    wstring(json.begin(),json.end()).c_str(),
                    Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([weak,end](HRESULT code,LPCWSTR){
                        if(end||FAILED(code))if(auto session=weak.lock())session->blocked=true;
                        return S_OK;
                    }).Get());
                if(FAILED(sent))window->blocked=true;
                return sent;
            }catch(...){window->blocked=true;return E_ABORT;}
        });
    if(FAILED(s->view->GetDevToolsProtocolEventReceiver(L"Fetch.requestPaused",&s->events))||
        FAILED(s->events->add_DevToolsProtocolEventReceived(pause.Get(),&token)))return false;
    auto ready=std::make_shared<bool>(false);
    auto cb=Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>(
       [weak,ready](HRESULT code,LPCWSTR){
            if(auto state=weak.lock()){
                if(FAILED(code))state->blocked=true;
                else *ready=true;
            }return S_OK;
       });
    return SUCCEEDED(s->view->CallDevToolsProtocolMethod(L"Fetch.enable",LR"({"patterns":[{"urlPattern":"*","requestStage":"Request"},{"urlPattern":"*","requestStage":"Response"}]})",cb.Get()))&&
        s->wait(alive,[&]{return *ready;});
}
bool start(const Web& s,const Request& req,const Alive& alive){
#ifdef PULSE_WEB_FIXTURE
    auto folder=std::filesystem::absolute(L"build/fixtures/WebActions").wstring();
#else
    WStr base;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&base.p)))return false;
    auto folder=wstring(base.p)+L"\\WslPulse\\WebActions";
#endif
    auto weak=Weak(s);
    HRESULT hr=CreateCoreWebView2EnvironmentWithOptions(nullptr,folder.c_str(),nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [weak,write=req.write](HRESULT result,ICoreWebView2Environment* environment)->HRESULT{
            auto session=weak.lock();if(!session)return S_OK;
            ComPtr<ICoreWebView2Environment> env(environment);
            ComPtr<ICoreWebView2Environment10> profiles;
            ComPtr<ICoreWebView2ControllerOptions> options;
            GUID id{};wchar_t profile[64]{};
            if(FAILED(CoCreateGuid(&id))||!StringFromGUID2(id,profile,64))return session->failed=true,S_OK;
            wstring name(profile+1,36);
            if(FAILED(result)||!env||FAILED(env.As(&profiles))||FAILED(profiles->CreateCoreWebView2ControllerOptions(&options))||
               FAILED(options->put_ProfileName(name.c_str()))||FAILED(options->put_IsInPrivateModeEnabled(TRUE))){
                session->failed=true;return S_OK;
            }
            auto completed=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
              [weak,env,write,name](HRESULT code,ICoreWebView2Controller* ctrl)->HRESULT{
                auto session=weak.lock();if(!session){if(ctrl)ctrl->Close();return S_OK;}
                if(FAILED(code)||!ctrl||FAILED(ctrl->get_CoreWebView2(&session->view))){session->failed=true;return S_OK;}
                session->controller=ctrl;
                if(!session->claimProfile(name)){session->failed=true;return S_OK;}
                session->size();
                if(!guard(session,env.Get(),write)||FAILED(ctrl->put_IsVisible(TRUE))){session->failed=true;return S_OK;}
                session->ready=true;return S_OK;
              });
            if(FAILED(profiles->CreateCoreWebView2ControllerWithOptions(session->window,options.Get(),completed.Get())))session->failed=true;
            return S_OK;
        }).Get());
    if(FAILED(hr)||!s->wait(alive,[&]{return s->ready;}))return false;
    if(!requests(s,alive,req.write))return false;
    return SUCCEEDED(s->view->Navigate(req.target.c_str()))&&s->wait(alive,[&]{return !s->loading;});
}
std::optional<J> script(const Web& s,const Action& action,const Alive& alive){
    WStr source;
    if(FAILED(s->view->get_Source(&source.p))||!s->allows(source.p)){s->blocked=true;return {};}
    // No script text is accepted from a workflow, a target, a web page or MCP.
    // The browser returns a status and, optionally, a single bounded integer.
    auto data=J::array({action.op,action.selector,action.input}).dump(-1,' ',true);
    string program=R"js((([op,q,text])=>{
        try{
            const safe=e=>{
              if(e.closest('[hidden],[inert],[aria-hidden=true]')||!e.getClientRects().length)return false
              const bounds=e.getBoundingClientRect()
              if(!bounds.width||!bounds.height||getComputedStyle(e).visibility!=='visible')return false
              for(let p=e;p;p=p.parentElement)if(getComputedStyle(p).opacity==='0')return false
              return true
            }
            const number=el=>{
              if(el.matches('input,textarea,select')||el.closest('[contenteditable],iframe,object,embed')||
                 el.querySelector('input,textarea,select,[contenteditable],iframe,object,embed,table'))return null
              const v=el.innerText.trim()
              return /^-?\d{1,10}$/.test(v)&&Math.abs(Number(v))<=1000000000?Number(v):null
            }
            if(op==='snapshot')return document.querySelector('input,textarea,iframe,[contenteditable],object,embed')?[-1]:[1]
            const found=document.querySelectorAll(q)
            if(found.length>5000)return [-1]
            const matches=[...found].filter(safe)
            if(!matches.length)return [0]
            if(['sum','minimum','maximum'].includes(op)){
               // Keep the cells in the renderer. Only the aggregate leaves it.
               const first=matches[0], table=first.closest('table')
               if(!table)return [-1]
               let result
               for(const cell of matches){
                  if(!cell.matches('tbody > tr > td')||cell.closest('table')!==table||
                     cell.cellIndex!==first.cellIndex||cell.colSpan!==1||cell.rowSpan!==1)return [-2]
                  const v=number(cell)
                  if(v===null)return [-1]
                  result=result===undefined?v:op==='sum'?result+v:op==='minimum'?Math.min(v,result):Math.max(v,result)
               }
               return Math.abs(result)<=1000000000?[1,result]:[-1]
            }
            if(matches.length!==1)return [-2]
            const el=matches[0]
            if(el.matches('input[type=password],[autocomplete*="password"],[autocomplete="one-time-code"]')||
               el.closest('[contenteditable],iframe,object,embed'))return [-1]
            if(op==='wait')return [1]
            if(op==='file'){
               if(!el.matches('input[type=file]'))return [-1]
               el.scrollIntoView({block:'center'});el.focus()
               return [1,el.files.length?1:0]
            }
            if(el.matches('input[type=file]'))return [-1]
            if(op==='rows'){
               if(!el.matches('table'))return [-1]
               const rows=el.querySelectorAll(':scope > tbody > tr')
               return rows.length<=5000?[1,[...rows].filter(safe).length]:[-1]
            }
            if(op==='read'){
               const v=number(el)
               return v===null?[-1]:[1,v]
            }
            if(el.matches(':disabled,[aria-disabled=true]'))return [0]
            if(op==='fill'){
               if(!(el instanceof HTMLInputElement)||!['text','number','search'].includes(el.type)||el.readOnly||
                  /pass|secret|token|key|otp|cc-|one-time|credit|pin|cvc|password|парол/i.test([el.name,el.id,el.autocomplete,el.placeholder].join(' ')))return [-1]
               const set=Object.getOwnPropertyDescriptor(HTMLInputElement.prototype,'value').set
               set.call(el,text)
               el.dispatchEvent(new Event('input',{bubbles:true}))
               el.dispatchEvent(new Event('change',{bubbles:true}))
               return [el.value===text?1:-1]
            }
            if(op==='click'&&el.matches('button,a[href],input[type=button],input[type=submit],[role=button]')){
               if(el.matches('a[href]')&&new URL(el.href,location.href).origin!==location.origin)return [-1]
               el.click();return [1]
            }
            return [-1]
        }catch(e){return [-1]}
    })()js"+data+")";
    auto pending=std::make_shared<std::optional<J>>();
    auto result=Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
        [pending](HRESULT code,LPCWSTR json)->HRESULT{
            if(FAILED(code)||!json||wcsnlen_s(json,97)>96)*pending=J(nullptr);
            else *pending=J::parse(wstring(json),nullptr,false);
            return S_OK;
        });
    wstring code(program.begin(),program.end());
    if(FAILED(s->view->ExecuteScript(code.c_str(),result.Get()))||!s->wait(alive,[&]{return pending->has_value();}))return {};
    return *pending;
}
bool snapshot(const Web& s,const Alive& alive){
    ComPtr<IStream> stream;
    if(FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&stream)))return false;
    auto done=std::make_shared<std::optional<HRESULT>>();
    if(FAILED(s->view->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG,stream.Get(),
        Callback<ICoreWebView2CapturePreviewCompletedHandler>([done,stream](HRESULT hr){*done=hr;return S_OK;}).Get()))||
        !s->wait(alive,[&]{return done->has_value();})||FAILED(**done))return false;
    STATSTG stat{};HGLOBAL memory{};
#ifdef PULSE_WEB_FIXTURE
    if(FAILED(stream->Stat(&stat,STATFLAG_NONAME))||stat.cbSize.QuadPart<8||FAILED(GetHGlobalFromStream(stream.Get(),&memory)))return false;
    auto bytes=GlobalLock(memory);
    if(!bytes)return false;
    bool png=!memcmp(bytes,"\x89PNG\r\n\x1a\n",8);
    GlobalUnlock(memory);
    return png;
#else
    WStr pictures;
    if(FAILED(stream->Stat(&stat,STATFLAG_NONAME))||!stat.cbSize.QuadPart||stat.cbSize.QuadPart>16*1024*1024||
        FAILED(GetHGlobalFromStream(stream.Get(),&memory))||FAILED(SHGetKnownFolderPath(FOLDERID_Pictures,0,nullptr,&pictures.p)))return false;
    SYSTEMTIME now{};GetLocalTime(&now);
    wchar_t file[64]{};
    swprintf_s(file,L"\\WSL Pulse %04u-%02u-%02u %02u%02u%02u-%03u.png",now.wYear,now.wMonth,now.wDay,
               now.wHour,now.wMinute,now.wSecond,now.wMilliseconds);
    auto path=wstring(pictures.p)+file;
    auto data=GlobalLock(memory);
    if(!data)return false;
    auto out=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    DWORD written=0;
    if(out!=INVALID_HANDLE_VALUE){
        const bool ok=WriteFile(out,data,stat.cbSize.LowPart,&written,nullptr)&&written==stat.cbSize.LowPart;
        CloseHandle(out);if(!ok){DeleteFileW(path.c_str());written=0;}
    }
    GlobalUnlock(memory);return written!=0;
#endif
}
} // namespace
Result browser(const Request& req,const Alive& alive,const Trace& trace){
    Apartment apt;
    if(!alive())return {false,"cancelled"};
    if(FAILED(apt.code)||IsUserAnAdmin()||req.actions.empty()||req.actions.size()>20)return {};
    http::Endpoint dest;
    if(!http::parse(req.target,dest))return {};
#ifdef PULSE_WEB_FIXTURE
    if(dest.host!=L"127.0.0.1")return {};
#endif
    for(auto& step:req.actions){
        auto& op=step.op;
        if(op=="wait"||op=="read"||op=="rows"||op=="sum"||op=="minimum"||op=="maximum"||op=="open"||op=="snapshot")continue;
        if(!req.write||(op!="fill"&&op!="click"&&op!="file"&&op!="assist"))return {};
    }
    auto s=std::make_shared<WebSession>();
    s->origin=dest.origin();s->ru=req.ru;s->host=req.host;
    if(!s->create())return {false,"window"};
    if(!start(s,req,alive))return s->error();
    auto prompt=[&](const string& op){
#ifdef PULSE_WEB_FIXTURE
        if(promptFixture)return promptFixture(op,s);
#endif
        return s->prompt(alive,op);
    };
    int index=0,output=0;
    for(const auto& step:req.actions){
        auto op=step.op;
        if(trace)trace(++index,op);
        if(!alive())return {false,"cancelled"};
        if(!s->wait(alive,[&]{return !s->loading;}))return s->error();
        if(op=="open")continue;
        if(op=="assist"){
            if(!prompt(op))return {false,"cancelled"};
            continue;
        }
        if(op=="snapshot"&&!prompt(op))return {false,"cancelled"};
        for(;;){
            auto r=script(s,step,alive);
            if(!r)return s->error();
            if(!r->is_array()||r->empty()||!r->at(0).is_number_integer())return {false,"element"};
            int code=r->at(0).get<int>();
            if(code<=0){
                if(code<0)return {false,code==-2?"ambiguous":"protected"};
                if(!s->rest(alive)||!s->wait(alive,[&]{return !s->loading;}))return s->error();
                continue;
            }
            if(code!=1)return {};
            if(op=="rows"||op=="read"||op=="sum"||op=="minimum"||op=="maximum"){
                if(r->size()!=2||!r->at(1).is_number_integer()||r->at(1)<-1000000000||r->at(1)>1000000000)return {};
                output=r->at(1).get<int>();
            }
            if(op=="file"){
                if(!prompt(op))return {false,"cancelled"};
                auto state=script(s,step,alive);
                if(!state||*state!=J::array({1,1}))return {false,"file"};
            }
            if(op=="snapshot"&&!snapshot(s,alive))return {false,"snapshot"};
            if((op=="click"||op=="fill")&&!s->rest(alive,180))return s->error();
            break;
        }
    }
    return {true,"ok",output};
}
}
