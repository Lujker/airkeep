// An explicit local workflow grant covers only the typed settings shown at
// confirmation. No arbitrary commands, elevated actions or persistent profiles.
namespace flow {
bool runTuning(const J& e,ULONGLONG now){
    if(!validTune(e)||!running||cancelled||IsUserAnAdmin()||modes::blocked(true))return false;
    int level=e.at("level"),minutes=e.at("minutes");
    if(e.at("tune")=="awake"){
        if(awake::currentPlan.rules[level].active(awake::now()))return false;
        awake::handle({{"op","set"},{"index",level},{"mode",1},{"minutes",minutes},{"enabled",true}});
        return !awake::failedRequest&&!awake::failedSave;
    }
    if(diagnosis::trial.active()||modes::temporary>=0)return false;
    if(e.at("tune")=="priority"){
        auto path=wide(e.at("subject"));if(!localApp(path))return false;
        auto leaf=std::filesystem::path(path).filename();
        Handle jobs(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));
        PROCESSENTRY32W pe{sizeof(pe)};if(!Process32FirstW(jobs.value,&pe))return false;
        std::unique_ptr<inspector::Identity> candidate;
        do{
            if(_wcsicmp(pe.szExeFile,leaf.c_str()))continue;
            Handle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pe.th32ProcessID));
            FILETIME birth{},end{},kernel{},user{};
            if(!process.value||!GetProcessTimes(process.value,&birth,&end,&kernel,&user)||
                !sameWindowsPath(pathOf(process.value),path))continue;
            auto id=std::format("p{}-{}",pe.th32ProcessID,value(birth));
            auto target=std::make_unique<inspector::Identity>(pe.th32ProcessID,id,true);
            if(!target->live()||!sameWindowsPath(target->path,path))continue;
            if(candidate||inspector::undo.contains(id))return false;
            candidate=std::move(target);
        }while(Process32NextW(jobs.value,&pe));
        if(!candidate||!inspector::beginPriority(*candidate,level,minutes,now))return false;
        diagnosis::measure(now);modes::status();return true;
    }
    bool selectProfile=e.at("tune")=="profile";
    if(selectProfile&&(modes::manual(now)||size_t(level)>=modes::data.at("profiles").size()||modes::profileAt(level).at("name")!=e.at("profileName")))return false;
    J request={{"minutes",minutes},{"index",selectProfile?level:-1},{"pace",selectProfile?0:level},
               {"serial",diagnosis::trial.serial},{"rev",modes::data.at("rev")},{"active",modes::active()}};
    modes::startTrial(request,true,true);return true;
}
wstring describeTuning(const J& row){
    if(!validTune(row))throw std::runtime_error("tuning");
    int n=row.at("level");
    auto code=wide(row.at("tune"));
    wstring label=code==L"profile"?wide(row.at("profileName")):code==L"awake"?wstring(n?tr(L"Keep display on",L"Не отключать экран"):tr(L"Keep awake",L"Не усыплять ПК")):
        code==L"priority"?wide(row.at("subject"))+L" · "+std::array<wstring,3>{tr(L"Idle",L"Низкий"),tr(L"Below normal",L"Ниже обычного"),tr(L"Normal",L"Обычный")}[n]:
        to_wstring(n)+tr(L" s",L" с");
    return L" · "+code+L" · "+label+L" · "+to_wstring(row.at("minutes").get<int>())+tr(L" min",L" мин");
}
}
