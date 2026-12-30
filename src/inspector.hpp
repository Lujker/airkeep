// Process details are snapshots, explicitly requested and bound to a single
// process generation. They are never part of graph history, exports or MCP.
namespace inspector {
std::future<J> readJob;
constexpr auto tuningKey=L"ProcessPresets.v1";
constexpr DWORD priorities[]={IDLE_PRIORITY_CLASS,BELOW_NORMAL_PRIORITY_CLASS,NORMAL_PRIORITY_CLASS,ABOVE_NORMAL_PRIORITY_CLASS,HIGH_PRIORITY_CLASS};
constexpr size_t limit=64;
struct Identity {
    Handle process;
    std::wstring path;
    DWORD pid;
    std::string id;
    Identity(DWORD number,const std::string& expected,bool tune=false):pid(number),id(expected){
        DWORD session{},mine{};
        if(pid<=4||pid==GetCurrentProcessId()||!ProcessIdToSessionId(pid,&session)||
            !ProcessIdToSessionId(GetCurrentProcessId(),&mine)||session!=mine)return;
        process.value=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE|(tune?PROCESS_SET_INFORMATION:0),FALSE,pid);
        FILETIME birth{},end{},kernel{},user{};
        if(!process.value||!GetProcessTimes(process.value,&birth,&end,&kernel,&user)||
           expected!=std::format("p{}-{}",pid,value(birth))||!ownProcess(process.value))return;
        auto candidate=pathOf(process.value);
        if(!localApp(candidate))return;
        if(tune){
            auto exe=std::filesystem::path(candidate).filename().wstring();
            for(auto deny:{L"explorer.exe",L"Airkeep.exe",L"WslPulse.exe",L"msedgewebview2.exe",L"wsl.exe",L"wslhost.exe",L"conhost.exe"})
                if(!_wcsicmp(deny,exe.c_str()))return;
        }
        path=std::move(candidate);
    }
    bool live()const{return !path.empty()&&WaitForSingleObject(process.value,0)==WAIT_TIMEOUT;}
};
std::wstring owner(const std::wstring& file){
    PSECURITY_DESCRIPTOR sd{};PSID sid{};
    if(GetNamedSecurityInfoW(file.c_str(),SE_FILE_OBJECT,OWNER_SECURITY_INFORMATION,&sid,nullptr,nullptr,nullptr,&sd)!=ERROR_SUCCESS)return {};
    wchar_t user[512]{},domain[512]{};DWORD u=512,d=512;SID_NAME_USE kind{};
    bool ok=sid&&LookupAccountSidW(nullptr,sid,user,&u,domain,&d,&kind);
    LocalFree(sd);
    return ok?(domain[0]?wstring(domain)+L"\\":L"")+user:wstring{};
}
J lockers(const std::wstring& path){
    DWORD session{};wchar_t id[CCH_RM_SESSION_KEY+1]{};
    if(RmStartSession(&session,0,id)!=ERROR_SUCCESS)return nullptr;
    struct Close {DWORD session;~Close(){RmEndSession(session);}} closeSession{session};
    LPCWSTR name=path.c_str();
    if(RmRegisterResources(session,1,&name,0,nullptr,0,nullptr)!=ERROR_SUCCESS)return nullptr;
    UINT need{},n{};DWORD why{};
    std::vector<RM_PROCESS_INFO> values;
    for(int tries=0;tries<3;tries++){
        n=UINT(values.size());
        auto rc=RmGetList(session,&need,&n,values.data(),&why);
        if(rc==ERROR_MORE_DATA&&need<=2048){values.resize(need);continue;}
        if(rc!=ERROR_SUCCESS)return nullptr;
        J list=J::array();
        for(UINT i=0;i<n&&i<limit;i++){
            const auto& p=values[i].Process;
            list.push_back({{"pid",p.dwProcessId},{"id",std::format("p{}-{}",p.dwProcessId,value(p.ProcessStartTime))},
                            {"name",utf(values[i].strAppName)}});
        }
        return list;
    }
    return nullptr;
}
std::string endpoint(ULONG family,const void* bytes,DWORD port){
    wchar_t address[64]{};
    if(!InetNtopW(int(family),const_cast<void*>(bytes),address,64))return "?";
    return (family==AF_INET6?"["+utf(address)+"]":utf(address))+":"+std::to_string(ntohs(u_short(port)));
}
J endpoints(DWORD pid){
    J result=J::array();
    int ok=0;
    for(ULONG family:{ULONG(AF_INET),ULONG(AF_INET6)}){
        ULONG bytes{};
        GetExtendedTcpTable(nullptr,&bytes,FALSE,family,TCP_TABLE_OWNER_PID_ALL,0);
        if(!bytes||bytes>16*1024*1024)continue;
        std::vector<BYTE> buffer(bytes);
        if(GetExtendedTcpTable(buffer.data(),&bytes,FALSE,family,TCP_TABLE_OWNER_PID_ALL,0)!=NO_ERROR)continue;
        ok++;
        auto add=[&](DWORD state,const void* local,DWORD port,const void* remote,DWORD other){
            result.push_back({{"local",endpoint(family,local,port)},{"remote",state==MIB_TCP_STATE_LISTEN?"":endpoint(family,remote,other)},{"state",state}});
        };
        if(family==AF_INET){
            auto table=reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(buffer.data());
            for(DWORD i=0;i<table->dwNumEntries&&result.size()<limit;i++){
                auto& row=table->table[i];
                if(row.dwOwningPid==pid)add(row.dwState,&row.dwLocalAddr,row.dwLocalPort,&row.dwRemoteAddr,row.dwRemotePort);
            }
        }else{
            auto table=reinterpret_cast<MIB_TCP6TABLE_OWNER_PID*>(buffer.data());
            for(DWORD i=0;i<table->dwNumEntries&&result.size()<limit;i++){
                auto& row=table->table[i];
                if(row.dwOwningPid==pid)add(row.dwState,row.ucLocalAddr,row.dwLocalPort,row.ucRemoteAddr,row.dwRemotePort);
            }
        }
    }
    return ok?result:J(nullptr);
}
struct Tuning {
    DWORD priority{};
    DWORD_PTR mask{},system{};
    static Tuning current(const Identity& t){
        if(!t.live())return {};
        Tuning value;
        value.priority=GetPriorityClass(t.process.value);
        if(GetActiveProcessorGroupCount()!=1||!GetProcessAffinityMask(t.process.value,&value.mask,&value.system))
            value.mask=value.system=0;
        return value;
    }
    int level()const{
        for(int n=0;n<5;n++)if(priority==priorities[n])return n;
        return -1;
    }
    J cores()const{
        J list=J::array();
        for(int n=0;n<64;n++)if(mask&(DWORD_PTR(1)<<n))list.push_back(n);
        return list;
    }
};
struct Restore {DWORD pid;wstring path;Tuning original,applied;};
std::map<string,Restore> undo;
bool apply(const Identity& t,Tuning before,Tuning after){
    if(!t.live()||!before.priority||!after.priority||after.level()<0||
        (after.mask!=before.mask&&(!after.mask||(after.mask&~before.system))))return false;
    bool changed=after.priority!=before.priority;
    if(changed&&!SetPriorityClass(t.process.value,after.priority))return false;
    if(after.mask!=before.mask&&!SetProcessAffinityMask(t.process.value,after.mask)){
        if(changed)SetPriorityClass(t.process.value,before.priority);
        return false;
    }
    return true;
}
bool change(const Identity& t,int priority,DWORD_PTR mask){
    auto old=Tuning::current(t);
    if(!t.live()||priority<0||priority>=5||old.level()<0||(!undo.contains(t.id)&&undo.size()>=limit))return false;
    Tuning next{priorities[priority],mask?mask:old.mask,old.system};
    if(!apply(t,old,next))return false;
    if(!undo.contains(t.id))undo[t.id]={t.pid,t.path,old,next};
    else undo.at(t.id).applied=next;
    return true;
}
bool revert(const Identity& t){
    if(!t.live()||!undo.contains(t.id))return false;
    const auto& item=undo.at(t.id);
    auto now=Tuning::current(t);
    if(item.pid!=t.pid||item.path!=t.path||item.applied.priority!=now.priority||
        item.applied.mask!=now.mask||!apply(t,now,item.original))return false;
    undo.erase(t.id);return true;
}
// A trial never follows a PID to the next process. Keep a separate baseline
// so reverting a trial cannot consume an older manual undo point.
airtrial::Guard priorityGuard;
std::optional<Restore> priorityTrial;
string trialInstance;
bool priorityLive(){
    if(!priorityTrial||!priorityGuard.running())return false;
    Identity instance(priorityTrial->pid,trialInstance);
    return instance.live()&&instance.path==priorityTrial->path&&
        GetPriorityClass(instance.process.value)==priorityTrial->applied.priority;
}
bool finishPriority(bool keep){
    if(!priorityTrial)return false;
    auto baseline=*priorityTrial;
    Identity target(baseline.pid,trialInstance,true);
    if(keep&&!priorityGuard.running())return false;
    if(!target.live()){
        if(keep)return false;
        priorityTrial.reset();trialInstance.clear();
        // Keep the original handle in the guard if access to this instance was lost.
        return !priorityGuard.running();
    }
    auto active=Tuning::current(target);
    bool same=active.priority==baseline.applied.priority&&baseline.path==target.path;
    if(keep){
        if(!same||!priorityGuard.disarm())return false;
        // An existing manual undo point takes precedence. Do not lose later mask edits.
        auto before=active;before.priority=baseline.original.priority;
        if(!undo.contains(target.id)&&undo.size()<limit)undo.emplace(target.id,Restore{target.pid,target.path,before,active});
        else if(undo.contains(target.id))undo.at(target.id).applied.priority=active.priority;
    }else{
        // Safety net remains armed on failure. Only this instance and priority are eligible.
        if(same&&!SetPriorityClass(target.process.value,baseline.original.priority)){
            priorityTrial.reset();trialInstance.clear();return false;
        }
        priorityGuard.disarm();
    }
    priorityTrial.reset();trialInstance.clear();
    return same;
}
bool beginPriority(const Identity& t,int priority,int minutes,ULONGLONG now){
    auto& timer=diagnosis::trial;
    auto original=Tuning::current(t);
    if(!t.live()||original.level()<0||priority<0||priority>3||priority==original.level()||priorityTrial||priorityGuard.running()||
        !timer.beginPriority(now,minutes))return false;
    Tuning next{priorities[priority],original.mask,original.system};
    if(!priorityGuard.arm(t.process.value,original.priority,next.priority,timer.until)||
       !apply(t,original,next)){priorityGuard.disarm();timer.clear();return false;}
    trialInstance=t.id;priorityTrial=Restore{t.pid,t.path,original,next};
    return true;
}
J inspectWindows(DWORD pid,const string& id,bool locks){
    Identity target(pid,id);
    if(!target.live())return {{"error","gone"}};
    J details={{"path",utf(target.path)},{"owner",utf(owner(target.path))},{"tcp",endpoints(pid)}};
    if(locks)details["locks"]=lockers(target.path);
    Handle list(CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0));
    THREADENTRY32 e{sizeof(e)};
    if(Thread32First(list.value,&e)){
        int total{};
        J threads=J::array();
        do {
            if(e.th32OwnerProcessID!=pid)continue;
            ++total;
            if(threads.size()<limit)threads.push_back({{"id",e.th32ThreadID},{"base",e.tpBasePri}});
        }while(Thread32Next(list.value,&e));
        details["count"]=total;details["threads"]=std::move(threads);
    }
    auto tune=Tuning::current(target);
    details["level"]=tune.level();details["cpus"]=tune.cores();
    if(!target.live())return {{"error","gone"}};
    return details;
}
J guestDetails(const wstring& distro,DWORD pid,const string& token){
    if(!tickToken(token)||pid<1||pid>4194304)return {{"error","gone"}};
    // Only numeric, generation-checked parameters. No root, no user command,
    // command arguments or environment. Exits on a process namespace change.
    const std::wstring script=LR"sh(p=$1; born=$2
check() { read -r stat < /proc/$p/stat || exit 1; stat=${stat##*) }; set -- $stat; test x${20} = x$born || exit 1; }
check
printf 'E '; readlink /proc/$p/exe || echo
printf 'O '; stat -Lc %U /proc/$p/exe 2>/dev/null || echo
ps -L -p $p -o lwp=,pri= 2>/dev/null | head -64 | sed 's/^/T /'
if command -v ss >/dev/null; then
 ss -ntapH 2>/dev/null | awk -v p="pid=$p," 'index($0,p){print "S",$1,$4,$5; if(++n>=64)exit}'
fi
if test -r /proc/locks; then
 awk -v p=$p '$5==p{print "L",$2,$4,$6;if(++n>=64)exit}' /proc/locks
fi
check
echo OK)sh";
    std::wstring arg=L"\"";
    for(auto ch:script){if(ch==L'"')arg+=L'\\';arg+=ch;}
    auto out=guestProbe(distro,L"sh -c "+arg+L"\" pulse "+to_wstring(pid)+L" "+wide(token));
    if(!out||out->empty()||out->back()!=L"OK"||guestBlocked(distro))return {{"error","gone"}};
    J details;
    for(const auto& line:*out){
        if(line.size()<3)continue;
        std::wistringstream in(line.substr(2));
        if(line.starts_with(L"E "))details["path"]=utf(line.substr(2,2048));
        if(line.starts_with(L"O "))details["owner"]=utf(line.substr(2,256));
        if(line.starts_with(L"T ")){
            DWORD tid{};int priority{};
            if(in>>tid>>priority)details["threads"].push_back({{"id",tid},{"base",priority}});
        }
        if(line.starts_with(L"S ")){
            wstring state,from,to;
            if(in>>state>>from>>to)details["tcp"].push_back({{"state",utf(state)},{"local",utf(from)},{"remote",utf(to)}});
        }
        if(line.starts_with(L"L "))details["fileLocks"].push_back(utf(line.substr(2,100)));
    }
    return details.is_object()?details:J{{"error","access"}};
}
J dockerInventory(){
    auto cli=workspace::dockerClient();
    if(cli.empty())return {{"error","access"}};
    auto lines=capture(cli,L"docker.exe --host npipe:////./pipe/dockerDesktopLinuxEngine container ls --all --no-trunc --format json",true,true,6000);
    if(!lines)return {{"error","access"}};
    J result=J::array();
    for(auto& line:*lines){
        auto row=J::parse(utf(line),nullptr,false);
        if(!row.is_object()||!workspace::containerId(wide(row.value("ID",""))))continue;
        J item;
        for(auto field:{"ID","Names","Image","State","Status"})if(row.contains(field)&&row.at(field).is_string())item[field]=row.at(field).get<string>().substr(0,256);
        result.push_back(std::move(item));if(result.size()>=750)break;
    }
    return {{"containers",std::move(result)}};
}
bool dockerUp(){
    return inventory.known&&std::any_of(inventory.entries.begin(),inventory.entries.end(),
        [](auto& d){return d.running&&!_wcsicmp(d.name.c_str(),L"docker-desktop")&&!guestBlocked(d.name);});
}
void inspect(const J& j){
    auto id=j.value("id","");
    bool docker=j.value("op","")=="containers";
    auto machine=wide(j.value("machine",""));
    auto request=j.value("request",0u);
    auto reject=[&](const char* reason){send({{"inspection",{{"request",request},{"error",reason}}}});};
    if(readJob.valid())return reject("busy");
    if((docker&&!dockerUp())||(!machine.empty()&&(!available(machine)||!isUp(machine)||guestBlocked(machine))))return reject("offline");
    const auto pid=j.value("pid",0u);
    readJob=std::async(std::launch::async,[=,token=j.value("token",""),locks=j.value("locks",false)]{
        J payload;
        try{
            payload=docker?dockerInventory():machine.empty()?inspectWindows(pid,id,locks):guestDetails(machine,pid,token);
        }catch(...){payload={{"error","access"}};}
        payload["request"]=request;payload["id"]=id;payload["machine"]=utf(machine);payload["docker"]=docker;
        return payload;
    });
}
void tick(){
    if(!done(readJob))return;
    J payload=readJob.get();
    auto name=wide(payload.at("machine"));
    if((payload.at("docker")==true&&!dockerUp())||(!name.empty()&&(!available(name)||!isUp(name)||guestBlocked(name))))
        payload=J{{"request",payload.at("request")},{"error","offline"}};
    else if(name.empty()&&payload.contains("path"))payload["undo"]=undo.contains(payload.value("id",""));
    send({{"inspection",std::move(payload)}});
}
// A saved recipe never targets a future PID by itself. Each application is
// separately confirmed and can only apply to the exact executable on disk.
J presets(){return load(tuningKey,J::object());}
void sendPresets(){
    J result=J::array();
    auto saved=presets();
    for(auto& [path,row]:saved.items()){
        if(!row.is_object()||!row.contains("cpus")||!row.contains("priority"))continue;
        result.push_back({{"path",path},{"cpus",row.at("cpus")},{"priority",row.at("priority")}});
        if(result.size()>=limit)break;
    }
    J live=J::array();
    for(auto it=undo.begin();it!=undo.end();){
        auto& item=it->second;
        if(!Identity(item.pid,it->first).live()){it=undo.erase(it);continue;}
        live.push_back({{"id",it->first},{"pid",item.pid},{"path",utf(item.path)}});++it;
    }
    send({{"tuning",{{"presets",result},{"undo",live}}}});
}
void dispatch(const J& j){
    auto op=j.value("op","");
    if(op=="read"||op=="containers")return inspect(j);
    if(op=="list")return sendPresets();
    auto saved=presets();
    auto save=[&]{
        auto valueText=dump(saved);
        if(valueText.size()>65536)throw std::runtime_error("preset size");
        storeText(tuningKey,valueText);
        if(stored(tuningKey)!=valueText)throw std::runtime_error("preset write");
        sendPresets();
    };
    if(op=="delete"){
        auto path=j.at("path").get<string>();
        if(!saved.contains(path))return;
        if(approve(tr(L"Delete the saved settings for this file?\n",L"Удалить сохранённые настройки для файла?\n")+wide(path))){saved.erase(path);save();}
        return;
    }
    auto pid=j.at("pid").get<DWORD>();
    auto id=j.at("id").get<string>();
    Identity t(pid,id,true);
    if(!t.live())return notice(tr(L"Process unavailable or protected",L"Процесс недоступен или защищён"));
    auto path=utf(t.path);
    auto description=t.path+L"\nPID "+to_wstring(pid);
    if(op=="trial"){
        int minutes=j.at("minutes"),priority=j.at("priority");
        auto old=Tuning::current(t);
        if(undo.contains(id)||priority<0||priority>3||old.level()<0||old.level()==priority||
           diagnosis::trial.active()||j.at("serial")!=diagnosis::trial.serial||modes::blocked()||
           (minutes!=5&&minutes!=15&&minutes!=30&&minutes!=60))
            return notice(tr(L"Check the selected priority and any pending undo.",L"Проверьте приоритет и наличие предыдущего изменения."));
        auto detail=description+L"\n"+tr(L"Priority · ",L"Приоритет · ")+
            std::array<wstring,4>{tr(L"Idle",L"Низкий"),tr(L"Below normal",L"Ниже обычного"),tr(L"Normal",L"Обычный"),tr(L"Above normal",L"Выше обычного")}[priority]+
            L" · "+to_wstring(minutes)+tr(L" min",L" мин");
        if(!approve(detail+tr(L"\nTest this instance only? Airkeep restores priority at the end or on normal exit. Other CPU settings stay unchanged.",
                              L"\nПроверить этот экземпляр? Airkeep вернёт приоритет по таймеру или при штатном выходе. Настройки ядер останутся прежними.")))return;
        auto at=GetTickCount64();
        if(!beginPriority(t,priority,minutes,at))return notice(tr(L"Process unavailable",L"Процесс недоступен"));
        diagnosis::measure(at);
        recordEvent(L"Airkeep",tr(L"Priority trial started",L"Начата проверка приоритета"));
        modes::status();send({{"priorityTrial",true}});return;
    }
    if(id==trialInstance)return notice(tr(L"End the trial in Diagnostics first",L"Сначала завершите проверку в диагностике"));
    if(op=="undo"){
        if(!approve(tr(L"Restore previous CPU settings?\n",L"Вернуть прежние параметры CPU?\n")+description))return;
        notice(revert(t)?tr(L"Restored",L"Восстановлено"):tr(L"Settings changed elsewhere. Nothing restored.",L"Параметры изменились извне. Возврат отменён."));
        sendPresets();return;
    }
    if(op!="apply"&&op!="save"&&op!="reuse")return;
    auto& data=op=="reuse"?saved.at(path):j;
    auto priority=data.at("priority").get<int>();
    const auto& cpus=data.at("cpus");
    if(priority<0||priority>4||!cpus.is_array()||cpus.size()>64)return;
    DWORD_PTR mask{};
    wstring cpuList;
    for(auto& c:cpus){
        int n=c.get<int>();
        if(n<0||n>=int(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS))||n>=64||GetActiveProcessorGroupCount()!=1)return;
        mask|=DWORD_PTR(1)<<n;cpuList+=L" "+to_wstring(n);
    }
    auto label=tr(L"Priority",L"Приоритет")+wstring(L" · ")+
        std::array<wstring,5>{tr(L"Idle",L"Низкий"),tr(L"Below normal",L"Ниже обычного"),tr(L"Normal",L"Обычный"),
                              tr(L"Above normal",L"Выше обычного"),tr(L"High",L"Высокий")}[priority];
    description+=L"\n"+label+L"\nCPU ·"+(mask?cpuList:tr(L" Unchanged",L" Без изменений"));
    if(op=="save"){
        if(!saved.contains(path)&&saved.size()>=limit)return notice(tr(L"Preset limit reached",L"Достигнут лимит настроек"));
        if(!approve(tr(L"Save for manual use? No change now.\n",L"Сохранить для ручного применения без изменения процесса?\n")+description))return;
        saved[path]={{"priority",priority},{"cpus",cpus}};save();return;
    }
    if(!approve(tr(L"Apply only to this process instance?\n",L"Применить только к этому экземпляру процесса?\n")+description))return;
    notice(change(t,priority,mask)?tr(L"Applied · undo in Process tools",L"Применено · возврат в инструментах процессов"):tr(L"Not applied",L"Не удалось применить"));
    sendPresets();
}
}
