// Both dashboard and desktop inbox use the same WebView user-data folder.
// Measure the environment once, including when the flyout is the only view.
// No unrelated app windows or other WebView hosts belong to this budget.
namespace fly {extern Surface pane;}
namespace meter {
PulseCosts costs;
ULONGLONG nextWeb{};
ULONGLONG readAt{};
std::chrono::steady_clock::time_point start;
unsigned long long scans{};
DWORD duration{};
HWND host{},mailHost{};
DWORD controllerGeneration{};
bool usingMail{},hasDocument{};
bool available=false;
std::vector<DWORD> webProcesses(ICoreWebView2* viewPtr){
    std::vector<DWORD> ids;
    ComPtr<ICoreWebView2_2> browser;
    ComPtr<ICoreWebView2Environment> env;
    ComPtr<ICoreWebView2Environment8> provider;
    ComPtr<ICoreWebView2ProcessInfoCollection> list;
    UINT count{};
    available=false;
    if(!viewPtr||FAILED(viewPtr->QueryInterface(IID_PPV_ARGS(&browser)))||
       FAILED(browser->get_Environment(&env))||!env||FAILED(env.As(&provider))||
       FAILED(provider->GetProcessInfos(&list))||!list||
       FAILED(list->get_Count(&count))||count>256)return ids;
    for(UINT i=0;i<count;++i){
        ComPtr<ICoreWebView2ProcessInfo> item;
        INT32 id{};
        if(SUCCEEDED(list->GetValueAtIndex(i,&item))&&item&&SUCCEEDED(item->get_ProcessId(&id))&&id>0)
            ids.push_back(DWORD(id));
    }
    available=ids.size()==count;
    std::sort(ids.begin(),ids.end());
    ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
    return ids;
}
}
PulseCosts* beginMeter(){
    meter::start=std::chrono::steady_clock::now();
    auto& cost=meter::costs;
    auto now=GetTickCount64();
    const bool mailOnly=!primary.web&&fly::pane.web;
    auto* owner=mailOnly?fly::pane.web.Get():primary.web.Get();
    meter::hasDocument=owner!=nullptr;
    if(meter::host!=primary.window||meter::mailHost!=fly::pane.window||
        meter::controllerGeneration!=primary.incarnation||meter::usingMail!=mailOnly){
        meter::host=primary.window;meter::mailHost=fly::pane.window;meter::nextWeb=0;
        meter::controllerGeneration=primary.incarnation;meter::usingMail=mailOnly;
        cadence.previous=-1;
    }
    if(!owner){
        cost.web.clear();meter::nextWeb=0;meter::available=false;
    }else if(now>=meter::nextWeb){
        cost.web=meter::webProcesses(owner);
        meter::nextWeb=now+((primary.visible()&&view==9)||fly::pane.window?4000:20000);
    }
    auto& service=admin::persistent::state;
    cost.begin(GetCurrentProcessId(),service.owned&&service.running?service.pid:0,now,GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
    return &cost;
}
void finishMeter(){
    const auto now=GetTickCount64();
    ++meter::scans;meter::readAt=now;
    auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-meter::start);
    meter::duration=DWORD(std::clamp<int64_t>(us.count(),0,60000000));
}

namespace diagnosis {
// Parts and their total must represent exactly the same base reading, even
// when a manual refresh lands between two diagnostic samples.
std::array<PulseCosts::Part,PulseCosts::Count> capturedParts{};
ULONGLONG capturedAt{};
bool capturedWeb{},capturedService{},capturedInstalled{},capturedTrusted{},capturedLegacy{};
void capture(ULONGLONG now){
    const auto& cost=meter::costs;
    const auto& service=admin::persistent::state;
    const bool live=meter::readAt&&now>=meter::readAt&&now-meter::readAt<=gap;
    Point item;
    item.t=now;
    if(live){
        item.ram=sample.memory;item.cpu=sample.cpu;
        if(sample.total)item.free=int(sample.available/1048576);
        if(sample.vm)item.vm=int(*sample.vm/1048576);
        item.cost=int(meter::duration);
        PERFORMANCE_INFORMATION pi{};
        if(GetPerformanceInfo(&pi,sizeof(pi))&&pi.CommitLimit)
            item.commit=std::clamp(int(100.*pi.CommitTotal/pi.CommitLimit),0,100);
    }
    Number privateSum{},workingSum{};
    double cpuSum{};
    bool cold=false,missing=!live||!cost.good||!cost.parts[PulseCosts::MonitorApp].count||
        (service.owned&&service.running&&!cost.parts[PulseCosts::Service].count)||
        (meter::hasDocument&&(!meter::available||!cost.parts[PulseCosts::Web].count))||
        size_t(cost.parts[PulseCosts::Web].count)!=cost.web.size();
    for(auto& part:cost.parts)if(part.count){
        privateSum+=part.privateBytes;workingSum+=part.working;
        if(part.cpu<0||part.partial)cold=true;
        else cpuSum+=part.cpu;
    }
    if(!missing){
        item.pulse=int((privateSum+524288)/1048576);
        if(!cold)item.appCpu=int(std::round(std::min(100.,cpuSum)*100.));
    }
    cadence.sampleCost(primary.visible(),(primary.ready||primary.idle.parked)&&!primary.freeze&&!trial.active()&&
        modes::selectedMode().at("refresh")==0,item.appCpu,item.pulse,int((workingSum+524288)/1048576));
    capturedAt=live?meter::readAt:0;
    capturedParts=cost.parts;
    capturedWeb=meter::available;capturedLegacy=cost.legacy;
    capturedService=service.owned&&service.running;capturedInstalled=service.installed;capturedTrusted=service.usable();
    trace.append(item);
    comparison.observe(item,&trace);
}
J detailReport(ULONGLONG now){
    const bool live=capturedAt&&now>=capturedAt&&now-capturedAt<=gap&&!trace.rows.empty();
    const auto item=live?trace.rows.back():Point{};
    const bool missing=item.pulse<0,cold=item.appCpu<0;
    J breakdown=J::array();
    for(auto& part:capturedParts){
        const bool ok=live&&part.count>0;
        breakdown.push_back({{"count",ok?part.count:0},{"partial",!ok||part.partial},
            {"cpu",ok&&part.cpu>=0?J(std::round(part.cpu*100.)/100.):J(nullptr)},
            {"ws",ok?J(part.working/1048576.):J(nullptr)},{"private",ok?J(part.privateBytes/1048576.):J(nullptr)}});
    }
    return {{"parts",std::move(breakdown)},{"legacy",capturedLegacy},{"partial",missing},{"cold",cold},
        {"webAvailable",capturedWeb},{"service",capturedService},{"installed",capturedInstalled},
        {"trusted",capturedTrusted},{"ageMs",live?J(now-capturedAt):J(nullptr)},{"readUs",item.cost},
        {"commit",item.commit},{"appCpu",item.appCpu},{"pulse",item.pulse},{"scans",meter::scans},
        {"ready",live&&item.ram>=0},{"blocked",modes::blocked()},{"runningKnown",inventory.known}};
}
}
