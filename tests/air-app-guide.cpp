// Optional cross-process trial. Only the sibling test executable is eligible.
// The dashboard stays offscreen and its normal dispatcher is never invoked.
// The test library supplies a foreground signal and filters window discovery
// to the synthetic window class. It is not linked into either shipping binary.
#ifdef PULSE_UI_FIXTURE
#include "../src/desktop_actions.cpp"
namespace pulse::interactive {
    void setTestWindow(HWND hwnd,bool locked){fixtureFocus=hwnd;fixtureLocked=locked;}
    bool hasTestFocus(){return fixtureFocus.load()!=nullptr;}
}
#else
#define PULSE_TEST
#define AIR_APP_GUIDE_TEST
#include "../src/pulse.cpp"
#include <cassert>
#include <iostream>

namespace pulse::interactive {
    void setTestWindow(HWND,bool);
    bool hasTestFocus();
}
template<class Command,class Evaluate,class Pump>
int windowGuideTrial(desk::Surface& surface,Command command,Evaluate evaluate,Pump pump){
    namespace net=desk::connections;
    namespace ui=pulse::interactive;
    using dashboard::J;
    assert(!IsUserAnAdmin()&&!IsWindowVisible(surface.window));
    assert(!desk::primary.ready&&!desk::primary.controller&&!desk::primary.web&&!desk::busy);
    auto binary=std::filesystem::absolute(L"build\\ui-test.exe").wstring();
    auto args=L"\""+binary+L"\" child";
    STARTUPINFOW startup{sizeof(startup)};PROCESS_INFORMATION pi{};
    assert(CreateProcessW(binary.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&pi));
    CloseHandle(pi.hThread);
    HWND child{};
    assert(pump([&]{
        for(auto& app:ui::windows())if(app.pid==pi.dwProcessId&&app.windowClass==L"PulseUserActionFixture"&&
            !_wcsicmp(app.path.c_str(),binary.c_str()))child=app.window;
        return child!=nullptr;
    }));
    assert(IsWindow(child)&&!ui::hasTestFocus());
    auto number=[&](){
        wchar_t value[32]{};
        assert(SendMessageTimeoutW(GetDlgItem(child,104),WM_GETTEXT,std::size(value),
            reinterpret_cast<LPARAM>(value),SMTO_ABORTIFHUNG,2000,nullptr));
        return _wtoi(value);
    };
    assert(number()==19);
    desk::primary.web=surface.web;desk::primary.ready=true;
    desk::primary.controller=surface.controller;
    net::setup::Session session;
    auto request=[&](const char* op)->J{
        J item=command("guide");
        assert(item.at("op")==op);
        if(session.token)assert(item.at("token")==session.token);
        return item;
    };
    auto act=[&](const char* keyName){
        auto text=dashboard::wide("(()=>{const t=guideButton('"+std::string(keyName)+
            "');if(!t||t.disabled)return false;t.click();return true})()");
        if(evaluate(text.c_str())!=true){std::cerr<<"Unavailable: "<<keyName<<std::endl;assert(false);}
    };
    auto post=[&](const char* op){
        auto j=request(op);
        // Only synthetic fixture calls reach beginDesktop. The full host's
        // actual lock policy is covered separately, as is physical pointing.
        if(j.contains("app"))assert(session.windows.at(j.at("app").get<std::string>()).window==child);
        assert(!session.working());
        session.halt=std::make_shared<std::atomic<bool>>(false);
        session.beginDesktop(j,op);
        assert(pump([&]{session.poll();return !session.working();}));
    };
    assert(evaluate(LR"((()=>{
        window.guideRoot=()=>document.querySelector('#actionGuide')?.shadowRoot
        document.querySelector('#studioMount > div').shadowRoot.querySelector('.tools [data-guide="new"]').click()
        return !!guideRoot()
    })())")==true);
    session.handle(request("init"),false);
    act("mode:desktop");post("apps");
    assert(session.windows.size()==1&&session.windows.begin()->second.window==child);
    act("app:0");
    assert(evaluate(LR"((()=>{
        const box=guideRoot().querySelector('[data-field=write]')
        if(!box.checked)box.click()
        return box.checked
    })())")==true);
    act("next");post("scan");
    assert(session.selections.size()==5);
