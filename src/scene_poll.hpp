// Called once per scheduling tick. Never touch files or enumerate process
// handles on the UI thread, share identical sensors, discard overdue scans.
namespace signals {
scene::Reading observe(const J& d,const Sample& metrics){
    auto kind=d.at("kind").get<string>();auto subject=wide(d.at("subject"));int limit=d.at("value");
    if(kind=="file")return scene::fileStamp(subject);
    if(kind=="removable")return scene::removable();
    if(kind=="foreground"||kind=="fullscreen"||kind=="game")return scene::foreground(subject,kind!="foreground");
    if(kind=="exit")return appRunning(subject);
    if(kind=="cpu"&&metrics.cpu>=0)return metrics.cpu>=limit;
    if(kind=="free"&&metrics.memory>=0)return metrics.available<ULONGLONG(limit)*1048576;
    if(kind=="online")return flow::threshold("net",0,0,0);
    SYSTEM_POWER_STATUS p{};
    if(GetSystemPowerStatus(&p)){
        if(kind=="battery"&&p.BatteryLifePercent<=100)return p.BatteryLifePercent<=limit;
        if(kind=="ac"&&p.ACLineStatus<=1)return p.ACLineStatus==1;
        if(kind=="batteryPower"&&p.ACLineStatus<=1)return p.ACLineStatus==0;
    }
    return {};
}
struct Batch {ULONGLONG at=0;std::map<string,scene::Reading> values;};
std::future<Batch> task;
Batch collect(ULONGLONG now){
    if(done(task)){
        try{auto result=task.get();if(now>=result.at&&now-result.at<=10000)return result;}catch(...){}
    }
    return {};
}
void start(std::map<string,J> requests,ULONGLONG now){
    if(!requests.empty()&&!task.valid())task=std::async(std::launch::async,[list=std::move(requests),now,metrics=sample]{
        Batch out;out.at=now;
        for(auto& [id,watcher]:list)try{out.values[id]=observe(watcher,metrics);}catch(...){out.values[id]=std::nullopt;}
        return out;
    });
}
bool fired(Event& state,ULONGLONG now,const J& desc,const Batch& data,std::map<string,J>& requests){
    auto id=desc.dump();
    requests.try_emplace(id,desc);
    auto hit=data.values.find(id);if(hit==data.values.end())return false;
    bool edge=state.watchEdge.transition(desc.at("kind"),hit->second,data.at);
    if(!edge||now<state.cooldown)return false;
    state.cooldown=now+60000;return true;
}
}
