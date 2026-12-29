// Included inside desk::rescue. The new executable can make a settings copy
// before Setup replaces the previous version. No monitor, recovery, WSL
// command, broker, login or automation engine may run along this path.
namespace installation {
enum Result { Copied=0, Cancelled=1, Running=2, Incomplete=3, Invalid=4, Elevated=5, CannotSave=6 };
struct Registry {
    HKEY key{};
    Registry()=default;
    Registry(const Registry&)=delete;
    ~Registry(){if(key)RegCloseKey(key);}
};
// Dashboard loading accepts defaults for absent settings. Reject malformed
// stored input here so a backup never reports a silently substituted value.
wstring textValue(const wstring& name){
    Registry settings;
    require(RegOpenKeyExW(HKEY_CURRENT_USER,pulse::key,0,KEY_QUERY_VALUE,&settings.key)==ERROR_SUCCESS);
    DWORD type{},bytes{};
    auto code=RegQueryValueExW(settings.key,name.c_str(),nullptr,&type,nullptr,&bytes);
    if(code==ERROR_FILE_NOT_FOUND)return {};
    require(code==ERROR_SUCCESS&&type==REG_SZ&&bytes&&bytes<=1048576&&bytes%sizeof(wchar_t)==0);
    // Compare the actual value, not RegGetValue's size estimate. Read the
    // stored bytes and allow a single trailing terminator, never embedded NULs.
    wstring value(bytes/sizeof(wchar_t),0);
    auto used=bytes;
    require(RegQueryValueExW(settings.key,name.c_str(),nullptr,&type,
        reinterpret_cast<BYTE*>(value.data()),&used)==ERROR_SUCCESS&&type==REG_SZ&&used==bytes);
    if(value.back()==L'\0')value.pop_back();
    require(value.find(L'\0')==wstring::npos&&value==stored(name));
    return value;
}
J registeredPlans(){
    // The main monitor normally populates runtimes after a WSL inventory.
    // Only read local registrations here. Bind a plan to the same registry
    // identity used for a normal restore, even if a VHDX is currently offline.
    Registry list;
    auto status=RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Lxss",
                              0,KEY_READ,&list.key);
    J plans=J::object();
    if(status==ERROR_FILE_NOT_FOUND)return plans;
    require(status==ERROR_SUCCESS);
    for(DWORD i=0;;++i){
        wchar_t id[256]{},label[512]{};
        DWORD chars=DWORD(std::size(id)),bytes=sizeof(label);
        status=RegEnumKeyExW(list.key,i,id,&chars,nullptr,nullptr,nullptr,nullptr);
        if(status==ERROR_NO_MORE_ITEMS)break;
        require(status==ERROR_SUCCESS&&i<512&&chars);
        status=RegGetValueW(list.key,id,L"DistributionName",RRF_RT_REG_SZ,nullptr,label,&bytes);
        if(status==ERROR_FILE_NOT_FOUND)continue;
        require(status==ERROR_SUCCESS);
        wstring host(label);
        if(!eligible(host))continue;
        auto raw=textValue(L"Runtime/"+host);
        if(raw.empty())continue;
        auto config=Policy::read(host);
        if(!config.link.empty())continue; // External startup control is never imported.
        auto name=utf(host);
        require(!plans.contains(name)&&config.valid()&&config.encode()==raw);
        plans[name]={{"id",utf(id)},{"policy",utf(raw)},{"present",true}};
    }
    return plans;
}
bool unfinished(){
    DWORD bytes{};
    auto status=RegGetValueW(HKEY_CURRENT_USER,pulse::key,pendingKey,RRF_RT_REG_BINARY,nullptr,nullptr,&bytes);
    if(status==ERROR_FILE_NOT_FOUND)return false;
    if(status!=ERROR_SUCCESS||!bytes)return true;
    auto record=vault::get(pendingKey);
    return !record.is_object()||!record.empty();
}
J snapshot(){
    require(runtimes.empty());
    auto data=capture();
    for(size_t i=0;i<names.size();++i){
        auto raw=textValue(names[i]);
        if(raw.empty())continue;
        require(J::parse(utf(raw),nullptr,false)==data.at(sections[i]));
    }
    for(size_t i=0;i<fields.size();++i){
        DWORD value{},size=sizeof(value);
        auto status=RegGetValueW(HKEY_CURRENT_USER,pulse::key,fields[i],RRF_RT_REG_DWORD,nullptr,&value,&size);
        require(status==ERROR_FILE_NOT_FOUND||(status==ERROR_SUCCESS&&data.at("flags")[i]==value));
    }
    data["plans"]=registeredPlans();
    validate(data);
    return data;
}
// Setup runs a temporary executable. A file in its working folder can
// disappear on exit. Keep the chosen local folder stable through verification.
bool destination(const wstring& path,std::vector<airfiles::File>& folderLocks){
    if(!fileLocation(path))return false;
    wchar_t temporary[MAX_PATH]{};
    auto count=GetTempPathW(MAX_PATH,temporary);
    if(!count||count>=MAX_PATH)return false;
    if(path.size()>=count&&!_wcsnicmp(path.c_str(),temporary,count))return false;
    auto folder=std::filesystem::path(path).parent_path().wstring();
    airfiles::Stamp identity;
    return airfiles::component(std::filesystem::path(path).filename().wstring())&&
           airfiles::anchor(folder,folderLocks,identity);
}
template<class Choose>
Result save(Choose selectFile){
    try{
        if(IsUserAnAdmin())return Elevated;
        if(unfinished())return Incomplete;
        const auto before=snapshot();
        auto path=selectFile();
        if(path.empty())return Cancelled;
        if(unfinished())return Incomplete;
        require(snapshot()==before);
        try{
            std::vector<airfiles::File> folderLocks;
            require(destination(path,folderLocks));
            writeFile(path,before);
            require(readFile(path)==before);
        }catch(...){return CannotSave;}
        if(unfinished()||snapshot()!=before)return Invalid;
        return Copied;
    }catch(...){return Invalid;}
}
Result run(){
    SetProcessDPIAware();
    SetLastError(ERROR_SUCCESS);
    Handle guard{CreateMutexW(nullptr,FALSE,L"Local\\WslPulseDesktop")};
    if(!guard.value||GetLastError()==ERROR_ALREADY_EXISTS)return Running;
    Apartment apartment;
    if(FAILED(apartment.status))return Invalid;
    return save([]{return choose(true);});
}
}
