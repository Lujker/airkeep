// A profile only filters already approved work. Its single value is the commit boundary.
// Identifiers are local change detectors, never permissions to launch a command.
namespace modes {
using center::require;
constexpr wchar_t storage[]=L"Environment.v1";
string token(const string& kind,const J& identity){
    uint64_t n=14695981039346656037ull;
    for(unsigned char c:identity.dump()){n^=c;n*=1099511628211ull;}
    return kind+std::format("{:016x}",n);
}
string mid(const wstring& m){return token("m",utf(m));}
string uid(const wstring& m,const wstring& id){return token("u",J::array({utf(m),utf(id)}));}
string entry(const string& kind,const J& row){
    if(kind=="q")return token(kind,J::array({row.at("kind"),row.at("machine"),row.at("name"),row.at("args")}));
    if(kind=="a")return token(kind,row.at("path"));
    auto copy=row;copy.erase("on");copy.erase("beforeQueue");
    // Neither position nor visual grouping may reset profile exclusions.
    if(copy.contains("graph")){
        copy.erase("folders");copy.erase("canvasHost");copy.erase("canvasId");copy.erase("flowId");
        auto stripLayout=[](auto& self,J& graph,int depth)->void{
            graph.erase("board");
            if(depth>4)return;
            for(auto& step:graph.at("graph")){
                step.erase("stepId");
                if(step.contains("parts"))for(auto& part:step.at("parts"))
                    if(part.is_object()&&part.contains("graph"))self(self,part,depth+1);
            }
        };
        stripLayout(stripLayout,copy,0);
    }
    return token(kind,copy);
}
J defaults(){
    J profiles=J::array();
    int index=0;
    for(auto name:{"Original","Work","Development","Gaming","Eco","Night"}){
        profiles.push_back({{"name",name},{"skip",J::array()},{"optional",index>=3},
          {"apps",index==3||index==5},{"budget",index==3?3072:index==4?2048:index==1?1024:0},
          {"refresh",index==2?1:index>=3?5:0},{"trigger",""},{"value",""}});
        ++index;
    }
    return {{"version",1},{"rev",0},{"active",0},{"previous",0},{"profiles",profiles},{"hotkeys",false},
        {"protected",J::array()},{"warn",false},{"threshold",85},{"duration",60},{"autoEco",false}};
}
bool integer(const J& v,int low,int high){return v.is_number_integer()&&v>=low&&v<=high;}
bool listed(const J& list,const string& id){return std::find(list.begin(),list.end(),id)!=list.end();}
bool tokens(const J& list){
    if(!list.is_array()||list.size()>512)return false;
    for(auto& val:list){
        if(!val.is_string())return false;
        auto& id=val.get_ref<const string&>();
        if(id.size()!=17||string("muqar").find(id.front())==string::npos||id.find_first_not_of("0123456789abcdef",1)!=string::npos)return false;
    }
    return true;
}
bool valid(const J& cfg){
    try{
        auto& all=cfg.at("profiles");
        if(cfg.at("version")!=1||!integer(cfg.at("rev"),0,2000000000)||!all.is_array()||all.size()<6||all.size()>24||
           !integer(cfg.at("active"),0,int(all.size())-1)||!integer(cfg.at("previous"),0,int(all.size())-1)||
           !cfg.at("hotkeys").is_boolean()||!tokens(cfg.at("protected"))||!cfg.at("warn").is_boolean()||
           !cfg.at("autoEco").is_boolean()||!integer(cfg.at("threshold"),50,99)||!integer(cfg.at("duration"),10,600)||
           (cfg.contains("cooldown")&&!integer(cfg.at("cooldown"),60,3600))||
           all[0]!=defaults()["profiles"][0]||cfg.dump().size()>180000)return false;
        std::set<wstring> names;
        for(auto& p:all){
            string name=p.at("name"),t=p.at("trigger"),v=p.at("value");
            auto lower=wide(name);for(auto& c:lower)c=wchar_t(towlower(c));
            if(!library::validName(name)||!names.insert(lower).second||!tokens(p.at("skip"))||
               !p.at("optional").is_boolean()||!p.at("apps").is_boolean()||
               !integer(p.at("budget"),0,65536)||!integer(p.at("refresh"),0,10))return false;
            if(t=="clock"){
                if(v.size()!=5||v[2]!=':'||v.find_first_not_of("0123456789:")!=string::npos||
                    v.find_last_of(':')!=2||v.find(':')!=2||v.substr(0,2)>"23"||v.substr(3)>"59")return false;
            }else if(t=="app"){
                if(v.size()<5||v.size()>128||!v.ends_with(".exe")||v.find_first_of("\\/:*?\"<>|")!=string::npos||!flow::textOK(v))return false;
            }else if(!t.empty()||!v.empty())return false;
        }
        return true;
    }catch(...){return false;}
}
#include "legacy_bindings.hpp"
wstring rawState=stored(storage);
J initialState(){
    if(!rawState.empty()){
        auto cfg=J::parse(utf(rawState),nullptr,false);
        if(valid(cfg))return cfg;
    }
    return defaults();
}
J data=initialState();
int active(){return data.at("active").get<int>();}
const J& profileAt(int n){return data.at("profiles").at(n);}
const J& selectedMode(){return profileAt(active());}
bool guarded(const string& id){return listed(data.at("protected"),id);}
bool omit(const string& id,bool fallback=false){
    return active()&&!guarded(id)&&(fallback||listed(selectedMode().at("skip"),id));
}
bool necessary(const Policy& p){
    return std::any_of(p.services.begin(),p.services.end(),[&](auto& step){
        return !step.optional||guarded(uid(p.name,step.unit.id()));
    });
}
bool machineEnabled(const Policy& p){return !active()||!omit(mid(p.name))||necessary(p);}
bool enabled(const string& kind,const J& row){
    if(!active())return true;
    auto id=entry(kind,row);
    auto m=wide(row.value("machine",""));
    if(guarded(id))return true;
    if(kind=="r"&&row.value("windows",false))m.clear();
    if(!m.empty()){
        if(guarded(mid(m)))return true;
        if(runtimes.contains(m)&&!machineEnabled(runtimes.at(m).config))return false;
    }
    bool app=kind=="a"||(kind=="q"&&row.at("kind")=="app")||
        (kind=="r"&&(row.at("a")==3||row.at("next")==3));
    return !omit(id,app&&selectedMode().at("apps")==true);
}
int regularRate(int normal){auto r=selectedMode().at("refresh").get<int>();return r?r:normal;}
int refresh(int normal){
    auto now=GetTickCount64();
    return diagnosis::trial.delay(regularRate(cadence.period(normal,now)),now);
}
ULONGLONG blockedSince{};
bool defer(ULONGLONG now){
    int budget=selectedMode().at("budget");
    if(!budget||sample.memory<0||sample.available>=uint64_t(budget)*1048576){blockedSince=0;return false;}
    if(!blockedSince)blockedSince=now;
    return now-blockedSince<120000;
}
int temporary=-1,returnTo=-1;
bool memorySwitch=false;
bool alarm=false,muted=false;
ULONGLONG nextCheck{},snooze{},manualUntil{};
bool manual(ULONGLONG now){return manualUntil>now;}
void holdManual(ULONGLONG now,int minutes){
    if(minutes!=0&&minutes!=15&&minutes!=60&&minutes!=240)throw std::runtime_error("priority");
    manualUntil=minutes?now+60000ull*minutes:0;
}
int adaptiveChoice(bool manualHold,bool temporaryMode,bool trialRunning,int scheduled,int app,bool pressure){
    if(manualHold||trialRunning||temporaryMode)return -1;
    return scheduled>=0?scheduled:app>=0?app:pressure?4:-1;
}
std::set<int> unavailable;
std::set<string> runningApps;
string lastMinute;
wstring title(int i){
    static const wchar_t* ru[]={L"Исходный",L"Работа",L"Разработка",L"Игры",L"Экономия",L"Ночной"};
    if(russian&&i<6)return ru[i];
    return wide(profileAt(i).at("name"));
}
J targets(){
    J choicesList=J::array();
    auto add=[&](string id,string name,string parent,string kind,bool lock,bool opt=false){
        choicesList.push_back({{"id",id},{"name",name},{"parent",parent},{"kind",kind},{"lock",lock},{"optional",opt}});
    };
    for(auto& [m,r]:runtimes)if(available(m)&&r.config.link.empty()){
        auto& p=r.config;
        add(mid(m),utf(m),"","machine",std::any_of(p.services.begin(),p.services.end(),[](auto& step){return !step.optional;}));
        for(auto& step:p.services)add(uid(m,step.unit.id()),utf(step.unit.id()),mid(m),"unit",!step.optional,step.optional);
    }
    for(auto& e:startup)if(e.value("on",false))add(entry("a",e),e.at("path"),"","app",false);
    for(auto& e:flow::steps)if(e.value("on",false)){
        auto m=wide(e.at("machine"));
        add(entry("q",e),e.at("name"),m.empty()?"":mid(m),e.at("kind")=="app"?"queueApp":"queue",false);
    }
    for(auto& r:rules)if(r.value("on",false)){
        auto m=wide(r.at("machine"));
        add(entry("r",r),r.at("name"),r.value("windows",false)||m.empty()?"":mid(m),(r.at("a")==3||r.at("next")==3)?"appRule":"rule",false);
    }
    return choicesList;
}
void publish(){
    if(view==3||view==4||view==8||view==9)send({{"modes",data},{"importedLimits",importedIds(data)},{"targets",targets()},{"unavailable",unavailable}});
}
diagnosis::Signal signal(){
    return {data.at("threshold"),data.at("duration"),data.value("cooldown",900)};
}
J leaders(const std::vector<App>& list,bool cpu){
    J top=J::array();
    for(const auto& row:list){
        if(cpu?row.cpu<=0:!row.ram)continue;
        top.push_back({{"name",utf(row.name)},{"ram",row.ram/1048576},{"cpu",row.cpu<0?J(nullptr):J(std::round(row.cpu*10)/10)},{"count",row.count}});
        if(top.size()==4)break;
    }
    return top;
}
void status(){
    if(!primary.ready)return;
    const auto now=GetTickCount64();
    J s={{"active",active()},{"title",utf(title(active()))},{"alarm",alarm},
        {"memory",sample.memory},{"cpu",sample.cpu},
        {"total",sample.total/1048576},{"free",sample.total?J(sample.available/1048576):J(nullptr)},
        {"vm",sample.vm?J(*sample.vm/1048576):J(nullptr)},{"rev",data.at("rev")},{"returnTo",returnTo},
        {"manualMinutes",manual(now)?(manualUntil-now+59999)/60000:0},{"refresh",selectedMode().at("refresh")},{"temporary",temporary>=0},{"trial",diagnosis::trial.state(now)},
        {"interval",interval},{"regular",regularRate(interval)},{"effective",refresh(interval)}};
    if(view==9&&primary.diagnosticScope!=3){
        if(!primary.diagnosticScope){
            auto ranked=processes.leaders(4,true);
            s["top"]=leaders(ranked[0],false);
            s["cpuTop"]=leaders(ranked[1],true);
        }
        s["details"]=diagnosis::detailReport(now);
        s["analysis"]=diagnosis::trace.report(signal());
        s["findings"]=diagnosis::findings();
        s["series"]=diagnosis::trace.plot();
        s["comparison"]=diagnosis::comparison.state(now);
        s["snooze"]=snooze>now?(snooze-now+999)/1000:0;
    }
    J packet;packet["modeStatus"]=std::move(s);send(packet);
}
void persist(J updated){
    require(!IsUserAnAdmin()&&updated.at("rev")==data.at("rev")&&rawState==stored(storage));
    require(rawState.empty()||valid(J::parse(utf(rawState),nullptr,false)));
    updated["rev"]=data.at("rev").get<int>()+1;
    require(valid(updated));
    auto text=dump(updated);
    storeText(storage,text);require(stored(storage)==text);
    rawState=text;data=std::move(updated);blockedSince=0;
}
bool blocked(bool inFlow=false){return (!inFlow&&flow::running)||flow::work.valid()||center::task.valid()||job.valid()||busyRuntime()||operation.valid()||unitBusy();}
void change(int n,bool automatic=false,bool transient=false,bool inFlow=false){
    require(n>=0&&size_t(n)<data["profiles"].size()&&!blocked(inFlow));
    if(n==active()&&(temporary<0||automatic))return;
    if(transient){
        auto prev=active();
        data["active"]=n;temporary=n;returnTo=prev;
    }else if(automatic&&temporary>=0){
        data["active"]=returnTo;temporary=returnTo=-1;
    }else{
        auto next=data;next["previous"]=temporary>=0?returnTo:active();next["active"]=n;
        persist(next);temporary=returnTo=-1;
    }
    if(!automatic&&!transient)holdManual(GetTickCount64(),60);
    const bool finishingTrial=!transient&&diagnosis::trial.index>=0;
    if(finishingTrial)diagnosis::trial.clear();
    if(!automatic){muted=true;alarm=false;snooze=GetTickCount64()+1000ull*signal().cooldown;}
    blockedSince=0;
    if(!(finishingTrial&&automatic))diagnosis::measure(GetTickCount64());
    recordEvent(L"Airkeep",tr(L"Profile · ",L"Профиль · ")+title(active()));
    publish();status();sync();
}
// Temporary cadence never goes into Desktop.v1. A temporary profile uses
// the existing transient slot so closing Airkeep also restores the saved choice.
bool canStartTrial(const J& j,bool inFlow=false){
    using diagnosis::trial;
    try{
        if(!integer(j.at("minutes"),5,60)||!integer(j.at("pace"),0,10)||
           !integer(j.at("index"),-1,int(data.at("profiles").size())-1)||
           j.at("serial")!=trial.serial||j.at("rev")!=data.at("rev")||j.at("active")!=active())return false;
        int n=j.at("index"),pace=j.at("pace");
        auto probe=trial;
        return probe.begin(GetTickCount64(),j.at("minutes"),pace,n)&&
            (n<0?pace>regularRate(interval):(temporary<0&&n!=active()))&&!blocked(inFlow)&&
            rawState==stored(storage)&&(rawState.empty()||valid(J::parse(utf(rawState),nullptr,false)));
    }catch(...){return false;}
}
wstring describeTrial(const J& j){
    int n=j.at("index"),pace=j.at("pace");
    auto text=n>=0?tr(L"Profile · ",L"Профиль · ")+title(n):
        tr(L"Refresh the dashboard every ",L"Обновлять интерфейс раз в ")+std::to_wstring(pace)+tr(L" s",L" с");
    text+=L" · "+std::to_wstring(j.at("minutes").get<int>())+tr(L" min",L" мин");
    if(n>=0){
        auto& p=profileAt(n);
        text.append(L"\n")+=tr(L"Return to ",L"Вернуться к профилю «")+title(active())+tr(L" at the end of the timer.",L"» в конце проверки.");
        text.append(L"\n")+=tr(L"Exclusions in this profile · ",L"Исключений в профиле · ")+std::to_wstring(p.at("skip").size());
        text.append(L"\n")+=tr(L"The profile can filter future launches. Missed launches will not be replayed.",
            L"Профиль может пропустить будущие запуски. Пропущенные действия не будут выполнены задним числом.");
    }else text.append(L"\n")+=tr(L"Process and overview updates may be less frequent. Monitoring and timers continue.",
        L"Списки процессов и обзор будут обновляться реже. Мониторинг и таймеры продолжат работу.");
    return text+L"\n"+tr(L"Running tasks stay active. No preferences will be saved.",
        L"Запущенные задачи продолжат работу. Настройки не изменятся.");
}
J initialRefresh;
J refreshValues(const J& saved){
    return J::array({saved.value("pace",0),saved.value("interval",2)});
}
void startTrial(const J& j,bool confirmed=false,bool inFlow=false){
    using diagnosis::trial;
    require(canStartTrial(j,inFlow));
    if(!confirmed)require(approve(describeTrial(j)));
    int n=j.at("index");
    auto now=GetTickCount64();
    if(n<0)initialRefresh=refreshValues(load(L"Desktop.v1",J::object()));
    require(trial.begin(now,j.at("minutes"),j.at("pace"),n));
    nextMetrics=nextLinux=0;
    if(n>=0){
        memorySwitch=false;
        try{change(n,false,true,inFlow);}catch(...){trial.clear();throw;}
    }else{
        diagnosis::measure(now);
        recordEvent(L"Airkeep",tr(L"Temporary refresh · ",L"Временный интервал · ")+std::to_wstring(trial.seconds)+tr(L" s",L" с"));
        status();
    }
}
void endTrial(bool automatic){
    using diagnosis::trial;
    if(!trial.active())return;
    if(trial.priority&&!inspector::finishPriority(false))notice(tr(L"Priority changed elsewhere. Check Process tools.",L"Приоритет изменился извне. Проверьте инструменты процессов."));
    if(trial.index>=0&&temporary==trial.index&&returnTo>=0){
        if(blocked()){
            trial.until=GetTickCount64();status();return;
        }
        change(returnTo,true);
    }
    trial.clear();
    nextMetrics=nextLinux=0;
    recordEvent(L"Airkeep",automatic?tr(L"Temporary settings ended",L"Временные настройки сняты"):
        tr(L"Temporary settings canceled",L"Временные настройки отменены"));
    status();
}
void handle(const J& j){
    string op=j.at("op");
    if(op=="read"){publish();status();return;}
    if(op=="later"){alarm=false;snooze=GetTickCount64()+1000ull*signal().cooldown;status();return;}
    if(op=="compare"){diagnosis::measure(GetTickCount64());status();return;}
    if(op=="clearComparison"){diagnosis::comparison.open=false;status();return;}
    if(op=="keepTrial"){
        auto& pendingTrial=diagnosis::trial;
        require(j.at("serial")==pendingTrial.serial&&pendingTrial.active()&&GetTickCount64()<pendingTrial.until&&!blocked());
        if(pendingTrial.priority){
            require(inspector::priorityLive()&&approve(tr(L"Keep this priority for this process instance?",L"Оставить приоритет для этого экземпляра процесса?")));
            require(inspector::finishPriority(true));pendingTrial.clear();
        }else if(pendingTrial.index>=0){
            require(temporary==pendingTrial.index&&approve(tr(L"Keep this profile as the active profile?",L"Оставить этот профиль активным?")));
            change(pendingTrial.index);
        }else{
            int rate=pendingTrial.seconds;
            require((rate==5||rate==10)&&selectedMode().at("refresh")==0&&approve(tr(L"Use this fixed refresh interval after restarting Airkeep?",L"Сохранить этот фиксированный интервал после перезапуска Airkeep?")));
            auto saved=load(L"Desktop.v1",J::object());
            require(refreshValues(saved)==initialRefresh);
            saved["pace"]=0;saved["interval"]=rate;
            auto prefsText=dump(saved);require(prefsText.size()<24000);
            storeText(L"Desktop.v1",prefsText);require(stored(L"Desktop.v1")==prefsText);
            pendingTrial.clear();cadence.select(0,GetTickCount64());interval=rate;
            send({{"fixedPace",rate}});
        }
        recordEvent(L"Airkeep",tr(L"Trial setting kept",L"Настройка сохранена после проверки"));
        status();return;
    }
    if(op=="undoTrial"){
        require(j.at("serial")==diagnosis::trial.serial&&diagnosis::trial.active());
        endTrial(false);return;
    }
    require(j.at("rev")==data.at("rev")&&j.at("active")==active()&&!blocked());
    if(op=="trial"){require(j.at("index")==-1);startTrial(j);return;}
    if(op=="finishTemporary"){
        require(temporary>=0&&!diagnosis::trial.active()&&returnTo>=0&&approve(tr(L"Restore previous startup settings?",L"Вернуть прежние параметры запуска?")));
        change(returnTo,true);return;
    }
    require(temporary<0);
    if(op=="binding"){
        require(!diagnosis::trial.active());
        string field=j.at("field");int index=j.at("index");
        bool resume=j.at("resume");
        auto next=bindingChange(data,field,index,resume);
        wstring label=field=="hotkeys"?tr(L"Keyboard shortcuts",L"Сочетания клавиш"):
                       field=="autoEco"?tr(L"Previous memory rule",L"Ранее заданное правило памяти"):title(index);
        if(field=="trigger")label+=L" · "+wide((resume?next:data).at("profiles").at(index).at("value"));
        wstring text=resume?tr(L"Restore this setting?",L"Вернуть эту настройку?"):tr(L"Disable this setting?",L"Отключить эту настройку?");
        if(!approve(text+L"\n"+label+L"\n"+tr(L"Running processes stay open. Missed launches will not be replayed.",L"Запущенные процессы продолжат работу. Пропущенные запуски не повторятся.")))return;
        persist(next);
        if(field=="hotkeys")registerModes();
        recordEvent(L"Airkeep",resume?tr(L"Previous binding restored",L"Прежняя привязка восстановлена"):tr(L"Previous binding disabled",L"Прежняя привязка отключена"));
        publish();status();sync();return;
    }
    require(op=="save");
    auto next=data;
    for(auto field:{"warn","threshold","duration","cooldown"}){
        if(j.at("data").contains(field))next[field]=j.at("data").at(field);
    }
    require(next==j.at("data")&&valid(next));
    require(approve(tr(L"Save memory notification settings?",L"Сохранить параметры уведомлений об ОЗУ?")));
    persist(next);
    alarm=false;muted=false;snooze=0;
    recordEvent(L"Airkeep",tr(L"Memory alert saved",L"Уведомление о памяти сохранено"));
    publish();status();sync();
}
using PressureWindow=diagnosis::PressureWindow;
PressureWindow pressureWindow;
// All application triggers share one process snapshot. Keep the prior match if enumeration fails.
std::set<string> matchingApps(const J& profiles){
    std::set<string> matches;
    if(std::none_of(profiles.begin(),profiles.end(),[](auto& p){return p.at("trigger")=="app";}))return matches;
    Handle snap(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));
    PROCESSENTRY32W e{sizeof(e)};
    if(!Process32FirstW(snap.value,&e))return runningApps;
    std::set<wstring> files;
    do{
        wstring file=e.szExeFile;
        for(auto& c:file)c=wchar_t(towlower(c));
        files.insert(std::move(file));
    }while(Process32NextW(snap.value,&e));
    if(GetLastError()!=ERROR_NO_MORE_FILES)return runningApps;
    for(auto& p:profiles)if(p.at("trigger")=="app"){
        auto file=wide(p.at("value"));
        for(auto& c:file)c=wchar_t(towlower(c));
        if(files.contains(file))matches.insert(p.at("value").get<string>());
    }
    return matches;
}
void pollModes(ULONGLONG now){
    if(now<nextCheck||IsUserAnAdmin())return;
    nextCheck=now+3000;
    if(diagnosis::trial.active()&&((now>=diagnosis::trial.until&&(diagnosis::trial.priority||diagnosis::trial.seconds||!blocked()))||
        (diagnosis::trial.priority&&!inspector::priorityLive())))endTrial(true);
    diagnosis::capture(now);
    if(cadence.reporting&&primary.visible()&&!primary.freeze)send({{"cadenceCosts",cadence.costs()}});
    auto policy=signal();
    bool latched=pressureWindow.high&&now>=pressureWindow.last&&now-pressureWindow.last<=diagnosis::gap&&
        pressureWindow.limit==policy.threshold&&pressureWindow.duration==policy.duration;
    const bool high=pressureWindow.observe(now,diagnosis::trace.rows.back().ram,policy.threshold,policy.duration);
    if(high&&!latched&&now>=snooze)chronicle::emit(chronicle::Pressure,chronicle::High);
    if(!high&&latched)chronicle::emit(chronicle::Pressure,chronicle::Recovered);
    if(!high){alarm=false;muted=false;}
    if(active()==4)alarm=false;
    bool notify=high&&!latched&&data["warn"]==true&&!muted&&now>=snooze&&active()!=4;
    if(notify&&!alarm){alarm=true;snooze=now+1000ull*policy.cooldown;if(mail::allowBanner(chronicle::Pressure))balloon(tr(L"Memory pressure · Open Optimizer in Airkeep",L"Мало памяти · Откройте оптимизатор Airkeep"));}
    diagnosis::share(now);
    if(primary.visible()&&!primary.freeze&&view==9&&primary.diagnosticScope!=3)status();
    if(manualUntil&&view==8&&primary.visible())status();
    if(manualUntil&&!manual(now))manualUntil=0;
    if(blocked()||!initialized||!schedulesKnown)return;
    SYSTEMTIME t;GetLocalTime(&t);
    string clock=std::format("{:02}:{:02}",t.wHour,t.wMinute);
    int target=-1,scheduled=-1;
    auto apps=matchingApps(data.at("profiles"));
    for(int i=1;i<int(data["profiles"].size());++i){
        auto& p=profileAt(i);string trigger=p["trigger"],value=p["value"];
        if(trigger=="clock"&&value==clock&&lastMinute!=clock)scheduled=i;
        if(trigger=="app"&&apps.contains(value)){
            if(!runningApps.contains(value)&&target<0)target=i;
        }
    }
    lastMinute=clock;runningApps=std::move(apps);
    if(temporary>=0){
        if(diagnosis::trial.index>=0)return;
        if((memorySwitch?!high:
              !runningApps.contains(profileAt(temporary)["value"].get<string>())))change(returnTo,true);
        return;
    }
    auto next=adaptiveChoice(manual(now),false,diagnosis::trial.active(),scheduled,target,high&&data["autoEco"]==true&&!muted&&active()!=4);
    if(next<0||next==active())return;
    if(scheduled>=0)change(next,true);
    else{memorySwitch=target<0;change(next,true,true);}
}
} // namespace modes
bool autoMachine(const Policy& p){return modes::machineEnabled(p);}
std::set<wstring> omitted(const Policy& p){
    std::set<wstring> ids;
    if(modes::active()&&!modes::guarded(modes::mid(p.name)))
        for(auto& step:p.services)if(step.optional&&modes::omit(modes::uid(p.name,step.unit.id()),modes::selectedMode()["optional"]==true))
            ids.insert(step.unit.id());
    return ids;
}
bool allowStep(const J& e){return e.at("on")==true&&modes::enabled("q",e);}
bool deferStep(ULONGLONG now,const J& e){return !modes::guarded(modes::entry("q",e))&&modes::defer(now);}
void registerModes(){
    modes::unavailable.clear();
    for(int i=0;i<10;++i){
        UnregisterHotKey(panel,5000+i);
        if(modes::data["hotkeys"]==true&&i<int(modes::data["profiles"].size())&&
           !RegisterHotKey(panel,5000+i,MOD_ALT|MOD_CONTROL|MOD_NOREPEAT,'0'+i))modes::unavailable.insert(i);
    }
}
void modeMenu(HMENU root){
    AppendMenuW(root,MF_STRING,5031,tr(L"Optimizer",L"Оптимизация"));
}
void chooseMode(int i){
    if(i==30||i==31){show(i==30?8:9);return;}
    if(modes::data["hotkeys"]!=true||i<0||i>9)return;
    try{modes::change(i);balloon(modes::title(i));}
    catch(...){balloon(tr(L"Profile unavailable. Check active jobs.",L"Профиль недоступен. Проверьте активные задачи."));}
}
