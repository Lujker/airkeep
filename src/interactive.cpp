#include "interactive.hpp"
#include "condition_wait.hpp"
#include "web_actions.hpp"
#include "repair_match.hpp"
#include "web_guide.hpp"
#include <cmath>
#include "transport.hpp"
#include <shlobj.h>
#include <shellapi.h>
#include <wrl.h>
#include <WebView2.h>
#include "web_cost.hpp"
#include <json.hpp>
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <memory>
#include <optional>
#include <set>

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
    std::unique_ptr<BrowserPane> pane;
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
        if(pane){
            RECT guide{};
            {std::lock_guard lock(pane->data->guard);guide=pane->data->slot;}
            if(!IntersectRect(&rc,&guide,&rc)||rc.right-rc.left<120||rc.bottom-rc.top<86){
                if(IsWindowVisible(window))ShowWindow(window,SW_HIDE);
                hasBounds=false;return true;
            }
        }
        if(!hasBounds||!EqualRect(&attached,&rc)||dpi!=GetDpiForWindow(owner)){
            attached=rc;
            int edge=(pane||IsZoomed(owner))?0:4;
            int top=edge+MulDiv(48,int(GetDpiForWindow(owner)),96);
            if(pane)top=rc.top;
            if(!SetWindowPos(window,HWND_TOP,rc.left+edge,top,std::max(1L,rc.right-rc.left-2*edge),std::max(1L,rc.bottom-top-edge),
                   SWP_NOACTIVATE|SWP_FRAMECHANGED))return false;
            size();
            if(!hasBounds)return false;
            if(controller)controller->NotifyParentWindowPositionChanged();
            if(pane)ShowWindow(window,SW_SHOWNOACTIVATE);
        }
        return true;
    }
    bool closed=false,continued=false,loading=true,blocked=false,failed=false,ru=false,ready=false;
    std::wstring origin,visiting;
    bool auditing=false;
    unsigned documentGeneration{};
    bool startedVisit=false;
    bool learning()const{return pane&&pane->data->journey.load();}
    bool restricted()const{return learning()||!visiting.empty();}
    bool nextAddress(LPCWSTR uri){
        if(!allows(uri))return false;
        if(!restricted())return true;
        if(startedVisit||visiting.empty()||visiting!=uri)return false;
        startedVisit=true;
        return true;
    }
    ComPtr<ICoreWebView2Controller> controller;
    // InPrivate protects site data, but Chromium still allocates a profile
    // directory. Retire only the exact temporary profile this step created.
    webcost::Registration budget;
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
        if(pane){
            rendered=rc;withBrowser=bool(controller);
            if(!pane->layout(site,header,resume,stop,rc,int(currentDpi)))return;
            if(controller&&FAILED(controller->put_Bounds(rc)))return;
            hasBounds=true;return;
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
            BrowserPane* pane=self->pane.get();
            if(pane){
                if(msg==WM_COMMAND&&LOWORD(wp)==2){pane->data->finish=true;return 0;}
                if(msg==WM_COMMAND&&LOWORD(wp)==1&&pane->write){pane->switching=true;return 0;}
                if(msg==WM_ERASEBKGND){
                    RECT area{};GetClientRect(h,&area);FillRect(reinterpret_cast<HDC>(wp),&area,pane->bg(pane->light()));return 1;
                }
                if(msg==WM_CTLCOLORSTATIC){
                    if(reinterpret_cast<HWND>(lp)==pane->outline)return reinterpret_cast<LRESULT>(pane->line());
                    auto dc=reinterpret_cast<HDC>(wp);
                    COLORREF ink=pane->light()?RGB(23,52,80):RGB(218,236,255);
                    if(reinterpret_cast<HWND>(lp)==self->site)ink=pane->light()?RGB(0,86,158):RGB(121,208,255);
                    else if(!pane->picking)ink=pane->light()?RGB(149,66,2):RGB(255,200,125);
                    SetTextColor(dc,ink);SetBkMode(dc,TRANSPARENT);
                    return reinterpret_cast<LRESULT>(pane->bg(pane->light()));
                }
                if(msg==WM_DPICHANGED){self->hasBounds=false;self->size();return 0;}
            }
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
                bool accent=item->CtlID==(pane?2u:1u),down=(item->itemState&ODS_SELECTED)!=0;
                auto dc=item->hDC;
                auto saved=SaveDC(dc);
                const bool daylight=pane&&pane->light();
                COLORREF face=accent?(down?RGB(84,166,203):RGB(105,201,246)):(down?RGB(45,45,46):RGB(60,60,62));
                if(pane)face=daylight?(accent?RGB(0,94,174):RGB(209,231,249)):(accent?RGB(117,205,255):RGB(49,77,105));
                if(pane&&down)face=RGB(69,142,201);
                auto brush=CreateSolidBrush(face);
                SelectObject(dc,brush);SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,self->font);
                SetBkMode(dc,TRANSPARENT);SetTextColor(dc,(accent!=daylight)?RGB(10,25,32):RGB(242,247,252));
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
        window=CreateWindowExW(0,name,(L"Airkeep · "+origin).c_str(),WS_POPUP|WS_CLIPCHILDREN,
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
        if(pane&&!pane->create(window))return false;
        size();
        return header&&site&&resume&&stop&&(!pane||hasBounds);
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
        budget.close();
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
        // Delays have a deadline. Use fewer wakeups than a predicate wait,
        // and never round the last slice up to a full polling interval.
        const auto until=GetTickCount64()+ms;
        while(pump(alive)){
            const auto now=GetTickCount64();
            if(now>=until)return true;
            const auto slice=DWORD(std::min<ULONGLONG>(until-now,ms>=500?75:35));
            if(MsgWaitForMultipleObjectsEx(0,nullptr,slice,QS_ALLINPUT,MWMO_INPUTAVAILABLE)==WAIT_FAILED)return false;
        }
        return false;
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
            if(session)++session->documentGeneration;
            if(session&&session->pane)++session->pane->data->epoch;
            if(!session||FAILED(a->get_Uri(&uri.p))||!session->nextAddress(uri.p)){
                a->put_Cancel(TRUE);if(session)session->blocked=true;
            }else{
                session->loading=true;
                if(session->pane)session->pane->reset();
            }
            return S_OK;
        }).Get(),&event)))return false;
    if(FAILED(web->add_SourceChanged(Callback<ICoreWebView2SourceChangedEventHandler>(
        [weak](ICoreWebView2*,ICoreWebView2SourceChangedEventArgs*)->HRESULT{
            if(auto session=weak.lock()){
                ++session->documentGeneration;
                if(session->pane)++session->pane->data->epoch;
            }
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
              ((write&&!session->restricted())||!wcscmp(method.p,L"GET")||!wcscmp(method.p,L"HEAD")))return S_OK;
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
                    ((write&&!window->restricted())||method=="GET"||method=="HEAD");
                auto status=request.value("responseStatusCode",0);
                bool redirect=status==301||status==302||status==303||status==307||status==308;
                if(window->restricted()&&request.value("resourceType","")=="Document"&&
                   (redirect||window->visiting.empty()||window->visiting!=wstring(raw.begin(),raw.end())))allow=false;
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
                session->budget.open(env.Get(),session->view.Get(),
                    Callback<ICoreWebView2ProcessInfosChangedEventHandler>(
                        [weak](ICoreWebView2Environment*,IUnknown*)->HRESULT{
                            if(auto active=weak.lock())active->budget.refresh(active->view.Get());
                            return S_OK;
                        }).Get());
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
std::optional<J> evaluatePage(const Web& s,const J& data,const Alive& alive,size_t limit=96){
    WStr source;
    if(s->loading||FAILED(s->view->get_Source(&source.p))||!s->allows(source.p)){s->blocked=true;return {};}
    // No script text is accepted from a workflow, a target, a web page or MCP.
    // Always use ASCII JSON escapes for the argument literal, including U+2028.
    const string args=data.dump(-1,' ',true);
    wstring code=siteProgram;
    code.append(args.begin(),args.end()).append(L")");
    auto pending=std::make_shared<std::optional<J>>();
    auto result=Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
        [pending,limit](HRESULT hr,LPCWSTR json)->HRESULT{
            try{
                if(FAILED(hr)||!json||wcsnlen_s(json,limit+1)>limit)*pending=J(nullptr);
                else *pending=J::parse(wstring(json),[](int depth,J::parse_event_t,const J&){
                    if(depth>4)throw std::invalid_argument("page");
                    return true;
                },false);
            }catch(...){*pending=J(nullptr);}
            return S_OK;
        });
    if(!alive()||FAILED(s->view->ExecuteScript(code.c_str(),result.Get()))||!s->wait(alive,[&]{return pending->has_value();}))return {};
    return *pending;
}
std::optional<J> script(const Web& s,const Action& action,const Alive& alive,bool probe=false){
    if(action.op=="navigate"){
        if(!sectionPath(action.route)||action.match.empty())return J::array({-1});
        return evaluatePage(s,J::array({action.op,action.selector,"","probe",J::array({action.route,action.match})}),alive);
    }
    // No field value needs to be sent back to the page to probe a text box.
    return evaluatePage(s,J::array({action.op,action.selector,probe&&(action.op!="select"||s->auditing)?string{}:action.input,
                                  probe?"probe":"run",J::array({action.match,s->auditing?"target":"",!probe&&!action.condition.empty()})}),alive);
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
    swprintf_s(file,L"\\Airkeep %04u-%02u-%02u %02u%02u%02u-%03u.png",now.wYear,now.wMonth,now.wDay,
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
namespace {
// Block input inside the private engine too. This covers keyboard focus and
// races in child-window hit testing. Never change the system's input state.
bool selectionMode(const Web& s,bool pick,const Alive& alive){
    auto ready=std::make_shared<std::optional<bool>>();
    auto cb=Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>(
       [ready](HRESULT code,LPCWSTR){
            *ready=SUCCEEDED(code);return S_OK;
       });
    auto args=pick?LR"({"ignore":true})":LR"({"ignore":false})";
    auto limit=GetTickCount64()+4000;
    if(FAILED(s->view->CallDevToolsProtocolMethod(L"Input.setIgnoreInputEvents",args,cb.Get()))||
        !s->wait([&]{return alive()&&GetTickCount64()<limit;},[&]{return ready->has_value();})||!**ready)return false;
    s->pane->mode(pick);
    s->pane->switching=false;
    return true;
}
std::string checkedWebAction(const Web& s,const Action& which,const Alive& alive){
    auto r=script(s,which,alive,true);
    if(!r||!r->is_array()||r->size()!=1||!r->at(0).is_number_integer())return "blocked";
    const auto& code=r->at(0);
    if(code==1)return "ready";
    if(code==2)return "manual";
    if(code==-2)return "ambiguous";
    if(code==-3)return "covered";
    if(code==-1)return "protected";
    return code==0?"missing":"blocked";
}
bool guideBounds(const J& box,RECT client,RECT& bounds){
    if(!box.is_array()||box.size()!=4||client.right<=0||client.bottom<=0)return false;
    auto coord=[&](size_t k,LONG size){
        const auto v=box.at(k).get<double>();
        if(!std::isfinite(v))throw std::invalid_argument("bounds");
        return LONG(std::round(std::clamp(v,0.,1.)*size));
    };
    bounds={coord(0,client.right),coord(1,client.bottom),coord(2,client.right),coord(3,client.bottom)};
    return !IsRectEmpty(&bounds);
}
// Editor-only requests. The page never drives a menu, an operation, a
// permission, or a button ID. Plain option labels stay in the current editor.
Update guideHelp(const Web& s,const Checklist& task,const Alive& alive){
    auto& pane=*s->pane;
    const bool options=task.query==GuideQuery::Options;
    Update out{options?"options":"located",{},task.revision};
    out.status="blocked";
    const auto generation=pane.generation;
    if(task.actions.size()!=1||!pane.picking||!s->hasBounds||pane.switching||s->loading||
       (options&&!pane.write)||!alive())return out;
    RECT rc{};
    if(!GetClientRect(pane.shield,&rc))return out;
    auto r=evaluatePage(s,J::array({"",task.actions.front().selector,"",options?"options":"locate"}),alive,options?12288:512);
    if(!r||!r->is_array()||r->empty()||generation!=pane.generation||pane.switching||s->loading||!alive())return out;
    if(*r==J::array({-2})){out.status="ambiguous";return out;}
    if(*r==J::array({-3})){out.status="covered";return out;}
    if(*r==J::array({-1})){out.status="protected";return out;}
    if(*r==J::array({0})){out.status="missing";return out;}
    try{
        if(r->size()!=2||r->at(0)!=1||!r->at(1).is_array())return out;
        const auto& data=r->at(1);
        if(options){
            if(data.size()>24)return out;
            std::vector<string> labels;
            for(const auto& item:data){
                if(!item.is_string())return out;
                auto label=item.get<string>();
                if(label.empty()||label.size()>256||std::find(labels.begin(),labels.end(),label)!=labels.end()||
                    std::any_of(label.begin(),label.end(),[](unsigned char c){return c<32||c==127||c=='<'||c=='>';})||
                    label.find("\xe2\x80\xae")!=string::npos)return out;
                labels.push_back(std::move(label));
            }
            out.options=std::move(labels);
        }else{
            RECT bounds{};
            if(!guideBounds(data,rc,bounds))return out;
            pane.highlight(bounds);
        }
        out.status="ready";
    }catch(...){out.status="blocked";out.options.clear();}
    return out;
}
Update surveyPage(const Web& s,const Checklist& task,const Alive& alive){
    auto* pane=s->pane.get();
    Update out{"survey",{},task.revision};
    out.status="blocked";out.pageEpoch=pane?pane->data->epoch.load():0;
    if((!pane&&!s->auditing)||(pane&&(!pane->picking||pane->switching))||s->loading)return out;
    const bool first=task.query==GuideQuery::Survey;
    auto r=evaluatePage(s,J::array({"","","",first?"inventory":"journey"}),alive,32768);
    if(!r||!r->is_array()||r->size()!=(first?4u:3u)||r->at(0)!=1||!r->at(1).is_array()||r->at(1).size()>40||
       !r->at(2).is_boolean()||!alive()||s->loading||(pane&&(pane->switching||pane->data->epoch!=out.pageEpoch)))return out;
    try{
        size_t inView=r->at(1).size(),position=0;
        if(first){
            if(!r->at(3).is_number_unsigned()||r->at(3)>inView)return out;
            inView=r->at(3).get<size_t>();
            WStr source;
            if(FAILED(s->view->get_Source(&source.p))||!source.p)return out;
            std::wstring path(source.p);
            if(!path.starts_with(s->origin))return out;
            path.erase(0,s->origin.size());
            path=path.substr(0,path.find_first_of(L"?#"));
            if(path.size()<=180&&path.find_first_not_of(L"/abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==wstring::npos)
                for(auto ch:path)out.startRoute.push_back(static_cast<char>(ch));
        }
        std::set<string> seen;
        for(auto& row:r->at(1)){
            const bool beyond=position++>=inView;
            if(!row.is_array()||(row.size()!=4&&row.size()!=5))continue;
            WebTarget target{row.at(0),row.at(1),row.at(2),row.at(3)};
            target.beyond=beyond;
            static constexpr std::array kinds={"check","select","input","button","table","number","link"};
            if(target.kind=="link"){
                if(row.size()!=5||!row.at(4).is_string()||!sectionPath(row.at(4))||target.hint.empty())continue;
                target.route=row.at(4);
            }
            const auto plain=[](const string& x,size_t max){return x.size()<=max&&
                std::none_of(x.begin(),x.end(),[](unsigned char c){return c<32||c==127;});};
            if(target.selector.empty()||!plain(target.selector,320)||!plain(target.hint,96)||
                std::find(kinds.begin(),kinds.end(),target.kind)==kinds.end()||
                (target.stability!="stable"&&target.stability!="tag"&&target.stability!="path")||
                !seen.insert(target.selector).second)continue;
            out.survey.push_back(std::move(target));
        }
        out.status=out.survey.empty()?"empty":r->at(2)==true?"limited":"ok";
    }catch(...){out.survey.clear();out.status="blocked";}
    return out;
}
// Resolve the same accessible name and route again in the current document.
// Only the local, validated path is joined to the original origin. No arbitrary
// address or script crosses the agent protocol.
Result followSection(const Web& s,const Action& which,const Alive& alive,const Alive& consent={}){
    const auto epoch=s->pane?s->pane->data->epoch.load():0;
    auto check=checkedWebAction(s,which,alive);
    if(check!="ready")return {false,check};
    if(which.op!="navigate"||!sectionPath(which.route)||s->loading||
        (s->pane&&(!consent||!s->learning()||epoch!=s->pane->data->epoch)))return {};
    s->visiting=s->origin+wstring(which.route.begin(),which.route.end());
    s->startedVisit=false;
    if(!alive()||(consent&&!consent()))return {false,"cancelled"};
    s->loading=true;
    if(FAILED(s->view->Navigate(s->visiting.c_str()))||
       !s->wait(alive,[&]{return s->startedVisit&&!s->loading;}))return s->error();
    WStr actual;
    if(FAILED(s->view->get_Source(&actual.p))||!actual.p||s->visiting!=actual.p)return {false,"navigation"};
    s->visiting.clear();
    return {true,"ok"};
}
Update visitSection(const Web& s,const Checklist& task,const Alive& running){
    Update out{"visited",{},task.revision};
    out.status="blocked";
    auto& pane=*s->pane;
    if(task.actions.size()!=1||!pane.picking||pane.switching||task.pageEpoch!=pane.data->epoch)return out;
    auto until=GetTickCount64()+10500;
    auto alive=[&]{return running()&&s->learning()&&!pane.switching&&GetTickCount64()<until;};
    if(!alive())return out;
    if(!followSection(s,task.actions.front(),alive,task.consent).ok){
        // A cancelled or timed-out navigation must never outlive its grant.
        if(!s->visiting.empty()){s->view->Stop();s->failed=true;}
        return out;
    }
    const auto epoch=pane.data->epoch.load();
    auto settle=GetTickCount64()+1500;
    do{
        if(!s->rest(alive,135)||epoch!=pane.data->epoch)return out;
        auto found=surveyPage(s,task,alive);
        if(found.status!="empty"){
            if(found.pageEpoch!=epoch||!alive()||!task.consent())return out;
            found.code="visited";return found;
        }
    }while(GetTickCount64()<settle);
    out.status="empty";return out;
}
void guidePoint(const Web& s,const Alive& alive){
    auto& pane=*s->pane;
    const bool pick=pane.pressed;
    const POINT point=pick?pane.selection:pane.pointer;
    const auto generation=pane.generation;
    int amount=pick?0:pane.wheel;
    pane.pressed=false;pane.wheel=0;pane.hover=amount!=0;
    RECT rc{};
    if(!GetClientRect(pane.shield,&rc)||!PtInRect(&rc,point))return;
    if(amount)ShowWindow(pane.outline,SW_HIDE);
    const auto data=J::array({"","","",amount?"wheel":"point",J::array({double(point.x)/rc.right,double(point.y)/rc.bottom,amount})});
    auto r=evaluatePage(s,data,alive,4096);
    if(!alive()||generation!=pane.generation||!pane.picking||amount||s->loading)return;
    const auto denied=[&](const char* why){
        ShowWindow(pane.outline,SW_HIDE);
        if(pick){
            pane.data->publish({why});
            pane.hint(L"Choose a different element",L"Выберите другой элемент");
        }
    };
    if(!r||!r->is_array()||r->empty()||r->at(0)!=1)
        return denied(r&&*r==J::array({-2})?"ambiguous":"protected");
    // All return data (including dimensions) is untrusted. No page-provided
    // names or arbitrary keys are propagated to the bridge or to the agent.
    try{
        const auto text=[&](size_t k,size_t max){
            auto v=r->at(k).get<string>();
            if(v.size()>max||std::any_of(v.begin(),v.end(),[](unsigned char c){return c<32||c==127;}))
                throw std::invalid_argument("target");
            return v;
        };
        if(r->size()!=9)return denied("blocked");
        WebTarget target{text(1,12),text(2,320),text(3,8),text(4,120),text(5,320),text(6,320)};
        target.caption=text(8,120);
        static constexpr std::array kinds={"check","select","input","button","table","cell","number","element","file"};
        if(target.selector.empty()||std::find(kinds.begin(),kinds.end(),target.kind)==kinds.end()||
           (target.stability!="stable"&&target.stability!="tag"&&target.stability!="path"))return denied("blocked");
        RECT bounds{};
        if(!guideBounds(r->at(7),rc,bounds))return denied("blocked");
        if(pick||pane.hot)pane.highlight(bounds);
        if(pick){
            pane.hint(L"Selected · edit the step in Airkeep",L"Выбрано · настройте шаг");
            pane.data->publish({"picked",std::move(target)});
        }
    }catch(...){denied("blocked");}
}
}
// Fresh, read-only WebView. Never replay a command, a sign-in or a file
// selection just to diagnose a broken target. Saved link steps may be followed
// after local confirmation, with the same boundary checks as execution.
Audit auditSite(const Request& req,const Alive& alive){
    Apartment apt;
    if(FAILED(apt.code)||IsUserAnAdmin()||!alive()||req.actions.empty()||req.actions.size()>20)return {};
    http::Endpoint dest;
    if(!http::parse(req.target,dest))return {};
#ifdef PULSE_WEB_FIXTURE
    if(dest.host!=L"127.0.0.1")return {};
#endif
    Request readonly{req.target,{},false,req.ru};
    auto s=std::make_shared<WebSession>();
    s->origin=dest.origin();s->ru=req.ru;s->auditing=true;
    if(!s->create())return {"window"};
    if(!start(s,readonly,alive))return {s->error().code};
    Audit report{"ok"};
    bool incomplete=false,command=false;
    std::optional<Update> candidates;
    wstring expected=req.target;
    if(expected==s->origin)expected+=L"/";
    auto current=[&]{
        WStr source;
        return alive()&&!s->loading&&!s->blocked&&!s->failed&&
            SUCCEEDED(s->view->get_Source(&source.p))&&source.p&&expected==source.p;
    };
    if(!s->rest(alive,210)||!current())return {"navigation"};
    for(auto& step:req.actions){
        if(!current())return {"navigation"};
        if(incomplete){report.steps.push_back({"unverified"});continue;}
        if(step.op=="navigate"){
            if(command){report.steps.push_back({"unverified"});incomplete=true;continue;}
            auto result=followSection(s,step,alive);
            if(!result.ok)return {result.code};
            expected=s->origin+wstring(step.route.begin(),step.route.end());
            if(!s->rest(alive,210)||!current())return {"navigation"};
            candidates.reset();report.steps.push_back({"ready"});continue;
        }
        auto status=checkedWebAction(s,step,alive);
        Finding issue{status};
        if(status=="missing"&&!command&&repairable(step.op)&&!recoveryKey(step).empty()){
            // A disabled, covered or hidden original must never be treated as absent.
            auto absent=evaluatePage(s,J::array({"",step.selector,"","absent"}),alive);
            if(!absent||*absent!=J::array({1}))issue={"protected"};
            else{
                if(!candidates)candidates=surveyPage(s,{1,{},GuideQuery::Repair},alive);
                if(candidates->status=="ok"){
                    Replacement pick(step);
                    for(auto& c:candidates->survey){
                        if(!fits(step,c.kind)||c.selector==step.selector)continue;
                        pick.consider(c.selector,c.hint);
                    }
                    issue=pick.match;
                    if(issue.status=="suggest"){
                        auto next=step;next.selector=issue.selector;next.match=issue.caption;next.repaired=true;
                        if(checkedWebAction(s,next,alive)!="ready")issue={"protected"};
                    }
                }else if(candidates->status=="limited")issue={"limited"};
            }
        }
        report.steps.push_back(issue);
        if(step.op=="assist"||step.op=="file")incomplete=true;
        if(step.op=="click"||step.op=="fill"||step.op=="select"||step.op=="check"||step.op=="uncheck")command=true;
    }
    if(!current())return {"navigation"};
    return report;
}
Result guideBrowser(const Request& req,const std::shared_ptr<WebGuide>& state,const Alive& running){
    if(!state||!req.host||IsUserAnAdmin())return {};
    Apartment apt;
    if(FAILED(apt.code))return {};
    http::Endpoint dest;
    if(!http::parse(req.target,dest))return {};
#ifdef PULSE_WEB_FIXTURE
    if(dest.host!=L"127.0.0.1")return {};
#endif
    const auto expiry=GetTickCount64()+600000;
    auto alive=[&]{
        return !req.host->cancelled&&!state->finish&&GetTickCount64()<expiry&&running();
    };
    if(!alive())return {false,"cancelled"};
    auto s=std::make_shared<WebSession>();
    s->origin=dest.origin();s->ru=req.ru;s->host=req.host;
    s->pane=std::make_unique<BrowserPane>();
    auto& pane=*s->pane;
    pane.data=state;pane.write=req.write;pane.ru=req.ru;
    if(!s->create())return {false,"window"};
    s->host->requested=true;
    if(!s->wait(alive,[&]{return s->host->parent.load()!=nullptr;}))return {false,"cancelled"};
    if(!start(s,req,alive))return alive()?s->error():Result{false,"cancelled"};
    if(!selectionMode(s,true,alive))return {false,"blocked"};
    if(!s->arrange())return {false,"window"};
    state->publish({"picking"});
    ULONGLONG next=0;
    while(s->pump(alive)){
        if(!s->arrange())return {false,"window"};
        if(!s->loading){
            if(pane.switching){
                ++state->epoch;
                if(!selectionMode(s,!pane.picking,alive))return {false,"blocked"};
                state->publish({pane.picking?"picking":"manual"});
            }
            std::optional<Checklist> task;
            {std::lock_guard lock(state->guard);task.swap(state->next);}
            if(task&&task->query!=GuideQuery::Probe){
                auto update=task->query==GuideQuery::Visit?visitSection(s,*task,alive):
                    task->query==GuideQuery::Survey||task->query==GuideQuery::Repair?surveyPage(s,*task,alive):guideHelp(s,*task,alive);
                if(alive())state->publish(std::move(update));
            }else if(task&&task->actions.size()<=20){
                Update update{"checked",{},task->revision,{}};
                for(auto& action:task->actions){
                    if(!alive())break;
                    update.results.push_back(action.op=="navigate"?"route":s->loading?"missing":checkedWebAction(s,action,alive));
                }
                if(alive())state->publish(std::move(update));
            }
            if(pane.picking&&s->hasBounds&&(pane.pressed||(pane.hover&&GetTickCount64()>=next))){
                guidePoint(s,alive);next=GetTickCount64()+38;
            }
        }
        MsgWaitForMultipleObjectsEx(0,nullptr,pane.hover?24:78,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    s->host->requested=false;
    if(req.host->cancelled||s->closed||!running())return {false,"cancelled"};
    if(state->finish)return {true,"finished"};
    return s->error();
}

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
        if(step.delay>60||!allowedCondition(step.op,step.condition,step.waitSeconds))return {};
        auto& op=step.op;
        if(op=="wait"||op=="read"||op=="rows"||op=="sum"||op=="minimum"||op=="maximum"||op=="checked"||op=="open"||op=="snapshot")continue;
        if(op=="navigate"&&req.write&&sectionPath(step.route)&&!step.match.empty())continue;
        if(!req.write||(op!="fill"&&op!="click"&&op!="select"&&op!="check"&&op!="uncheck"&&op!="file"&&op!="assist"))return {};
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
    int output=0;
    std::optional<int> baseline;
    unsigned watchedDocument=0;
    auto readOnce=[&](const Action& step,const Alive& running)->Result{
        if(!alive()||!running())return {false,"cancelled"};
        if(s->documentGeneration!=watchedDocument||s->loading)return {false,"waitTarget"};
        if(step.condition.empty()||!allowedCondition(step.op,step.condition,step.waitSeconds))return {};
        auto data=script(s,step,running);
        if(s->documentGeneration!=watchedDocument||s->loading)return {false,"waitTarget"};
        if(!data||!data->is_array()||data->empty()||!data->at(0).is_number_integer())return {};
        int code=data->at(0).get<int>();
        if(code==0)return {false,"missing"};
        if(code!=1)return {false,code==-2?"ambiguous":"protected"};
        if(step.op=="wait")return {true,"ok"};
        if(data->size()!=2||!data->at(1).is_number_integer()||data->at(1)<-1000000000||data->at(1)>1000000000)return {};
        return {true,"ok",data->at(1).get<int>()};
    };
    for(size_t at=0;at<req.actions.size();++at){
        const auto& step=req.actions[at];
        auto op=step.op;
        if(step.skipInput){if(op!="select"&&op!="fill")return {};if(trace)trace(int(at)+1,"skipped");continue;}
        if(trace)trace(int(at)+1,op);
        if(!alive())return {false,"cancelled"};
        if(!s->wait(alive,[&]{return !s->loading;}))return s->error();
        if(step.delay&&(!s->rest(alive,step.delay*1000u)||!s->wait(alive,[&]{return !s->loading;})))return s->error();
        if(takeBeforeCommand(req.actions,at)){
            watchedDocument=s->documentGeneration;
            auto sample=readOnce(req.actions[at+1],alive);
            if(!sample.ok){
                if(trace)trace(int(at)+2,"baseline");
                return {false,alive()?"waitBaseline":"cancelled"};
            }
            baseline=sample.value;
        }
        if(!step.condition.empty()){
            if(!baseline)watchedDocument=s->documentGeneration;
            auto result=observe(step,baseline,alive,[&](const Alive& pending){return readOnce(step,pending);},
                [&](const Alive& pending){return s->rest(pending,135);});
            if(!result.ok)return result;
            if(op!="wait")output=result.value;
            baseline.reset();
            continue;
        }
        if(op=="open")continue;
        if(op=="navigate"){
            auto moved=followSection(s,step,alive);
            if(!moved.ok)return moved;
            continue;
        }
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
            if(op=="rows"||op=="checked"||op=="read"||op=="sum"||op=="minimum"||op=="maximum"){
                if(r->size()!=2||!r->at(1).is_number_integer()||r->at(1)<-1000000000||r->at(1)>1000000000)return {};
                output=r->at(1).get<int>();
            }
            if(op=="file"){
                if(!prompt(op))return {false,"cancelled"};
                auto state=script(s,step,alive);
                if(!state||*state!=J::array({1,1}))return {false,"file"};
            }
            if(op=="snapshot"&&!snapshot(s,alive))return {false,"snapshot"};
            if((op=="click"||op=="fill"||op=="select"||op=="check"||op=="uncheck")&&!s->rest(alive,180))return s->error();
            break;
        }
    }
    return {true,"ok",output};
}
}
