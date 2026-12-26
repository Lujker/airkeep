#include "interactive.hpp"
#include <ole2.h>
#include <uiautomation.h>
#include <wrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wtsapi32.h>
#include <dwmapi.h>
#include <array>
#include <mutex>
#include <algorithm>
#include <optional>
#include <cwctype>
#include <memory>
#include <limits>
#pragma comment(lib,"uiautomationcore.lib")
#pragma comment(lib,"oleaut32.lib")
#pragma comment(lib,"wtsapi32.lib")

namespace pulse::interactive {
namespace {
using Microsoft::WRL::ComPtr;
using std::wstring;
using std::string;
struct LocalCom {
    HRESULT code=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    DPI_AWARENESS_CONTEXT context=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    ~LocalCom(){if(context)SetThreadDpiAwarenessContext(context);if(SUCCEEDED(code))CoUninitialize();}
};
struct Unique {
    HANDLE value{};
    ~Unique(){if(value&&value!=INVALID_HANDLE_VALUE)CloseHandle(value);}
};
struct Text {
    BSTR data{};
    ~Text(){SysFreeString(data);}
    wstring stringValue()const{return data?wstring(data,SysStringLen(data)):L"";}
};
wstring chars(const string& s){
    auto length=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);
    if(length<=0)return {};
    wstring result(length,0);
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),result.data(),length);return result;
}
string bytes(const wstring& s){
    auto length=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);
    if(length<=0)return {};
    string result(length,0);
    WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),result.data(),length,nullptr,nullptr);
    return result;
}
bool sameOwner(HANDLE process){
    Unique local,target;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&local.value)||!OpenProcessToken(process,TOKEN_QUERY,&target.value))return false;
    alignas(TOKEN_USER) BYTE a[sizeof(TOKEN_USER)+SECURITY_MAX_SID_SIZE]{};
    alignas(TOKEN_USER) BYTE b[sizeof(TOKEN_USER)+SECURITY_MAX_SID_SIZE]{};
    TOKEN_ELEVATION level{};DWORD out=0,uiAccess=1;
    return GetTokenInformation(local.value,TokenUser,a,sizeof(a),&out)&&
           GetTokenInformation(target.value,TokenUser,b,sizeof(b),&out)&&
           EqualSid(reinterpret_cast<TOKEN_USER*>(a)->User.Sid,reinterpret_cast<TOKEN_USER*>(b)->User.Sid)&&
           GetTokenInformation(target.value,TokenElevation,&level,sizeof(level),&out)&&!level.TokenIsElevated&&
           GetTokenInformation(target.value,TokenUIAccess,&uiAccess,sizeof(uiAccess),&out)&&!uiAccess;
}
bool identify(HWND window,App& app){
    if(!IsWindowVisible(window)||GetAncestor(window,GA_ROOT)!=window||GetWindow(window,GW_OWNER)||
        (GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_TOOLWINDOW))return false;
    DWORD pid{},session{},self{},cloaked{};
    if(!GetWindowThreadProcessId(window,&pid)||!pid||pid==GetCurrentProcessId()||
        !ProcessIdToSessionId(pid,&session)||!ProcessIdToSessionId(GetCurrentProcessId(),&self)||session!=self||
        FAILED(DwmGetWindowAttribute(window,DWMWA_CLOAKED,&cloaked,sizeof(cloaked)))||cloaked)return false;
    Unique process{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid)};
    wchar_t file[32768]{},name[257]{};
    DWORD length=static_cast<DWORD>(std::size(file));
    if(!process.value||!sameOwner(process.value)||!QueryFullProcessImageNameW(process.value,0,file,&length)||
       !GetClassNameW(window,name,257)||!name[0])return false;
    auto leaf=wcsrchr(file,L'\\');
    if(!leaf||wcslen(file)<4||file[1]!=L':'||file[2]!=L'\\')return false;
    for(auto denied:{L"consent.exe",L"credentialuibroker.exe",L"logonui.exe",L"winlogon.exe",L"wslpulse.exe",L"lsass.exe",
        L"securityhealthsystray.exe",L"applicationframehost.exe",L"taskmgr.exe"})
        if(!_wcsicmp(leaf+1,denied))return false;
    app={window,pid,file,name};return true;
}
bool sameWindow(const App& expected){
    App app;return identify(expected.window,app)&&app.pid==expected.pid&&app.windowClass==expected.windowClass&&
        !_wcsicmp(app.path.c_str(),expected.path.c_str());
}
bool activeDesktop(){
    if(IsUserAnAdmin())return false;
    auto desktop=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);
    if(!desktop)return false;
    wchar_t name[128]{};DWORD count{};
    bool ok=GetUserObjectInformationW(desktop,UOI_NAME,name,sizeof(name),&count)&&!_wcsicmp(name,L"Default");
    CloseDesktop(desktop);
    if(!ok)return false;
    LPWSTR raw{};DWORD size=0;
    if(!WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE,WTS_CURRENT_SESSION,WTSSessionInfoEx,&raw,&size))return false;
    auto info=reinterpret_cast<WTSINFOEXW*>(raw);
    ok=size>=sizeof(WTSINFOEXW)&&info->Level==1&&info->Data.WTSInfoExLevel1.SessionState==WTSActive&&
        info->Data.WTSInfoExLevel1.SessionFlags==WTS_SESSIONSTATE_UNLOCK;
    WTSFreeMemory(raw);return ok;
}
#ifdef PULSE_UI_FIXTURE
// The fixture substitutes only the focus and lock state. It still uses a real
// second process, tokens, HWND, UIA provider and controls in a non-active window.
std::atomic<HWND> fixtureFocus{};
std::atomic<bool> fixtureLocked{};
HWND foreground(){return fixtureFocus.load();}
bool sessionOpen(){return !fixtureLocked.load();}
#else
HWND foreground(){return GetForegroundWindow();}
bool sessionOpen(){return activeDesktop();}
#endif
bool target(const App& app){return sessionOpen()&&foreground()==app.window&&sameWindow(app)&&!IsIconic(app.window);}
ComPtr<IUIAutomation> client(){
    ComPtr<IUIAutomation2> service;
    if(FAILED(CoCreateInstance(CLSID_CUIAutomation8,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&service)))||
        FAILED(service->put_ConnectionTimeout(1000))||FAILED(service->put_TransactionTimeout(1200)))return {};
    return service;
}
bool idValid(wstring id){
    if(id.empty()||id.size()>160||std::any_of(id.begin(),id.end(),[](wchar_t c){return c<32||c==127;}))return false;
    for(auto& c:id)c=wchar_t(towlower(c));
    for(auto key:{L"password",L"secret",L"passwd",L"token",L"passcode",L"otp",L"credential",L"парол",L"pinentry"})
        if(id.find(key)!=wstring::npos)return false;
    return true;
}
bool safeElement(IUIAutomationElement* el,const App& host,Action& where,RECT& rect){
    BOOL secure=TRUE,offscreen=TRUE,enabled=FALSE;
    int pid{},type{};RECT bounds{},intersect{};
    Text id;
    if(!el||FAILED(el->get_CurrentProcessId(&pid))||DWORD(pid)!=host.pid||
       FAILED(el->get_CurrentIsPassword(&secure))||secure||FAILED(el->get_CurrentIsOffscreen(&offscreen))||offscreen||
       FAILED(el->get_CurrentIsEnabled(&enabled))||!enabled||
       FAILED(el->get_CurrentControlType(&type))||FAILED(el->get_CurrentBoundingRectangle(&rect))||
       !GetWindowRect(host.window,&bounds)||!IntersectRect(&intersect,&bounds,&rect)||!EqualRect(&intersect,&rect)||
       FAILED(el->get_CurrentAutomationId(&id.data))||!idValid(id.stringValue()))return false;
    if(type!=UIA_ButtonControlTypeId&&type!=UIA_EditControlTypeId&&type!=UIA_TextControlTypeId&&
       type!=UIA_CheckBoxControlTypeId&&type!=UIA_ComboBoxControlTypeId&&type!=UIA_ListItemControlTypeId&&
       type!=UIA_HyperlinkControlTypeId&&type!=UIA_ProgressBarControlTypeId)return false;
    where.selector=bytes(id.stringValue());where.type=type;
    return !where.selector.empty();
}
ComPtr<IUIAutomationElement> findControl(IUIAutomation* app,IUIAutomationElement* root,const Action& which,bool& multiple){
    VARIANT id;VariantInit(&id);id.vt=VT_BSTR;id.bstrVal=SysAllocString(chars(which.selector).c_str());
    if(!id.bstrVal)return {};
    ComPtr<IUIAutomationCondition> byID;
    auto hr=app->CreatePropertyCondition(UIA_AutomationIdPropertyId,id,&byID);VariantClear(&id);
    ComPtr<IUIAutomationElementArray> matches;int count=0;
    if(FAILED(hr)||FAILED(root->FindAll(TreeScope_Descendants,byID.Get(),&matches))||!matches||
       FAILED(matches->get_Length(&count))||count<=0)return {};
    if(count!=1){multiple=true;return {};}
    ComPtr<IUIAutomationElement> el;
    if(FAILED(matches->GetElement(0,&el)))return {};
    return el;
}
void highlight(const RECT& rect){
    auto x=rect.left-3,y=rect.top-3,w=rect.right-rect.left+6,h=rect.bottom-rect.top+6;
    auto hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE,
        L"STATIC",L"",WS_POPUP|SS_BLACKRECT,x,y,w,h,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!hwnd)return;
    auto outer=CreateRectRgn(0,0,w,h),inner=CreateRectRgn(3,3,w-3,h-3);
    CombineRgn(outer,outer,inner,RGN_DIFF);DeleteObject(inner);
    if(!SetWindowRgn(hwnd,outer,FALSE)){DeleteObject(outer);DestroyWindow(hwnd);return;}
    SetLayeredWindowAttributes(hwnd,0,234,LWA_ALPHA);
    SetWindowPos(hwnd,HWND_TOPMOST,x,y,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    UpdateWindow(hwnd);
    auto dc=GetDC(hwnd);RECT rc{0,0,w,h};
    auto color=CreateSolidBrush(RGB(95,210,255));FillRect(dc,&rc,color);DeleteObject(color);
    ReleaseDC(hwnd,dc);Sleep(440);DestroyWindow(hwnd);
}
Pick inspectPoint(const App& app,POINT pt,bool show){
    Pick result;
    if(!target(app)||GetAncestor(WindowFromPoint(pt),GA_ROOT)!=app.window)return result;
    auto uia=client();ComPtr<IUIAutomationElement> root,el;
    if(!uia||FAILED(uia->ElementFromPoint(pt,&el))||FAILED(uia->ElementFromHandle(app.window,&root))||
        !safeElement(el.Get(),app,result.control,result.bounds))return result;
    bool multiple=false;
    auto check=findControl(uia.Get(),root.Get(),result.control,multiple);BOOL same=FALSE;
    if(!check||FAILED(uia->CompareElements(el.Get(),check.Get(),&same))||!same||!target(app))return {};
    if(show)highlight(result.bounds);
    result.code="ok";return result;
}
} // namespace
bool unlocked(){return activeDesktop();}
std::vector<App> windows(){
    std::vector<App> apps;
    if(!sessionOpen())return apps;
    EnumWindows([](HWND window,LPARAM ctx)->BOOL{
#ifdef PULSE_UI_FIXTURE
        wchar_t fixtureName[80]{};
        if(!GetClassNameW(window,fixtureName,80)||wcscmp(fixtureName,L"PulseUserActionFixture"))return TRUE;
#endif
        auto& items=*reinterpret_cast<std::vector<App>*>(ctx);
        try{
            App app;
            if(identify(window,app))items.push_back(std::move(app));
        }catch(...){return FALSE;}
        return items.size()<128;
    },reinterpret_cast<LPARAM>(&apps));return apps;
}
Pick pick(const App& app,const Alive& alive){
    LocalCom apt;
    if(FAILED(apt.code)||!sameWindow(app))return {};
    for(int i=0;i<80&&alive();++i)Sleep(50);
    POINT pt{};
    if(!alive()||!GetPhysicalCursorPos(&pt))return {};
    return inspectPoint(app,pt,true);
}
namespace {
std::optional<App> bindWindow(const Request& req,const Alive& alive,string& failure,bool waitFocus){
    if(!sessionOpen()){failure="locked";return {};}
    auto apps=windows();std::optional<App> match;
    for(const auto& item:apps){
        if(_wcsicmp(item.path.c_str(),req.target.c_str())||item.windowClass!=req.windowClass)continue;
        if(match){failure="ambiguous";return {};}
        match=item;
    }
    if(!match){failure="window";return {};}
    if(waitFocus){
        const auto limit=GetTickCount64()+6000;
        while(alive()&&sessionOpen()&&!target(*match)&&GetTickCount64()<limit)Sleep(80);
        if(!alive()){failure="cancelled";return {};}
        if(!target(*match)){failure="focus";return {};}
    }
    return match;
}
bool writeAction(const string& op){return op!="read"&&op!="wait";}
Result perform(IUIAutomation* uia,IUIAutomationElement* root,const App& app,const Action& which,const Alive& alive,int& value){
    auto op=which.op;
    if(!alive()||!target(app))return {false,"focus"};
    if(op=="maximize"||op=="minimize"||op=="restore"){
        ComPtr<IUIAutomationWindowPattern> pattern;
        if(FAILED(root->GetCurrentPatternAs(UIA_WindowPatternId,IID_PPV_ARGS(&pattern)))||!pattern||
            !alive()||!target(app))return {};
        auto state=op=="restore"?WindowVisualState_Normal:op=="maximize"?WindowVisualState_Maximized:WindowVisualState_Minimized;
        if(FAILED(pattern->SetWindowVisualState(state)))return {};
        return {true,"ok"};
    }
    if(which.selector.empty()||!idValid(chars(which.selector)))return {};
    while(alive()){
        if(!target(app))return {false,"focus"};
        bool multiple=false;
        auto el=findControl(uia,root,which,multiple);
        if(multiple)return {false,"ambiguous"};
        if(!el){
            if(op!="wait")return {false,"missing"};
            Sleep(100);continue;
        }
        Action current;RECT bounds{};
        if(!safeElement(el.Get(),app,current,bounds)||current.selector!=which.selector||current.type!=which.type)return {false,"protected"};
        auto permission=[&]{
            if(!alive()||!target(app)||!IsWindowEnabled(app.window))return false;
            Action latest;RECT now{};
            return safeElement(el.Get(),app,latest,now)&&latest.selector==which.selector&&latest.type==which.type&&
                alive()&&foreground()==app.window;
        };
        if(op=="wait")return {true,"ok"};
        if(op=="read"&&which.type==UIA_TextControlTypeId){
            Text name;
            if(!permission()||FAILED(el->get_CurrentName(&name.data))||!name.data||SysStringLen(name.data)>11)return {};
            auto text=name.stringValue();
            if(text.empty()||text==L"-"||text.find_first_not_of(L"0123456789",text[0]==L'-'?1:0)!=wstring::npos)return {false,"integer"};
            auto v=_wtoi64(text.c_str());if(v<-1000000000||v>1000000000)return {false,"integer"};
            value=int(v);return {true,"ok",value};
        }
        if(op=="click"&&which.type==UIA_ButtonControlTypeId){
            ComPtr<IUIAutomationInvokePattern> action;
            if(FAILED(el->GetCurrentPatternAs(UIA_InvokePatternId,IID_PPV_ARGS(&action)))||!action||!permission())return {};
            if(FAILED(action->Invoke()))return {false,"invoke"};
            return {true,"ok"};
        }
        if(op=="fill"&&which.type==UIA_EditControlTypeId&&!which.input.empty()&&which.input.size()<=512){
            auto text=chars(which.input);BOOL readOnly=TRUE;
            ComPtr<IUIAutomationValuePattern> edit;
            if(text.empty()||FAILED(el->GetCurrentPatternAs(UIA_ValuePatternId,IID_PPV_ARGS(&edit)))||!edit||
                FAILED(edit->get_CurrentIsReadOnly(&readOnly))||readOnly||!permission())return {};
            Text valueIn{SysAllocString(text.c_str())};
            if(!valueIn.data||FAILED(edit->SetValue(valueIn.data)))return {false,"input"};
            return {true,"ok"};
        }
        return {};
    }
    return {false,"timeout"};
}
// The recorder must never capture a replay or a second recording from Pulse.
std::atomic_flag occupied=ATOMIC_FLAG_INIT;
struct Exclusive {
    const bool acquired=!occupied.test_and_set();
    ~Exclusive(){if(acquired)occupied.clear();}
};
} // namespace
Result desktop(const Request& req,const Alive& alive,const Trace& trace){
    Exclusive use;
    if(!use.acquired)return {false,"busy"};
    LocalCom apt;
    if(FAILED(apt.code)||!alive()||req.actions.empty()||req.actions.size()>20)return {};
    string status;
    auto app=bindWindow(req,alive,status,true);
    if(!app)return {false,status};
    auto uia=client();
    ComPtr<IUIAutomationElement> root;
    if(!uia||FAILED(uia->ElementFromHandle(app->window,&root)))return {};
    int index=0,output=0;
    for(const auto& action:req.actions){
        if(writeAction(action.op)&&!req.write)return {};
        if(trace)trace(++index,action.op);
        auto reply=perform(uia.Get(),root.Get(),*app,action,alive,output);
        if(!reply.ok)return reply;
    }
    return {true,"ok",output};
}
namespace {
struct Capture {
    App app;
    std::vector<std::pair<size_t,string>> buttons;
    std::shared_ptr<Recording> state;
    std::mutex guard;
    std::vector<Recorded> actions;
    ULONGLONG last{};
    void invoked(IUIAutomationElement* sender){
        if(!state->ready||state->stop||state->pause||state->cancel||!target(app))return;
        Action action;RECT rect{};
        if(!safeElement(sender,app,action,rect)||action.type!=UIA_ButtonControlTypeId)return;
        for(auto& [index,selector]:buttons)if(action.selector==selector){
            std::lock_guard lock(guard);
            if(!state->ready||state->stop||state->pause||state->cancel||!target(app)||actions.size()>=20)return;
            auto now=GetTickCount64();
            unsigned delay=last?unsigned(std::min<ULONGLONG>((now-last+500)/1000,300)):0;
            actions.push_back({index,delay});last=now;
            state->count=unsigned(actions.size());if(actions.size()==20)state->stop=true;
            return;
        }
    }
};
class InvokeHandler final:public Microsoft::WRL::RuntimeClass<
    Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,IUIAutomationEventHandler> {
public:
    std::shared_ptr<Capture> scope;
    HRESULT STDMETHODCALLTYPE HandleAutomationEvent(IUIAutomationElement* sender,EVENTID event) override{
        if(event==UIA_Invoke_InvokedEventId){
            try{scope->invoked(sender);}catch(...){scope->state->cancel=true;}
        }
        return S_OK;
    }
};
// A compact, non-activating status strip stays visible over the selected app.
// Clicks go only to its own pause, finish and discard buttons.
struct Badge {
    std::shared_ptr<Recording> state;
    HWND panel{},legend{},pause{};
    bool ru=false;
    static LRESULT CALLBACK proc(HWND window,UINT message,WPARAM wp,LPARAM lp){
        auto badge=reinterpret_cast<Badge*>(GetWindowLongPtrW(window,GWLP_USERDATA));
        if(badge){
            if(message==WM_COMMAND){
                switch(LOWORD(wp)){
                    case 1:badge->state->pause=!badge->state->pause;break;
                    case 2:badge->state->stop=true;break;
                    case 3:badge->state->cancel=true;break;
                }return 0;
            }
            if(message==WM_CLOSE){badge->state->cancel=true;return 0;}
            if(message==WM_CTLCOLORSTATIC){
                auto dc=reinterpret_cast<HDC>(wp);
                SetTextColor(dc,badge->state->pause?RGB(245,202,105):RGB(255,152,163));
                SetBkMode(dc,TRANSPARENT);
                return reinterpret_cast<LRESULT>(GetStockObject(BLACK_BRUSH));
            }
        }
        return DefWindowProcW(window,message,wp,lp);
    }
    bool open(HWND owner){
        auto h=GetModuleHandleW(nullptr);
        const wchar_t* name=L"PulseRecordingStatus";
        WNDCLASSW cls{};cls.hInstance=h;cls.lpfnWndProc=proc;cls.lpszClassName=name;
        cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.hbrBackground=reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
        if(!RegisterClassW(&cls)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        MONITORINFO area{sizeof(MONITORINFO)};
        if(!GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&area))return false;
        auto& rc=area.rcWork;
        auto width=std::min(rc.right-rc.left-8,LONG(MulDiv(400,int(GetDpiForWindow(owner)),96)));
        int hgt=MulDiv(36,int(GetDpiForWindow(owner)),96);
        panel=CreateWindowExW(WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,name,L"WSL Pulse",
                WS_POPUP,rc.right-width-4,rc.top+4,width,hgt,nullptr,nullptr,h,nullptr);
        if(!panel||width<255||hgt<24)return false;
        SetWindowLongPtrW(panel,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        auto child=[&](PCWSTR type,PCWSTR label,int left,int right,INT_PTR id){
            auto ctrl=CreateWindowExW(0,type,label,WS_CHILD|WS_VISIBLE|(id?BS_PUSHBUTTON:SS_CENTERIMAGE|SS_CENTER),
                width*left/100,3,width*(right-left)/100-3,hgt-6,panel,reinterpret_cast<HMENU>(id),h,nullptr);
            SendMessageW(ctrl,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),0);return ctrl;
        };
        legend=child(L"STATIC",L"● Pulse",0,35,0);
        pause=child(L"BUTTON",L"",35,60,1);
        auto finish=child(L"BUTTON",ru?L"Готово":L"Finish",60,80,2);
        auto discard=child(L"BUTTON",ru?L"Отмена":L"Cancel",80,100,3);
        if(!legend||!pause||!finish||!discard)return false;
        update();
#ifdef PULSE_UI_FIXTURE
        return IsWindow(panel); // Exercise the real controls without covering the test desktop.
#else
        ShowWindow(panel,SW_SHOWNOACTIVATE);
        return IsWindowVisible(panel);
#endif
    }
    void update(){
        auto label=wstring(state->pause?L"Ⅱ Pulse  ":L"● Pulse  ")+std::to_wstring(state->count.load())+L"/20";
        SetWindowTextW(legend,label.c_str());
        SetWindowTextW(pause,state->pause?(ru?L"Продолжить":L"Resume"):(ru?L"Пауза":L"Pause"));
    }
    ~Badge(){if(panel){SetWindowLongPtrW(panel,GWLP_USERDATA,0);DestroyWindow(panel);}}
};
} // namespace
Tape record(const Request& req,const std::shared_ptr<Recording>& state){
    Exclusive use;
    if(!use.acquired)return {"busy",{}};
    LocalCom apt;
    if(FAILED(apt.code)||!req.write||!state||state->cancel)return {};
    string status;
    auto app=bindWindow(req,[&]{return !state->cancel;},status,false);
    if(!app)return {status,{}};
    auto uia=client();
    ComPtr<IUIAutomationElement> root;
    if(!uia||FAILED(uia->ElementFromHandle(app->window,&root))||!root)return {};
    auto events=Microsoft::WRL::Make<InvokeHandler>();
    auto context=std::make_shared<Capture>();events->scope=context;
    context->app=*app;context->state=state;
    for(size_t i=0;i<req.actions.size();++i){
        auto& action=req.actions[i];
        if(action.op=="click"&&action.type==UIA_ButtonControlTypeId&&idValid(chars(action.selector)))
            context->buttons.emplace_back(i,action.selector);
    }
    if(context->buttons.empty())return {"noButtons",{}};
    Badge badge{state};badge.ru=req.ru;
    if(!badge.open(app->window))return {"indicator",{}};
    if(FAILED(uia->AddAutomationEventHandler(UIA_Invoke_InvokedEventId,root.Get(),TreeScope_Descendants,nullptr,events.Get())))return {};
    const auto expires=GetTickCount64()+600000;
    state->ready=true;
    unsigned shown=999;bool paused=false;
    while(!state->stop&&!state->cancel){
        if(!sessionOpen()||!sameWindow(*app)||GetTickCount64()>=expires
#ifndef PULSE_UI_FIXTURE
           ||!IsWindowVisible(badge.panel)
#endif
        ){
            state->cancel=true;break;
        }
        MSG msg;
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT)state->cancel=true;
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        if(paused!=state->pause||shown!=state->count){
            if(paused!=state->pause){std::lock_guard lock(context->guard);context->last=0;}
            paused=state->pause;shown=state->count;
            if(badge.panel)badge.update();
        }
        MsgWaitForMultipleObjectsEx(0,nullptr,75,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    state->ready=false;
    uia->RemoveAutomationEventHandler(UIA_Invoke_InvokedEventId,root.Get(),events.Get());
    std::lock_guard lock(context->guard);
    if(state->cancel){state->count=0;return {"cancelled",{}};}
    return {context->actions.empty()?"empty":"ok",std::move(context->actions)};
}
} // namespace pulse::interactive
