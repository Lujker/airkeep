#include "interactive.hpp"
#include "condition_wait.hpp"
#include "repair_match.hpp"
#include <ole2.h>
#include <uiautomation.h>
#include <wrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wtsapi32.h>
#include <dwmapi.h>
#include <array>
#include <utility>
#include <mutex>
#include <map>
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
// Tearing the last MTA down between UIA calls makes Windows rebuild its
// automation proxies on every read. Keep only the apartment infrastructure
// after first use. Never retain a client, target, element or permission here.
struct AutomationRuntime {
    std::mutex guard;
    CO_MTA_USAGE_COOKIE cookie{};
    bool ended=false;
    void retain(){
        std::lock_guard lock(guard);
        if(ended||cookie)return;
        CO_MTA_USAGE_COOKIE token{};
        if(SUCCEEDED(CoIncrementMTAUsage(&token)))cookie=token;
    }
    void end(){
        CO_MTA_USAGE_COOKIE token{};
        {
            std::lock_guard lock(guard);
            ended=true;token=std::exchange(cookie,nullptr);
        }
        if(token)CoDecrementMTAUsage(token);
    }
} runtime;
struct LocalCom {
    HRESULT code=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    DPI_AWARENESS_CONTEXT context=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    LocalCom(){if(SUCCEEDED(code))runtime.retain();}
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
    for(auto denied:{L"consent.exe",L"credentialuibroker.exe",L"logonui.exe",L"winlogon.exe",L"airkeep.exe",L"wslpulse.exe",L"lsass.exe",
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
std::atomic<DWORD> fixturePeer{};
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
    for(auto key:{L"password",L"secret",L"passwd",L"token",L"passcode",L"otp",L"credential",L"парол",L"pinentry",L"pinbox",L"passkey",L"creditcard",L"cvv",L"one-time",L"onetimecode",L"пинкод"})
        if(id.find(key)!=wstring::npos)return false;
    return true;
}
bool safeElement(IUIAutomationElement* el,const App& host,Action& where,RECT& rect,bool* disabled=nullptr){
    if(disabled)*disabled=false;
    BOOL secure=TRUE,offscreen=TRUE,enabled=FALSE;
    int pid{},type{};RECT bounds{},intersect{};
    Text id;
    if(!el||FAILED(el->get_CurrentProcessId(&pid))||DWORD(pid)!=host.pid||
       FAILED(el->get_CurrentIsPassword(&secure))||secure||FAILED(el->get_CurrentIsOffscreen(&offscreen))||offscreen||
       FAILED(el->get_CurrentIsEnabled(&enabled))||(!enabled&&!disabled)||
       FAILED(el->get_CurrentControlType(&type))||FAILED(el->get_CurrentBoundingRectangle(&rect))||
       !GetWindowRect(host.window,&bounds)||!IntersectRect(&intersect,&bounds,&rect)||!EqualRect(&intersect,&rect)||
       FAILED(el->get_CurrentAutomationId(&id.data))||!idValid(id.stringValue()))return false;
    if(type!=UIA_ButtonControlTypeId&&type!=UIA_EditControlTypeId&&type!=UIA_TextControlTypeId&&
       type!=UIA_CheckBoxControlTypeId&&type!=UIA_ComboBoxControlTypeId&&type!=UIA_ListItemControlTypeId&&
       type!=UIA_HyperlinkControlTypeId&&type!=UIA_TabItemControlTypeId&&type!=UIA_ProgressBarControlTypeId)return false;
    where.selector=bytes(id.stringValue());where.type=type;
    if(where.selector.empty()||where.selector.size()>320)return false;
    // A matching but temporarily disabled control is observable only as
    // "pending". Never expose its value, offer it for selection or act on it.
    if(disabled)*disabled=!enabled;
    return enabled!=FALSE;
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
bool highlight(const RECT& rect){
    auto x=rect.left-3,y=rect.top-3,w=rect.right-rect.left+6,h=rect.bottom-rect.top+6;
    auto hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE,
        L"STATIC",L"",WS_POPUP|SS_BLACKRECT,x,y,w,h,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!hwnd)return false;
    auto outer=CreateRectRgn(0,0,w,h),inner=CreateRectRgn(3,3,w-3,h-3);
    if(!outer||!inner){
        if(outer)DeleteObject(outer);
        if(inner)DeleteObject(inner);
        DestroyWindow(hwnd);return false;
    }
    const auto combined=CombineRgn(outer,outer,inner,RGN_DIFF);DeleteObject(inner);
    if(combined==ERROR||!SetWindowRgn(hwnd,outer,FALSE)){DeleteObject(outer);DestroyWindow(hwnd);return false;}
    if(!SetLayeredWindowAttributes(hwnd,0,234,LWA_ALPHA)||
        !SetWindowPos(hwnd,HWND_TOPMOST,x,y,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW)){
        DestroyWindow(hwnd);return false;
    }
    UpdateWindow(hwnd);
    auto dc=GetDC(hwnd);RECT rc{0,0,w,h};
    auto color=CreateSolidBrush(RGB(95,210,255));FillRect(dc,&rc,color);DeleteObject(color);
    ReleaseDC(hwnd,dc);Sleep(440);DestroyWindow(hwnd);
    return true;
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
        DWORD peerPid{};
        GetWindowThreadProcessId(window,&peerPid);
        if(!GetClassNameW(window,fixtureName,80)||(wcscmp(fixtureName,L"PulseUserActionFixture")&&
            (!fixturePeer||peerPid!=fixturePeer)))return TRUE;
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
bool writeAction(const string& op){return op!="read"&&op!="wait"&&op!="checked";}
string buttonHint(IUIAutomationElement*,int);
Result selectTab(const App&,const Action&,const Alive&,const Alive&,Inventory*);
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
    if(op=="tab")return selectTab(app,which,alive,[&]{return alive()&&target(app);},nullptr);
    if(which.selector.empty()||!idValid(chars(which.selector)))return {};
    while(alive()){
        if(!target(app))return {false,"focus"};
        bool multiple=false;
        auto el=findControl(uia,root,which,multiple);
        if(multiple)return {false,"ambiguous"};
        if(!el){
            if(op!="wait"||!which.condition.empty())return {false,"missing"};
            Sleep(100);continue;
        }
        Action current;RECT bounds{};
        bool disabled=false;
        const bool available=safeElement(el.Get(),app,current,bounds,which.condition.empty()?nullptr:&disabled);
        if((!available&&!disabled)||current.selector!=which.selector||current.type!=which.type)return {false,"protected"};
        if((which.repaired||!which.match.empty())&&
            buttonHint(el.Get(),which.type)!=which.match)return {false,"protected"};
        if(disabled)return {false,"pending"};
        auto permission=[&]{
            if(!alive()||!target(app)||!IsWindowEnabled(app.window))return false;
            Action latest;RECT now{};
            return safeElement(el.Get(),app,latest,now)&&latest.selector==which.selector&&latest.type==which.type&&
                ((!which.repaired&&which.match.empty())||buttonHint(el.Get(),latest.type)==which.match)&&
                alive()&&foreground()==app.window;
        };
        if(op=="wait")return {true,"ok"};
        if(op=="read"&&which.type==UIA_TextControlTypeId){
            Text name;
            if(!permission()||FAILED(el->get_CurrentName(&name.data)))return {};
            if(!name.data||SysStringLen(name.data)>11)return {false,"integer"};
            auto text=name.stringValue();
            if(text.empty()||text==L"-"||text.find_first_not_of(L"0123456789",text[0]==L'-'?1:0)!=wstring::npos)return {false,"integer"};
            auto v=_wtoi64(text.c_str());if(v<-1000000000||v>1000000000)return {false,"integer"};
            value=int(v);return {true,"ok",value};
        }
        if((op=="checked"||op=="check"||op=="uncheck")&&which.type==UIA_CheckBoxControlTypeId){
            ComPtr<IUIAutomationTogglePattern> box;
            ToggleState state{};
            if(FAILED(el->GetCurrentPatternAs(UIA_TogglePatternId,IID_PPV_ARGS(&box)))||!box||
               !permission()||FAILED(box->get_CurrentToggleState(&state)))return {false,"protected"};
            if(state==ToggleState_Indeterminate)
                return {false,op=="checked"&&!which.condition.empty()?"pending":"protected"};
            if(op=="checked"){
                value=state==ToggleState_On?1:0;
                return {true,"ok",value};
            }
            const auto desired=op=="check"?ToggleState_On:ToggleState_Off;
            if(state==desired)return {true,"ok"};
            // Providers can be asynchronous. Re-read state, never toggle twice.
            if(!permission()||FAILED(box->Toggle()))return {false,"invoke"};
            const auto until=GetTickCount64()+900;
            do{
                if(!permission())return {false,"focus"};
                if(FAILED(box->get_CurrentToggleState(&state)))return {false,"invoke"};
                if(state==desired)return {true,"ok"};
                if(state==ToggleState_Indeterminate)return {false,"protected"};
                Sleep(35);
            }while(alive()&&GetTickCount64()<until);
            return {false,"invoke"};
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
// The recorder must never capture a replay or a second recording from Airkeep.
std::atomic_flag occupied=ATOMIC_FLAG_INIT;
struct Exclusive {
    const bool acquired=!occupied.test_and_set();
    ~Exclusive(){if(acquired)occupied.clear();}
};
} // namespace
void endAutomationRuntime(){runtime.end();}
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
    for(auto& action:req.actions)if((writeAction(action.op)&&!req.write)||action.delay>600||
        !allowedCondition(action.op,action.condition,action.waitSeconds))return {};
    int output=0;
    std::optional<int> baseline;
    auto readOnce=[&](const Action& step,const Alive& running)->Result{
        if(step.condition.empty()||!allowedCondition(step.op,step.condition,step.waitSeconds))return {};
        int number=0;
        auto found=perform(uia.Get(),root.Get(),*app,step,running,number);
        if(!running())return {false,"cancelled"};
        if(!target(*app))return {false,"waitTarget"};
        if(found.code=="integer"&&step.op=="read")return {false,"pending"};
        return found;
    };
    for(size_t at=0;at<req.actions.size();++at){
        const auto& action=req.actions[at];
        if(action.skipInput){if(action.op!="fill")return {};if(trace)trace(int(at)+1,"skipped");continue;}
        if(trace)trace(int(at)+1,action.op);
        if(action.delay){
            auto until=GetTickCount64()+action.delay*1000ULL;
            while(GetTickCount64()<until){
                if(!alive())return {false,"cancelled"};
                if(!target(*app))return {false,"focus"};
                Sleep(70);
            }
        }
        if(takeBeforeCommand(req.actions,at)){
            auto sample=readOnce(req.actions[at+1],alive);
            if(!sample.ok){
                if(trace)trace(int(at)+2,"baseline");
                return {false,alive()?"waitBaseline":"cancelled"};
            }
            baseline=sample.value;
        }
        if(!action.condition.empty()){
            auto reply=observe(action,baseline,alive,[&](const Alive& pending){return readOnce(action,pending);},
                [&](const Alive& pending){Sleep(120);return pending();});
            if(!reply.ok)return reply;
            if(action.op!="wait")output=reply.value;
            baseline.reset();
        }else{
            auto reply=perform(uia.Get(),root.Get(),*app,action,alive,output);
            if(!reply.ok)return reply;
        }
    }
    return {true,"ok",output};
}
namespace {
string buttonHint(IUIAutomationElement* el,int type){
    if(type!=UIA_ButtonControlTypeId&&type!=UIA_CheckBoxControlTypeId&&type!=UIA_TabItemControlTypeId)return {};
    Text title;
    if(FAILED(el->get_CurrentName(&title.data))||!title.data||SysStringLen(title.data)>64)return {};
    const auto text=title.stringValue();
    if(!idValid(text)||text.find_first_of(L"@/\\")!=wstring::npos)return {};
    return bytes(text);
}
bool readyToInspect(const App& app,const Alive& alive){
    return alive()&&sessionOpen()&&!IsIconic(app.window)&&sameWindow(app);
}
ComPtr<IUIAutomationSelectionItemPattern> tabControl(IUIAutomationElement* item,const App& app,BOOL& selected){
    ComPtr<IUIAutomationSelectionItemPattern> tab;
    ComPtr<IUIAutomationElement> parent;
    int type{},pid{};
    if(!item||FAILED(item->GetCurrentPatternAs(UIA_SelectionItemPatternId,IID_PPV_ARGS(&tab)))||!tab||
       FAILED(tab->get_CurrentSelectionContainer(&parent))||!parent||
       FAILED(parent->get_CurrentProcessId(&pid))||DWORD(pid)!=app.pid||
       FAILED(parent->get_CurrentControlType(&type))||type!=UIA_TabControlTypeId||
       FAILED(tab->get_CurrentIsSelected(&selected)))return {};
    return tab;
}
// Check one exact active identifier again before every probe and highlight.
// Only execution, not configuration, requires focus in the target application.
string inspectOne(IUIAutomation* uia,IUIAutomationElement* root,const App& app,const Action& which,RECT& bounds){
    auto& op=which.op;
    if(op=="maximize"||op=="minimize"||op=="restore"){
        ComPtr<IUIAutomationWindowPattern> window;
        if(FAILED(root->GetCurrentPatternAs(UIA_WindowPatternId,IID_PPV_ARGS(&window)))||!window)return "unsupported";
        BOOL ok=FALSE;
        if(op=="maximize"&&(FAILED(window->get_CurrentCanMaximize(&ok))||!ok))return "unsupported";
        if(op=="minimize"&&(FAILED(window->get_CurrentCanMinimize(&ok))||!ok))return "unsupported";
        return "ready";
    }
    if(!idValid(chars(which.selector)))return "protected";
    bool multiple=false;
    auto el=findControl(uia,root,which,multiple);
    if(!el)return multiple?"ambiguous":"missing";
    Action seen;
    if(!safeElement(el.Get(),app,seen,bounds)||seen.selector!=which.selector||seen.type!=which.type)return "protected";
    if((which.repaired||!which.match.empty())&&buttonHint(el.Get(),seen.type)!=which.match)return "protected";
    if(op=="wait")return "ready";
    if(op=="tab"&&seen.type==UIA_TabItemControlTypeId){
        BOOL selected{};
        return !which.match.empty()&&which.match==buttonHint(el.Get(),seen.type)&&tabControl(el.Get(),app,selected)?"ready":"protected";
    }
    if(op=="click"&&seen.type==UIA_ButtonControlTypeId){
        ComPtr<IUIAutomationInvokePattern> button;
        if(SUCCEEDED(el->GetCurrentPatternAs(UIA_InvokePatternId,IID_PPV_ARGS(&button)))&&button)return "ready";
    }
    if(op=="fill"&&seen.type==UIA_EditControlTypeId){
        ComPtr<IUIAutomationValuePattern> edit;
        BOOL ro=TRUE;
        if(SUCCEEDED(el->GetCurrentPatternAs(UIA_ValuePatternId,IID_PPV_ARGS(&edit)))&&edit&&
           SUCCEEDED(edit->get_CurrentIsReadOnly(&ro))&&!ro)return "ready";
    }
    if((op=="checked"||op=="check"||op=="uncheck")&&seen.type==UIA_CheckBoxControlTypeId){
        ComPtr<IUIAutomationTogglePattern> box;
        ToggleState state{};
        if(SUCCEEDED(el->GetCurrentPatternAs(UIA_TogglePatternId,IID_PPV_ARGS(&box)))&&box&&
           SUCCEEDED(box->get_CurrentToggleState(&state))&&state!=ToggleState_Indeterminate)return "ready";
    }
    if(op=="read"&&seen.type==UIA_TextControlTypeId){
        Text title;
        if(FAILED(el->get_CurrentName(&title.data))||!title.data||SysStringLen(title.data)>11)return "integer";
        const auto label=title.stringValue();
        if(label.empty()||label==L"-"||label.find_first_not_of(L"0123456789",label[0]==L'-'?1:0)!=wstring::npos)return "integer";
        auto v=_wtoi64(label.c_str());
        return v<-1000000000||v>1000000000?"integer":"ready";
    }
    return "unsupported";
}
}
namespace {
Inventory collect(const App& app,const Alive& alive){
    if(!readyToInspect(app,alive))return {"window"};
    auto uia=client();
    ComPtr<IUIAutomationElement> root;
    ComPtr<IUIAutomationCacheRequest> cache;
    ComPtr<IUIAutomationCondition> match;
    ComPtr<IUIAutomationElementArray> controls;
    int count{};
    // Fetch *identifiers*, never values or names, in one pass over the
    // selected window. Reject duplicated IDs even if a twin is off screen.
    if(!uia||FAILED(uia->ElementFromHandle(app.window,&root))||!root||
        FAILED(uia->CreateCacheRequest(&cache))||!cache||
        FAILED(cache->AddProperty(UIA_AutomationIdPropertyId))||
        FAILED(cache->AddProperty(UIA_ControlTypePropertyId))||
        FAILED(uia->CreateTrueCondition(&match))||!match||
        FAILED(root->FindAllBuildCache(TreeScope_Descendants,match.Get(),cache.Get(),&controls))||!controls||
        FAILED(controls->get_Length(&count))||count<0)return {};
    if(count>4096)return {"large",{},true};
    struct Candidate {ComPtr<IUIAutomationElement> item;string key;bool eligible;};
    std::vector<Candidate> hits;
    std::map<string,int> copies;
    for(int i=0;i<count;++i){
        if(i%32==0&&!alive())return {"cancelled"};
        ComPtr<IUIAutomationElement> item;
        Text id;int type{};
        if(FAILED(controls->GetElement(i,&item))||!item||FAILED(item->get_CachedAutomationId(&id.data))||
                !id.data||SysStringLen(id.data)>160||!idValid(id.stringValue()))continue;
        string key=bytes(id.stringValue());
        if(key.empty()||key.size()>320)continue;
        ++copies[key];
        if(FAILED(item->get_CachedControlType(&type)))continue;
        bool useful=type==UIA_TabItemControlTypeId||type==UIA_ButtonControlTypeId||type==UIA_CheckBoxControlTypeId||type==UIA_EditControlTypeId;
        if(useful||type==UIA_TextControlTypeId||type==UIA_ComboBoxControlTypeId||
           type==UIA_ListItemControlTypeId||type==UIA_HyperlinkControlTypeId||type==UIA_ProgressBarControlTypeId)
            hits.push_back({item,key,useful});
    }
    std::stable_partition(hits.begin(),hits.end(),[](const auto& entry){return entry.eligible;});
    Inventory out;
    int examined=0;
    for(auto& hit:hits){
        if(out.items.size()>=64||++examined>192){out.limited=true;break;}
        if(!alive())return {"cancelled"};
        if(copies.at(hit.key)!=1){++out.ambiguous;continue;}
        Action target;RECT bounds{};
        if(!safeElement(hit.item.Get(),app,target,bounds)||target.selector!=hit.key)continue;
        auto hint=buttonHint(hit.item.Get(),target.type);
        if(target.type==UIA_TabItemControlTypeId){
            BOOL selected{};
            if(hint.empty()||!tabControl(hit.item.Get(),app,selected))continue;
            if(selected){out.currentTabs.push_back(target.selector);continue;}
        }
        out.items.push_back({std::move(target),std::move(hint)});
    }
    if(!readyToInspect(app,alive))return {"cancelled"};
    out.code=out.items.empty()?"empty":"ok";
    return out;
}
// A section change can be requested only for a real UIA TabItem in a tab
// container. Never focus another window or fall back to simulated pointer input.
Result selectTab(const App& app,const Action& which,const Alive& alive,const Alive& consent,Inventory* result){
    if(which.op!="tab"||which.type!=UIA_TabItemControlTypeId||which.match.empty()||
        !idValid(chars(which.selector))||!readyToInspect(app,alive)||!consent)return {};
    const auto until=GetTickCount64()+4000;
    auto allowed=[&]{return GetTickCount64()<until&&alive()&&IsWindowEnabled(app.window)&&
        (result||foreground()==app.window);};
    auto before=collect(app,allowed);
    if(before.code!="ok"&&before.code!="empty")return {false,before.code};
    auto uia=client();
    if(!uia)return {};
    auto resolve=[&](BOOL& selected)->ComPtr<IUIAutomationSelectionItemPattern>{
        if(!readyToInspect(app,allowed))return {};
        ComPtr<IUIAutomationElement> root;
        if(FAILED(uia->ElementFromHandle(app.window,&root))||!root)return {};
        bool multiple=false;
        auto el=findControl(uia.Get(),root.Get(),which,multiple);
        Action current;RECT bounds{};
        if(!el||multiple||!safeElement(el.Get(),app,current,bounds)||current.selector!=which.selector||
           current.type!=which.type||buttonHint(el.Get(),current.type)!=which.match)return {};
        return tabControl(el.Get(),app,selected);
    };
    BOOL wasSelected{};
    auto section=resolve(wasSelected);
    if(!section)return {false,"protected"};
    if(wasSelected)return result?Result{false,"changed"}:Result{true,"ok"};
    if(!consent()||!readyToInspect(app,allowed)||FAILED(section->Select()))return {};
    // Some providers set the selected flag but never activate the content.
    // Require a change in the set of supported non-tab controls as well.
    auto content=[](const Inventory& scan){
        std::map<string,int> ids;
        for(auto& row:scan.items)if(row.control.type!=UIA_TabItemControlTypeId)ids.emplace(row.control.selector,row.control.type);
        return ids;
    };
    auto prior=content(before);
    for(unsigned poll=0;poll<21&&readyToInspect(app,allowed);++poll){
        Sleep(95);
        BOOL selected{};
        if(!resolve(selected))return {false,"window"};
        if(!selected)continue;
        auto after=collect(app,allowed);
        if(after.code!="ok"||content(after)==prior)continue;
        if(!consent()||!readyToInspect(app,allowed)||!resolve(selected)||!selected)return {false,"cancelled"};
        if(result)*result=std::move(after);
        return {true,"ok"};
    }
    return {false,allowed()?"unchanged":"cancelled"};
}
} // namespace
Inventory inspect(const App& app,const Alive& alive){
    Exclusive use;
    if(!use.acquired)return {"busy"};
    LocalCom apt;
    if(FAILED(apt.code)||!sessionOpen())return {"locked"};
    return collect(app,alive);
}
Inventory visitTab(const App& app,const Action& which,const Alive& alive,const Alive& consent){
    Exclusive use;
    if(!use.acquired)return {"busy"};
    LocalCom apt;
    if(FAILED(apt.code)||!sessionOpen())return {"locked"};
    Inventory scan;
    auto move=selectTab(app,which,alive,consent,&scan);
    if(!move.ok)return {move.code};
    return scan;
}
Audit auditWindow(const Request& req,const Alive& alive){
    Exclusive use;
    if(!use.acquired)return {"busy"};
    LocalCom apt;
    if(FAILED(apt.code)||!sessionOpen())return {"locked"};
    if(req.actions.empty()||req.actions.size()>20)return {};
    string status;
    auto app=bindWindow(req,alive,status,false);
    if(!app)return {status};
    if(!readyToInspect(*app,alive)||!IsWindowEnabled(app->window))return {"window"};
    auto uia=client();
    ComPtr<IUIAutomationElement> root;
    if(!uia||FAILED(uia->ElementFromHandle(app->window,&root))||!root)return {"window"};
    std::optional<Inventory> candidates;
    Audit report{"ok",{},*app};
    for(auto& step:req.actions){
        if(!readyToInspect(*app,alive))return {"window"};
        RECT bounds{};
        Finding issue{inspectOne(uia.Get(),root.Get(),*app,step,bounds)};
        if(issue.status=="missing"&&repairable(step.op)&&!recoveryKey(step).empty()){
            if(!candidates)candidates=collect(*app,alive);
            if(candidates->limited)issue={"limited"};
            else if(candidates->code=="ok"){
                Replacement pick(step);
                for(auto& c:candidates->items){
                    if(c.control.type!=step.type||c.control.selector==step.selector)continue;
                    pick.consider(c.control.selector,c.hint);
                }
                issue=pick.match;
                if(issue.status=="suggest"){
                    auto next=step;next.selector=issue.selector;next.match=issue.caption;next.repaired=true;
                    if(inspectOne(uia.Get(),root.Get(),*app,next,bounds)!="ready")issue={"protected"};
                }
            }
        }
        report.steps.push_back(issue);
    }
    if(!readyToInspect(*app,alive))return {"window"};
    return report;
}
Result outlineWindow(const App& app,const Alive& alive,bool draw){
    Exclusive use;
    if(!use.acquired)return {false,"busy"};
    RECT area{};POINT origin{};
    if(!readyToInspect(app,alive)||!GetClientRect(app.window,&area)||!ClientToScreen(app.window,&origin)||
       area.right<12||area.bottom<12||area.right>32768||area.bottom>32768)return {false,"window"};
    // Inset the ring so a maximized window still has a visible outline.
    OffsetRect(&area,origin.x,origin.y);
    InflateRect(&area,-4,-4);
    if(!readyToInspect(app,alive))return {false,"cancelled"};
    if(draw&&!highlight(area))return {false,"window"};
    return {true,"shown"};
}
Result reveal(const App& app,const Action& control,const Alive& alive,bool draw){
    Exclusive use;
    if(!use.acquired)return {false,"busy"};
    LocalCom apt;
    if(FAILED(apt.code)||!readyToInspect(app,alive)||control.selector.empty())return {false,"window"};
    auto uia=client();
    ComPtr<IUIAutomationElement> root;
    if(!uia||FAILED(uia->ElementFromHandle(app.window,&root))||!root)return {};
    RECT bounds{};Action target=control;
    target.op="wait";
    string code=inspectOne(uia.Get(),root.Get(),app,target,bounds);
    if(code!="ready")return {false,code};
    if(!readyToInspect(app,alive))return {false,"cancelled"};
    if(draw&&!highlight(bounds))return {false,"window"};
    return {true,"shown"};
}
Update checkDesktop(const App& app,const Checklist& list,const Alive& alive){
    Exclusive use;
    if(!use.acquired)return {"busy"};
    LocalCom apt;
    if(FAILED(apt.code)||!sessionOpen())return {"locked"};
    if(!readyToInspect(app,alive))return {"window"};
    if(list.actions.empty()||list.actions.size()>20)return {"blocked"};
    auto uia=client();
    ComPtr<IUIAutomationElement> root;
    if(!uia||FAILED(uia->ElementFromHandle(app.window,&root))||!root)return {"window"};
    Update response{"checked",{},list.revision,{}};
    for(auto& control:list.actions){
        if(!readyToInspect(app,alive))return {"cancelled"};
        RECT bounds{};
        response.results.push_back(inspectOne(uia.Get(),root.Get(),app,control,bounds));
    }
    if(!readyToInspect(app,alive))return {"cancelled"};
    return response;
}
namespace {
struct Capture {
    App app;
    std::vector<std::pair<size_t,string>> buttons;
    std::shared_ptr<Recording> state;
    bool discover=false;
    std::mutex guard;
    std::vector<Recorded> actions;
    ULONGLONG last{};
    void invoked(IUIAutomationElement* sender){
        if(!state->ready||state->stop||state->pause||state->cancel||!target(app))return;
        Action action;RECT rect{};
        if(!safeElement(sender,app,action,rect)||action.type!=UIA_ButtonControlTypeId)return;
        size_t index=0;
        Element learned;
        if(discover){
            // A press is a *candidate* action until the owner reviews and
            // saves it. An event from a stale or ambiguous element is ignored.
            auto uia=client();
            ComPtr<IUIAutomationElement> root;
            if(!uia||FAILED(uia->ElementFromHandle(app.window,&root))||!root)return;
            bool multiple=false;
            auto current=findControl(uia.Get(),root.Get(),action,multiple);
            BOOL same=FALSE;
            if(!current||FAILED(uia->CompareElements(sender,current.Get(),&same))||!same)return;
            action.op="click";
            learned={action,buttonHint(sender,action.type)};
        }else{
            auto known=std::find_if(buttons.begin(),buttons.end(),[&](const auto& pair){return pair.second==action.selector;});
            if(known==buttons.end())return;
            index=known->first;
        }
        std::lock_guard lock(guard);
        if(!state->ready||state->stop||state->pause||state->cancel||!target(app)||actions.size()>=20)return;
        auto now=GetTickCount64();
        unsigned delay=last?unsigned(std::min<ULONGLONG>((now-last+500)/1000,300)):0;
        actions.push_back({index,delay,std::move(learned)});last=now;
        {
            std::lock_guard line(state->stripLock);
            state->strip.emplace_back(delay,actions.back().learned.hint);
            state->count=unsigned(actions.size());
        }
        if(actions.size()==20)state->stop=true;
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
    HFONT font{};
    bool ru=false,contrast=false;
    static HBRUSH bg(bool light){
        static const auto dark=CreateSolidBrush(RGB(20,41,62)),day=CreateSolidBrush(RGB(230,242,253));
        return light?day:dark;
    }
    HBRUSH surface()const{return contrast?GetSysColorBrush(COLOR_WINDOW):bg(state->light);}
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
            if(message==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
            if(message==WM_NCHITTEST){
                POINT p{short(LOWORD(lp)),short(HIWORD(lp))};
                RECT r{};GetClientRect(window,&r);ScreenToClient(window,&p);
                if(p.x>=0&&p.x<r.right*35/100)return HTCAPTION;
            }
            if(message==WM_DPICHANGED){
                if(badge->legend&&badge->pause&&GetDlgItem(window,3)){
                    auto r=reinterpret_cast<const RECT*>(lp);
                    SetWindowPos(window,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOACTIVATE|SWP_NOZORDER);
                    badge->layout(HIWORD(wp));
                }
                return 0;
            }
            if(message==WM_ERASEBKGND){
                RECT r{};GetClientRect(window,&r);
                FillRect(reinterpret_cast<HDC>(wp),&r,badge->surface());return 1;
            }
            if(message==WM_CTLCOLORSTATIC){
                auto dc=reinterpret_cast<HDC>(wp);
                bool light=badge->state->light;
                COLORREF ink=badge->state->pause?(light?RGB(131,76,0):RGB(255,215,132)):
                    !badge->state->focused?(light?RGB(44,80,113):RGB(180,214,238)):(light?RGB(150,25,53):RGB(255,169,186));
                SetTextColor(dc,badge->contrast?GetSysColor(COLOR_WINDOWTEXT):ink);SetBkMode(dc,TRANSPARENT);
                return reinterpret_cast<LRESULT>(badge->surface());
            }
            if(message==WM_DRAWITEM){
                auto item=reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
                if(item->CtlType!=ODT_BUTTON)return FALSE;
                HDC dc=item->hDC;
                auto saved=SaveDC(dc);
                const bool light=badge->state->light,primary=item->CtlID==2;
                COLORREF fill=light?(primary?RGB(0,89,177):RGB(210,229,247)):(primary?RGB(119,208,255):RGB(47,70,95));
                COLORREF text=(light==primary)?RGB(250,254,255):RGB(10,36,64);
                if(item->itemState&ODS_SELECTED){fill=RGB(5,93,152);text=RGB(255,255,255);}
                if(badge->contrast){
                    fill=GetSysColor(primary?COLOR_HIGHLIGHT:COLOR_BTNFACE);
                    text=GetSysColor(primary?COLOR_HIGHLIGHTTEXT:COLOR_BTNTEXT);
                }
                auto brush=CreateSolidBrush(fill);
                auto rect=item->rcItem;FillRect(dc,&rect,badge->surface());
                SelectObject(dc,brush);SelectObject(dc,GetStockObject(NULL_PEN));
                int radius=MulDiv(14,GetDpiForWindow(window),96);
                RoundRect(dc,0,0,rect.right,rect.bottom,radius,radius);
                wchar_t title[32]{};GetWindowTextW(item->hwndItem,title,32);
                if(badge->font)SelectObject(dc,badge->font);
                SetTextColor(dc,text);SetBkMode(dc,TRANSPARENT);
                DrawTextW(dc,title,-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
                RestoreDC(dc,saved);DeleteObject(brush);
                return TRUE;
            }
        }
        return DefWindowProcW(window,message,wp,lp);
    }
    void layout(int dpi){
        RECT r{};GetClientRect(panel,&r);
        const int radius=MulDiv(22,dpi,96),g=std::max(3,MulDiv(4,dpi,96));
        HRGN edges=CreateRoundRectRgn(0,0,r.right+1,r.bottom+1,radius,radius);
        if(edges&&!SetWindowRgn(panel,edges,TRUE))DeleteObject(edges);
        auto face=CreateFontW(-MulDiv(13,dpi,96),0,0,0,FW_MEDIUM,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        constexpr int stops[]={0,35,60,80,100};
        for(int i=0;i<4;i++){
            const auto child=i?GetDlgItem(panel,i):legend;
            int x=r.right*stops[i]/100;
            MoveWindow(child,x,g,r.right*stops[i+1]/100-x-g,r.bottom-2*g,TRUE);
            if(face)SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(face),TRUE);
        }
        if(face){if(font)DeleteObject(font);font=face;}
    }
    bool open(HWND owner){
        auto h=GetModuleHandleW(nullptr);
        const wchar_t* name=L"PulseRecordingStatus";
        WNDCLASSW cls{};cls.hInstance=h;cls.lpfnWndProc=proc;cls.lpszClassName=name;
        cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        if(!RegisterClassW(&cls)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        MONITORINFO area{sizeof(MONITORINFO)};
        if(!GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&area))return false;
        auto& rc=area.rcWork;
        HIGHCONTRASTW hc{};hc.cbSize=sizeof(hc);
        contrast=SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0)&&(hc.dwFlags&HCF_HIGHCONTRASTON);
        int dpi=GetDpiForWindow(owner);
        auto width=std::min(rc.right-rc.left-8,LONG(MulDiv(460,dpi,96)));
        int hgt=MulDiv(42,dpi,96);
        panel=CreateWindowExW(WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,name,L"Airkeep",
                WS_POPUP|WS_CLIPCHILDREN,rc.right-width-6,rc.top+6,width,hgt,nullptr,nullptr,h,nullptr);
        if(!panel||width<MulDiv(352,dpi,96)||hgt<24)return false;
        SetWindowLongPtrW(panel,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        auto child=[&](PCWSTR type,PCWSTR label,INT_PTR id){
            return CreateWindowExW(0,type,label,WS_CHILD|WS_VISIBLE|(id?BS_OWNERDRAW:(WS_DISABLED|SS_CENTERIMAGE|SS_CENTER)),
                0,0,1,1,panel,reinterpret_cast<HMENU>(id),h,nullptr);
        };
        legend=child(L"STATIC",L"● Airkeep",0);
        pause=child(L"BUTTON",L"",1);
        auto finish=child(L"BUTTON",ru?L"Готово":L"Finish",2);
        auto discard=child(L"BUTTON",ru?L"Отмена":L"Cancel",3);
        if(!legend||!pause||!finish||!discard)return false;
        layout(dpi);update();
#ifdef PULSE_UI_FIXTURE
        return IsWindow(panel); // Exercise the real controls without covering the test desktop.
#else
        ShowWindow(panel,SW_SHOWNOACTIVATE);
        return IsWindowVisible(panel);
#endif
    }
    void update(){
        const auto text=state->pause?L"Ⅱ Airkeep  ":state->focused?L"● Airkeep  ":(ru?L"Жду окно  ":L"Waiting  ");
        auto label=wstring(text)+std::to_wstring(state->count.load())+L"/20";
        SetWindowTextW(legend,label.c_str());
        SetWindowTextW(pause,state->pause?(ru?L"Продолжить":L"Resume"):(ru?L"Пауза":L"Pause"));
        InvalidateRect(pause,nullptr,TRUE);
    }
    ~Badge(){
        if(panel){SetWindowLongPtrW(panel,GWLP_USERDATA,0);DestroyWindow(panel);}
        if(font)DeleteObject(font);
    }
};
} // namespace
static Tape capture(const Request& req,const std::shared_ptr<Recording>& state,const App* selected){
    Exclusive use;
    if(!use.acquired)return {"busy",{}};
    LocalCom apt;
    if(FAILED(apt.code)||!req.write||!state||state->cancel)return {};
    string status;
    auto app=bindWindow(req,[&]{return !state->cancel;},status,false);
    if(!app)return {status,{}};
    if(selected&&(selected->window!=app->window||!sameWindow(*selected)))return {"window",{}};
    auto uia=client();
    ComPtr<IUIAutomationElement> root;
    if(!uia||FAILED(uia->ElementFromHandle(app->window,&root))||!root)return {};
    auto events=Microsoft::WRL::Make<InvokeHandler>();
    auto context=std::make_shared<Capture>();events->scope=context;
    context->app=*app;context->state=state;context->discover=selected!=nullptr;
    for(size_t i=0;i<req.actions.size();++i){
        auto& action=req.actions[i];
        if(action.op=="click"&&action.type==UIA_ButtonControlTypeId&&idValid(chars(action.selector)))
            context->buttons.emplace_back(i,action.selector);
    }
    if(!selected&&context->buttons.empty())return {"noButtons",{}};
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
        bool focused=foreground()==app->window&&!IsIconic(app->window);
        if(paused!=state->pause||shown!=state->count||focused!=state->focused){
            state->focused=focused;
            if(paused!=state->pause||!focused){std::lock_guard lock(context->guard);context->last=0;}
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
Tape record(const Request& req,const std::shared_ptr<Recording>& state){
    return capture(req,state,nullptr);
}
Tape learn(const App& chosen,bool ru,const std::shared_ptr<Recording>& state){
    Request req;
    req.target=chosen.path;req.windowClass=chosen.windowClass;req.ru=ru;req.write=true;
    return capture(req,state,&chosen);
}
} // namespace pulse::interactive