#include "study-roundtrip.cpp"
    for(auto& [controlId,hit]:session.selections)assert(hit.second.selector!="103");
    assert(evaluate(LR"((()=>{
        const list=[...guideRoot().querySelectorAll('[data-list] [data-g^="add:"]')]
        const identify=key=>list.find(x=>x.textContent.endsWith(key)||x.title===key)
        if(list.length!==5||identify('103'))return false
        for(const key of ['101','106','104']){
            const item=identify(key)
            if(!item||item.disabled)return false
            // Adding a step can refresh the control palette.
            guideButton(item.dataset.g).click()
        }
        return guideRoot().querySelectorAll('li[data-index]').length===3
    })())")==true);
    act("check");post("probe");
    assert(evaluate(L"!!guideRoot().querySelector('.proof .good')")==true);
    auto unchanged=[&]{
        return number()==19&&SendMessageW(GetDlgItem(child,106),BM_GETCHECK,0,0)==BST_UNCHECKED;
    };
    assert(unchanged()&&!ui::hasTestFocus());
    act("review");
    assert(evaluate(LR"((()=>{
        const field=k=>guideRoot().querySelector('[data-field="'+k+'"]')
        const fill=(k,v)=>{const el=field(k);el.value=v;el.dispatchEvent(new Event('input',{bubbles:true}))}
        fill('output','total')
        if(field('share').checked)return false
        field('share').click()
        fill('alias','lab')
        fill('tag-2','count')
        return !field('permit-0').checked&&!field('permit-1').checked&&field('permit-2').checked
    })())")==true);
    act("save");
    auto save=request("save");
    auto inputs=save.at("target").at("controls");
    assert(inputs.size()==3&&inputs[0].at("op")=="click"&&inputs[1].at("op")=="check"&&inputs[2].at("op")=="read");
    auto branch=L"Software\\PulseWindowGuideFixture-"+dashboard::wide(net::newId());
    HKEY registry{};DWORD created{};
    assert(!RegCreateKeyExW(HKEY_CURRENT_USER,branch.c_str(),0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&registry,&created));
    assert(created==REG_CREATED_NEW_KEY&&!RegOverridePredefKey(HKEY_CURRENT_USER,registry));
    HKEY userSettings{};
    assert(!RegCreateKeyExW(registry,pulse::key,0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&userSettings,nullptr));
    RegCloseKey(userSettings);
    desk::busy=true;
    try{session.save(save);assert(false);}catch(const desk::Prompt& q){
        assert(q.text.find(binary)!=std::wstring::npos&&net::records().empty());desk::accepted=q.text;
    }
    session.save(save);desk::busy=false;
    assert(net::records().size()==1&&desk::accepted.empty());
    const auto visible=net::catalog(true);
    assert(visible.size()==1&&visible.at(0).at("alias")=="lab");
    assert(visible.at(0).at("controls").size()==1&&visible.at(0).at("controls").at(0).at("tag")=="count");
    assert(evaluate(LR"((()=>{
        if(guideRoot())return false
        document.querySelector('#studioMount > div').shadowRoot.querySelector('[data-a=apply]').click()
        return true
    })())")==true);
    J rule=command("studio").at("rules").back();
    assert(rule.at("on")==false&&rule.at("t")==7&&rule.at("graph").size()==1);
    auto action=rule.at("graph").front();
    auto saved=net::records().at(action.at("connection").get<std::string>());
    assert(action.at("out")=="total"&&action.at("kind")=="desktop"&&net::valid(action)&&net::allowedActions(saved,action));
    for(auto marker:{"PulseUserActionFixture","\"selector\"","Increment","Remember","\"ref\""})
        assert(action.dump().find(marker)==std::string::npos);
    // The local workflow can update this test window. The agent can only
    // propose the approved reading, even if it is given the local click ID.
    remember(desk::agent::accessKey,2);
    J requestData={{"revision",desk::agent::stamp()},{"connection","lab"},
                   {"actions",J::array({"count"})},{"out","total"}};
    const auto check=desk::agent::invoke("pulse_check_interaction",requestData,2);
    assert(check.at("valid")==true&&check.at("changes")==false&&check.at("executed")==false&&check.at("queued")==false);
    auto offered=desk::agent::prepare("pulse_propose_workflow",check.at("draft")).at("value");
    assert(offered.at("on")==false&&offered.at("graph").front().at("actions")==J::array({action.at("actions").back()}));
    requestData["actions"]=J::array({action.at("actions").front()});
    const auto denied=desk::agent::invoke("pulse_check_interaction",requestData,2);
    assert(denied.at("valid")==false&&denied.at("code")=="action_unavailable");
    assert(!RegOverridePredefKey(HKEY_CURRENT_USER,nullptr));
    RegCloseKey(registry);assert(!RegDeleteTreeW(HKEY_CURRENT_USER,branch.c_str()));
    assert(unchanged());
    auto replay=[&]{
        auto until=GetTickCount64()+6000;
        auto future=std::async(std::launch::async,[&]{
            return net::interaction(action,saved,[&]{return GetTickCount64()<until;},[](int,auto&){});
        });
        assert(pump([&]{return future.wait_for(std::chrono::milliseconds(0))==std::future_status::ready;}));
        return future.get();
    };
    ui::setTestWindow(child,true);
    assert(replay().code=="locked"&&unchanged());
    ui::setTestWindow(child,false);
    const auto result=replay();
    assert(result.ok&&result.value==20&&number()==20);
    assert(SendMessageW(GetDlgItem(child,106),BM_GETCHECK,0,0)==BST_CHECKED);
    ui::setTestWindow(nullptr,false);
    PostMessageW(child,WM_CLOSE,0,0);
    assert(WaitForSingleObject(pi.hProcess,4000)==WAIT_OBJECT_0);CloseHandle(pi.hProcess);
    assert(evaluate(L"qaErrors.length")==0);
    desk::primary.ready=false;desk::primary.controller.Reset();desk::primary.web.Reset();
    surface.controller->Close();surface.web.Reset();surface.controller.Reset();
    DestroyWindow(surface.window);surface.window=nullptr;
    std::cout<<"Win32 child + real guide: five safe controls, no probe changes, disabled manual draft, read-only MCP, lock, replay 19 -> 20 and checked."<<std::endl;
    return 0;
}
#include "packaged.cpp"
int main(){return packagedDashboard(-8);}
#endif
