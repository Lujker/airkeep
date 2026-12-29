// UIA tab navigation with a real, local WPF process and test-only focus signals.
#define PULSE_UI_FIXTURE
#include "../src/desktop_actions.cpp"
#include <cassert>
#include <iostream>
using namespace pulse::interactive;
int main(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    STARTUPINFOW startup{sizeof(startup)};PROCESS_INFORMATION pi{};
    wchar_t cmd[]=L"build\\AirTabPeer.exe";
    assert(CreateProcessW(cmd,nullptr,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&pi));
    Unique process{pi.hProcess},thread{pi.hThread};
    fixturePeer=pi.dwProcessId;
    auto until=GetTickCount64()+22000;
    auto alive=[&]{return GetTickCount64()<until;};
    App app;
    for(int i=0;i<80&& !app.window;++i){
        Sleep(75);
        for(auto& child:windows())if(child.pid==fixturePeer&&child.windowClass.starts_with(L"HwndWrapper")){app=child;break;}
    }
    assert(app.window);
    auto contains=[](const Inventory& scan,const string& name){
        for(const auto& row:scan.items)if(row.control.selector==name)return true;
        return false;
    };
    Inventory scan;
    for(int i=0;i<30;++i){
        scan=inspect(app,alive);
        if(contains(scan,"section_orders"))break;
        Sleep(85);
    }
    for(auto& el:scan.items)std::cerr<<el.control.selector<<" "<<el.hint<<std::endl;
    assert(contains(scan,"section_orders")&&contains(scan,"refresh_start")&&!contains(scan,"ignore"));
    {
        Request test{app.path,{{"click","refresh_old","",50000,0,"","Refresh"}},false,false,app.windowClass};
        auto plan=auditWindow(test,alive);
        assert(plan.code=="ok"&&plan.steps.size()==1&&plan.steps[0].status=="suggest"&&plan.steps[0].selector=="refresh_start");
        test.actions[0].type=50002;test.actions[0].op="check";
        assert(auditWindow(test,alive).steps[0].status=="missing");
        test.actions[0]={"click","refresh_start","",50000,0,"","Changed"};
        assert(auditWindow(test,alive).steps[0].status=="protected");
        test.actions[0].match.clear();
        test.actions[0].repairHint="My own task";
        assert(auditWindow(test,alive).steps[0].status=="ready");
        test.actions[0].match="Changed";
        test.actions[0].repaired=true;
        assert(auditWindow(test,alive).steps[0].status=="protected");
        test.actions[0].match="Refresh";
        assert(auditWindow(test,alive).steps[0].status=="ready");
        test.actions[0].selector="ignore";
        assert(auditWindow(test,alive).steps[0].status=="protected");
        test.windowClass+=L"changed";
        assert(auditWindow(test,alive).code!="ok");
        std::cout<<"WPF repair: single exact caption, unavailable role, protected control, renamed caption and replaced window passed"<<std::endl;
    }
    Action orders{"tab","section_orders","",50019,0,"","Orders"};
    auto reject=[&](Action a){assert(visitTab(app,a,alive,alive).code!="ok");};
    auto changed=orders;changed.match="Other";reject(changed);
    reject({"tab","refresh_start","",50019,0,"","Refresh"});
    fixtureLocked=true;reject(orders);fixtureLocked=false;
    assert(visitTab(app,orders,alive,[]{return false;}).code!="ok");
    auto swapped=app;swapped.pid++;
    assert(visitTab(swapped,orders,alive,alive).code!="ok");
    assert(contains(inspect(app,alive),"refresh_start"));
    auto next=visitTab(app,orders,alive,alive);
    assert(next.code=="ok"&&contains(next,"refresh_orders")&&!contains(next,"refresh_start"));
    reject(orders);
    Action history{"tab","section_history","",50019,0,"","History"};
    auto last=visitTab(app,history,alive,alive);
    assert(contains(last,"count_history"));
    fixtureFocus=app.window;
    Request replay{app.path,{orders,{"read","count_orders","",50020}},true,false,app.windowClass};
    auto result=desktop(replay,alive,{});
    assert(result.ok&&result.value==83);
    assert(PostMessageW(app.window,WM_CLOSE,0,0));
    assert(WaitForSingleObject(process.value,4500)==WAIT_OBJECT_0);
    DWORD code=5;
    assert(GetExitCodeProcess(process.value,&code)&&!code);
    assert(visitTab(app,orders,alive,alive).code!="ok");
    std::cout<<"Win32/WPF: selected two UIA tabs, rechecked identity, cancelled, replayed and read. No command clicked."<<std::endl;
}
