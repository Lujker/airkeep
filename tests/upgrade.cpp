// Compile this fixture against each version's own pulse.cpp. A new volatile
// HKCU is installed before its globals are initialized. Never call WinMain,
// inspect the installed service, open a monitor or run a rule or distribution.
#define PULSE_TEST
#ifdef NDEBUG
#error This test requires assertions.
#endif
#include <cassert>
#include <iostream>
#include "notifications.hpp"
#include "metrics.hpp"
#include "capsules.hpp"
#include "preferences.hpp"
#include "telemetry.hpp"
#include <objbase.h>
#include <shlobj.h>

namespace upgrade {
using dashboard::J;
constexpr auto guest=L"FictionalLab";
constexpr std::array flags={L"Metrics",L"Order",L"Preview",L"Overview",L"Hover0",L"Hover1",L"Hover2",
    L"Hover3",L"Hover4",L"Hover5",L"Hover6",L"Russian",L"Compact",L"HideFullscreen",L"HoverDelay",
    L"PersistentAdmin.v1",L"AdminScope.v1",L"DeskPinned",L"InventoryInterval",L"AgentAccess.v1"};
constexpr std::array strings={L"Desktop.v1",L"Rules.v1",L"Sequence.v1",L"CanvasStudio.v1",L"Runtime/FictionalLab",
    L"Hold/FictionalLab",L"StopBarrier/FictionalLab",L"Runtime/OtherLab",L"Environment.v1",L"NativeStartup.v1"};
struct Isolated {
    HKEY root{};
    std::wstring path;
    J request;
    Isolated(){
        if(!GetEnvironmentVariableW(L"PULSE_VALIDATE",nullptr,0)||IsUserAnAdmin())ExitProcess(8);
        std::string line;
        if(!std::getline(std::cin,line)||line.size()>524288)ExitProcess(7);
        request=J::parse(line,nullptr,false);
        if(!request.is_object())ExitProcess(6);
        GUID id{};wchar_t name[60]{};
        assert(SUCCEEDED(CoCreateGuid(&id))&&StringFromGUID2(id,name,60));
        path=L"Software\\PulseUpgradeLab-"+std::wstring(name);
        DWORD created{};
        assert(!RegCreateKeyExW(HKEY_CURRENT_USER,path.c_str(),0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&root,&created));
        assert(created==REG_CREATED_NEW_KEY&&!RegOverridePredefKey(HKEY_CURRENT_USER,root));
        HKEY key{};
        assert(!RegCreateKeyExW(root,pulse::key,0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&key,nullptr));
        RegCloseKey(key);
        if(!request.contains("profile"))return;
        auto& values=request.at("profile");
        for(auto keyName:flags)pulse::remember(keyName,values.at(dashboard::utf(keyName)).get<DWORD>());
        for(auto keyName:strings)pulse::storeText(keyName,dashboard::wide(values.at(dashboard::utf(keyName)).get<std::string>()));
    }
    ~Isolated(){
        assert(!RegOverridePredefKey(HKEY_CURRENT_USER,nullptr));
        assert(!RegDeleteTreeW(root,nullptr));
        RegCloseKey(root);
        assert(!RegDeleteKeyW(HKEY_CURRENT_USER,path.c_str()));
    }
} lab;
J snapshot(){
    J out=J::object();
    for(auto k:flags)out[dashboard::utf(k)]=pulse::setting(k,0xFFFFFFFF);
    for(auto k:strings)out[dashboard::utf(k)]=dashboard::utf(pulse::stored(k));
    return out;
}
}
#include "pulse.cpp"

