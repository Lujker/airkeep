// Optional, entirely synthetic, offscreen WebView replay. See air-cost.cmd.
// These are timings to layout, not presentation timestamps.
const auto readyMs=GetTickCount64()-bootAt;
const auto fixtureReadyAt=elapsedBoot();
assert(listenerAt<=postedAt&&postedAt<=fixtureReadyAt);
assert(environmentAt>0&&environmentAt<=controllerAt&&controllerAt<=attachAt&&attachAt<=listenerAt&&listenerAt<=fixtureReadyAt);
using Watch=std::chrono::steady_clock;
auto elapsed=[](auto mark){return std::chrono::duration<double,std::milli>(Watch::now()-mark).count();};
// Avoid waking every 8 ms just to wait for the next low-frequency sample.
// Keep pumping the owning STA while sleeping through quiet intervals.
auto untilMs=[&](auto start,double deadline){
    while(elapsed(start)<deadline){
        MSG m;
        if(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
            TranslateMessage(&m);DispatchMessageW(&m);
        }else{
            const auto remaining=DWORD(std::clamp(deadline-elapsed(start),1.,500.));
            const auto wake=MsgWaitForMultipleObjectsEx(0,nullptr,remaining,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            assert(wake!=WAIT_FAILED);
        }
    }
};
auto waitMs=[&](int n){
    auto start=Watch::now();
    if(steadyCost)untilMs(start,double(n));
    else assert(pump([&]{return elapsed(start)>=n;}));
};
listenForLayout();
pulse::PulseCosts local;
PDH_HQUERY query{};
PDH_HCOUNTER gpu{};
pulse::engine_time::Probe meter;
if(nativeMeter){
    if(!meter.start()){
        std::cerr<<"Native GPU counter unavailable. Choose the PDH series instead.\n";return 2;
    }
}else if(!PdhOpenQueryW(nullptr,0,&query)){
    PdhAddEnglishCounterW(query,L"\\GPU Engine(*)\\Utilization Percentage",0,&gpu);
    PdhCollectQueryData(query);
}
auto air_sample=[&]{
    local.web=desk::meter::webProcesses(surface.web.Get());
    assert(desk::meter::available&&!local.web.empty());
    local.begin(GetCurrentProcessId(),0,GetTickCount64(),GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
    assert(pulse::resident(nullptr,&local).has_value()&&local.good);
    double cpu=0,bytes=0,residentSum=0;
    bool partial=false;
    for(const auto& part:local.parts)if(part.count){
        cpu+=std::max(0.,part.cpu);bytes+=part.privateBytes;residentSum+=part.working;
        partial|=part.partial;
    }
    J value={{"cpu",cpu},{"private",bytes/1048576.},{"working",residentSum/1048576.},{"partial",partial}};
    // Separate browser residency from the C++ fixture. This is committed
    // memory in the test group, with no Windows service or live collectors.
    value["hostMiB"]=local.parts[pulse::PulseCosts::MonitorApp].privateBytes/1048576.;
    value["webMiB"]=local.parts[pulse::PulseCosts::Web].privateBytes/1048576.;
    double peak=-1.;
    std::map<std::wstring,double> engines;
    auto account=[&](const wchar_t* name,double percentage){
        if(!name||wcsncmp(name,L"pid_",4)!=0)return;
        wchar_t* end=nullptr;
        auto pid=wcstoul(name+4,&end,10);
        if(!end||!pid||(pid!=GetCurrentProcessId()&&std::find(local.web.begin(),local.web.end(),pid)==local.web.end()))return;
        peak=std::max(peak,engines[end]+=percentage);
    };
    if(nativeMeter){
        assert(meter.read([&](const auto& id,double v){account(id.c_str(),v);}));
    }else{
        if(!gpu||PdhCollectQueryData(query))return value;
        DWORD size{},count{};
        if(PdhGetFormattedCounterArrayW(gpu,PDH_FMT_DOUBLE,&size,&count,nullptr)!=PDH_MORE_DATA||!size||size>16000000)return value;
        std::vector<BYTE> mem(size);
        auto cells=reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(mem.data());
        if(PdhGetFormattedCounterArrayW(gpu,PDH_FMT_DOUBLE,&size,&count,cells))return value;
        for(DWORD i=0;i<count;++i)if(cells[i].FmtValue.CStatus<=1)
            account(cells[i].szName,cells[i].FmtValue.doubleValue);
    }
    if(peak>=0)value["gpu"]=peak;
    return value;
};
std::vector<uint32_t> input(3*benchMode);
std::vector<uint64_t> output(benchMode);
J times=J::array(),nativeMs=J::array(),air_scroll=J::array(),working=J::array();
int sent=0;
surface.view=1;
J wireBytes=J::array(),encodeMs=J::array();
uint64_t check=0;
auto pushFrame=[&]{
    for(int n=0;n<benchMode;n++){
        input[n*3]=(n*1009+sent*691)%1000;
        input[n*3+1]=20+(n*197+sent*23)%1000;
        input[n*3+2]=n+100;
    }
    auto now=Watch::now();
    uint64_t sum=0;
    constexpr int loops=12;
    for(int i=0;i<loops;i++)sum=rank_samples(input.data(),output.data(),benchMode);
    nativeMs.push_back(elapsed(now)/loops);
    assert(std::is_sorted(output.begin(),output.end()));
    check^=sum;
    now=Watch::now();
    J air_data={{"total",16},{"memory",11},{"cpu",25},{"up",0.1},{"down",3},
        {"disk",0},{"gpu",0},{"icons",J::object()},{"iconDelta",sent>0}};
    J air_rows=J::array();
    dashboard::ProcessRows stream;
    dashboard::ProcessTable packed(compactFrame?benchMode:0,&stream);
    if(!compactFrame)air_rows.get_ref<J::array_t&>().reserve(benchMode);
    for(auto rank:output){
        check=check*31+rank;
        auto pid=uint32_t(rank);
        auto name="Worker"+std::to_string(pid%100);
        auto exe=name+".exe";
        if(compactFrame){
            const auto programIndex=packed.program(exe,name,"C:\\Demo\\"+exe);
            packed.add("p"+std::to_string(pid),pid,programIndex,int((rank>>32)&65535),(rank>>48)*0.01);
        }else{
            air_rows.push_back({{"pid",pid},{"exe",exe},{"name",name},{"path","C:\\Demo\\"+exe},
                {"id","p"+std::to_string(pid)},{"cpu",(rank>>48)*0.01},{"mem",int((rank>>32)&65535)}});
        }
    }
    if(compactFrame)packed.finish(air_data);
    else air_data["rows"]=std::move(air_rows);
    auto packet=desk::DashboardFrame::encode(std::move(air_data),1,surface.frameGeneration,false,&stream);
    encodeMs.push_back(elapsed(now));
    wireBytes.push_back(packet.message.size()*sizeof(wchar_t));
    assert(surface.deliver(std::move(packet)));
    waitForLayout(++sent);
    return elapsed(now);
};
auto firstLayout=pushFrame();
waitMs(350);
air_sample();waitMs(1000);
auto idle=air_sample();
// An intensive scroll trace and a normal 2 s monitoring trace answer
// different questions. Keep the data, ordering, frame count and checksums
// identical. No scroll, script injection or refresh loop in the latter.
const auto activeAt=Watch::now();
int lateFrames=0;
for(int n=0;n<12;n++){
    times.push_back(pushFrame());
    if(steadyCost){
        const double deadline=(n+1)*2000.;
        if(elapsed(activeAt)>deadline)++lateFrames;
        untilMs(activeAt,deadline);
        if(n%4==3)working.push_back(air_sample());
        continue;
    }
    auto pageMs=evaluate(LR"((()=>{
        const list=document.querySelector('.list')
        if(!list||list.scrollHeight<=list.clientHeight)return -1
        const start=performance.now()
        list.scrollTop=list.scrollHeight*((measuredFrame*17)%90)/100
        list.dispatchEvent(new Event('scroll'))
        void document.body.offsetHeight
        return performance.now()-start
    })())");
    assert(pageMs.is_number()&&pageMs.get<double>()>=0);
    air_scroll.push_back(pageMs);waitMs(110);
    if(n%4==3)working.push_back(air_sample());
}
const double activeMs=elapsed(activeAt);
surface.message(surface.window,WM_SHOWWINDOW,FALSE,0);
waitMs(800);air_sample();waitMs(steadyCost?6000:1200);
auto air_tray=air_sample();
surface.message(surface.window,WM_SHOWWINDOW,TRUE,0);
auto restore=pushFrame();
assert(evaluate(L"qaErrors.length===0&&document.querySelector('[data-row]')!=null")==true);
if(query)PdhCloseQuery(query);
J air_report={{"meter",nativeMeter?"perflib":"pdh"},{"parent",J::array({windowWidth,windowHeight})},
          {"initPosted",postedAt},{"awaitRender",fixtureReadyAt-postedAt},
          {"startMs",{{"environment",environmentAt},{"controller",controllerAt-environmentAt},
                      {"attach",attachAt-controllerAt},{"document",listenerAt-attachAt},
                      {"fixture",fixtureReadyAt-listenerAt},{"total",fixtureReadyAt}}},
          {"format",compactFrame?1:0},{"intervalMs",steadyCost?2000:0},{"activeMs",activeMs},{"late",lateFrames},
          {"bytes",wireBytes},{"encode",encodeMs},{"ready",readyMs},{"first",firstLayout},{"frames",times},{"rank",nativeMs},{"scroll",air_scroll},
          {"idle",idle},{"active",working},{"tray",air_tray},{"restore",restore},{"checksum",check}};
std::cout<<"AIR "<<air_report.dump()<<std::endl;
surface.controller->Close();surface.web.Reset();surface.controller.Reset();
DestroyWindow(surface.window);surface.window=nullptr;
return 0;
