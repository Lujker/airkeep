// An opt-in WebView2 replay. No live desktop commands are dispatched by the
// fixture. The app clock is real; only the list payload and workload are fake.
assert(benchMode>=0&&benchMode<=3);
using Clock=std::chrono::steady_clock;
auto since=[](auto mark){return std::chrono::duration<double,std::milli>(Clock::now()-mark).count();};
auto msWait=[&](auto deadline){assert(pump([&]{return Clock::now()>=deadline;}));};
assert(evaluate(LR"((()=>{document.querySelector('[data-a="page:1"]').click();window.framesSeen=0;
 chrome.webview.addEventListener('message',e=>{if(e.data.metrics)++framesSeen});
 window.testInput=document.createElement('input');testInput.value='draft';document.body.appendChild(testInput);
 window.testTicks=0;setInterval(()=>testTicks++,500);return true})())")==true);
auto frame=[](int seq){
    J replayRows=J::array();
    for(int n=0;n<400;n++){
        auto name="Worker"+std::to_string(n%100);
        auto exe=name+".exe";
        replayRows.push_back({{"pid",n+100},{"exe",exe},{"name",name},{"path","C:\\Demo\\"+exe},
            {"id","p"+std::to_string(n+100)+"-"+std::to_string(n<8?seq:1)},
            {"cpu",(n+seq)%8},{"mem",900+(n+seq)%130}});
    }
    return J{{"metrics",{{"view",1},{"total",16},{"memory",11},{"cpu",25},{"up",0.1},{"down",3},
        {"disk",0},{"gpu",0},{"rows",std::move(replayRows)},{"icons",J::object()},{"iconDelta",seq>0}}}};
};
int sent{};
auto deliver=[&]{
    auto start=Clock::now();
    surface.send(frame(sent++));
    auto ack=evaluate(L"document.body.offsetHeight>0&&framesSeen").get<int>();
    if(ack<sent)assert(pump([&]{return evaluate(L"framesSeen").get<int>()==sent;}));
    return since(start);
};
deliver();
msWait(Clock::now()+std::chrono::milliseconds(600));
assert(evaluate(L"!!document.querySelector('[data-row]')")==true);
pulse::PulseCosts local;
auto snapshotCost=[&]{
    local.web=desk::meter::webProcesses(surface.web.Get());
    assert(desk::meter::available&&!local.web.empty());
    local.begin(GetCurrentProcessId(),0,GetTickCount64(),GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
    assert(pulse::resident(nullptr,&local).has_value()&&local.good&&local.parts[pulse::PulseCosts::Web].count);
    double cpu{},priv{},working{};
    bool cold=false;
    for(auto& c:local.parts)if(c.count){
        cpu+=std::max(0.,c.cpu);priv+=c.privateBytes/1048576.;working+=c.working/1048576.;
        cold|=c.partial;
    }
    return J{{"cpu",cpu},{"private",priv},{"working",working},{"partial",cold}};
};
desk::DashboardCadence policy;
policy.select(benchMode,GetTickCount64());
const int step=policy.period(2,GetTickCount64());
std::vector<double> latency;
auto base=Clock::now();
snapshotCost();
J foreground=J::array(),background=J::array();
int missed=0;
for(int sec=0;sec<20;sec++){
    msWait(base+std::chrono::seconds(sec));
    if(sec%step==0){
        auto delay=deliver();
        if(delay>=1000.*step)missed++;
        latency.push_back(delay);
    }
    msWait(base+std::chrono::seconds(sec+1));
    if(sec%2==1)foreground.push_back(snapshotCost());
}
int ticks=evaluate(L"testTicks").get<int>();
surface.message(surface.window,WM_SHOWWINDOW,FALSE,0);
base=Clock::now();
for(int sec=2;sec<=6;sec+=2){
    msWait(base+std::chrono::seconds(sec));
    background.push_back(snapshotCost());
}
auto restoreStart=Clock::now();
surface.message(surface.window,WM_SHOWWINDOW,TRUE,0);
deliver();
double returned=since(restoreStart);
assert(evaluate(L"testInput.value==='draft'&&qaErrors.length===0&&document.querySelector('[data-row]')!=null")==true);
assert(evaluate(L"testTicks").get<int>()>ticks);
assert(evaluate(L"framesSeen").get<int>()==sent);
J result={{"mode",benchMode},{"step",step},{"window",foreground},{"background",background},{"latency",latency},
          {"resume",returned},{"missed",missed},{"frames",sent-2}};
std::cout<<"PACE "<<result.dump()<<std::endl;
surface.controller->Close();surface.web.Reset();surface.controller.Reset();
DestroyWindow(surface.window);surface.window=nullptr;
return 0;