namespace upgrade {
void seed(){
    pulse::Preferences layout;
    layout.mask=45;layout.preview=false;
    layout.order={2,4,0,3,5,1,6};
    layout.buttons={pulse::Resources,pulse::Machines,pulse::Refresh};
    for(int i=0;i<7;i++){
        auto& tile=layout.details[i];
        tile.group=i%4;tile.enabled=i!=4;tile.expanded=i%2==0;
        tile.blocks={(i+2)%7,(i+4)%7};
        tile.buttons={pulse::Resources,pulse::Startup,pulse::Machines};
    }
    layout.save();
    pulse::remember(L"Russian",lab.request.at("lang").get<DWORD>());
    pulse::remember(L"Compact",1);pulse::remember(L"HideFullscreen",0);
    pulse::remember(L"HoverDelay",2);pulse::remember(L"DeskPinned",1);
    pulse::remember(L"InventoryInterval",2);pulse::remember(L"AgentAccess.v1",0);
    pulse::remember(desk::admin::preference,1);pulse::remember(desk::admin::scopeKey,13);
    pulse::Policy policy;
    policy.name=guest;policy.login=policy.keep=policy.recover=true;policy.delay=23;
    for(int i=0;i<11;i++){
        auto unit=dashboard::service(J{{"unit",std::string(i%3?"system/demo":"user/demo")+std::to_string(i)+(i%3?".service":".timer")}});
        assert(unit.size()==1);unit[0].optional=i>7;policy.services.push_back(unit[0]);
    }
    assert(policy.save());pulse::blockGuest(guest,true);
    policy.name=L"OtherLab";policy.login=policy.keep=policy.recover=false;policy.delay=0;policy.services.clear();
    assert(policy.save());
    J event={{"name","Fixture"},{"machine","FictionalLab"},{"t",2},{"c",3},{"a",1},{"next",-1},
        {"on",true},{"limit",88},{"script",0},{"unit","user/example.timer"}};
    assert(dashboard::validRule(event));
    pulse::storeText(dashboard::ruleKey,dashboard::dump(J::array({event})));
    auto steps=J::array({desk::flow::migration("distro","FictionalLab","FictionalLab",""),
        desk::flow::migration("unit","user/example.timer","FictionalLab","")});
    for(auto& step:steps)assert(desk::flow::valid(step));
    pulse::storeText(desk::flow::seqKey,dashboard::dump(steps));
    pulse::storeText(desk::studio::storage,dashboard::dump(lab.request.at("board")));
    pulse::storeText(L"Desktop.v1",dashboard::dump(lab.request.at("prefs")));
    auto modes=desk::modes::defaults();
    modes["active"]=1;modes["previous"]=3;modes["rev"]=8;
    modes["profiles"][1]["name"]="Studio Lab";
    modes["profiles"][1]["skip"]=J::array({desk::modes::entry("q",steps.at(1))});
    modes["profiles"][3]["trigger"]="clock";modes["profiles"][3]["value"]="16:42";
    modes["protected"]=J::array({desk::modes::mid(guest)});
    assert(desk::modes::valid(modes));
    pulse::storeText(desk::modes::storage,dashboard::dump(modes));
    auto parked=J::array({J{{"id","Startup/Editor.lnk"},{"original",{{"name","Editor.lnk"},
        {"link",true},{"path","C:\\Lab\\Editor.exe"},{"raw",std::string(64,'a')}}}}});
    assert(desk::flow::saveParked(parked));
}
void verify(){
    auto& input=lab.request.at("profile");
    assert(snapshot()==input);
    assert(desk::rules.size()==1&&dashboard::validRule(desk::rules.at(0)));
    assert(desk::flow::steps.size()==2);
    assert(desk::modes::valid(desk::modes::data)&&desk::modes::data.at("active")==1);
    assert(desk::modes::data==J::parse(input.at("Environment.v1").get<std::string>()));
    assert(desk::modes::data["profiles"][1]["skip"][0]==desk::modes::entry("q",desk::flow::steps.at(1)));
    assert(desk::flow::parked.size()==1&&desk::flow::parked.at(0).at("id")=="Startup/Editor.lnk");
    for(auto& step:desk::flow::steps)assert(desk::flow::valid(step));
    assert(desk::studio::layout()==J::parse(input.at("CanvasStudio.v1").get<std::string>()));
    auto a=pulse::Policy::read(guest),b=pulse::Policy::read(L"OtherLab");
    assert(a.login&&a.recover&&a.keep&&a.delay==23&&a.services.size()==11);
    assert(!b.active()&&b.services.empty()&&b.delay==0);
    assert(pulse::guestBlocked(guest)&&pulse::stored(L"Hold/FictionalLab")==L"manual");
    assert(!pulse::guestBlocked(L"OtherLab"));
    assert(a.save()&&b.save());
    pulse::Preferences layout;layout.read(true,true);
    assert(layout.mask==45&&!layout.preview&&layout.order[1]==4&&layout.details[2].expanded);
    layout.save();
    namespace admin=desk::admin::persistent;
    auto on=pulse::setting(desk::admin::preference,0);
    auto mask=pulse::setting(desk::admin::scopeKey,0);
    assert(on==1&&mask==13);
    admin::State model{};
    model.installed=model.owned=model.automatic=model.running=true;model.pid=1;model.granted=13;
    assert(!admin::bound(model,on==1,mask)); // Previous client hash cannot authorize this build.
    model.compatible=true;assert(admin::bound(model,on==1,mask));
    model.owned=false;assert(!admin::bound(model,on==1,mask));
    assert(snapshot()==input);
    // Apply an explicit, inert preference update using the real host pathway.
    if(lab.request.contains("prefs")){
        desk::primary.ready=true;desk::primary.view=4;
        const auto& value=lab.request.at("prefs");
        desk::primary.dispatch({{"cmd","view"},{"page",4},{"interval",value.at("interval")},{"freeze",false},
            {"pace",value.value("pace",0)},{"prefs",value}});
        auto expected=input;expected["Desktop.v1"]=dashboard::utf(dashboard::dump(value));
        assert(snapshot()==expected);
    }
}
}
int main(){
    if(upgrade::lab.request.contains("profile"))upgrade::verify();
    else if(upgrade::lab.request.contains("prefs"))upgrade::seed();
    else{
        assert(desk::rules.empty()&&desk::flow::steps.empty()&&desk::studio::layout().empty());
        assert(!pulse::guestBlocked(upgrade::guest)&&!pulse::setting(desk::admin::preference,0));
    }
    std::cout<<upgrade::J{{"version",PULSE_VERSION},{"profile",upgrade::snapshot()}}.dump()<<std::endl;
}
