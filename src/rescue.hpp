// Fixed schema. Never enumerate the registry or serialize the live configuration
// object (it also contains activity, devices, messages and per-machine paths).
namespace rescue {
using center::require;
constexpr auto uiKey=L"Desktop.v1",stash=L"PulseRecovery.v1",pendingKey=L"PulseApplying.v1",filePurpose=L"PulseFile.v1";
constexpr std::array fields={L"Metrics",L"Order",L"Preview",L"Overview",L"Hover0",L"Hover1",L"Hover2",
    L"Hover3",L"Hover4",L"Hover5",L"Hover6",L"HoverDelay",L"InventoryInterval",L"Compact",L"HideFullscreen",
    L"Russian",L"InboxTile",L"InboxHotkey"};
constexpr std::array<DWORD,18> fallbacks={3,0x6543210,1,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0};
J portable(const J& local){
    require(local.is_object());
    J p=J::object();
    if(local.contains("theme")&&local.at("theme").is_string()&&connections::oneOf(local.at("theme"),{"light","dark","system"}))
        p["theme"]=local.at("theme");
    for(auto k:{"panel","tree","heat","rev","compactUI","rememberPlace","glass","animate"})
        if(local.contains(k)&&local.at(k).is_boolean())p[k]=local.at(k);
    for(auto k:{"home","density","chart","motion","pace","interval"}){
        if(!local.contains(k))continue;
        const auto& value=local.at(k);
        if(string(k)=="interval"){
            if(value==1||value==2||value==5||value==10)p[k]=value;
        }else if(modes::integer(value,0,string(k)=="home"||string(k)=="pace"?3:2))p[k]=value;
    }
    if(local.contains("sort")&&local.at("sort").is_string()&&connections::oneOf(local.at("sort"),
        {"name","cpu","mem","gpu","disk","net","pid","host","read","write","source"}))p["sort"]=local.at("sort");
    if(local.contains("navOrder")&&local.at("navOrder").is_array()&&local.at("navOrder").size()==9){
        auto nav=local.at("navOrder");std::sort(nav.begin(),nav.end());
        if(nav==J::array({0,1,2,3,4,5,6,7,9}))p["navOrder"]=local.at("navOrder");
    }
    if(local.contains("overview")&&local.at("overview").is_object()){
        auto& cards=local.at("overview");J selection;
        for(auto k:{"order","wide","full","expanded"}){
            J clean=J::array();
            if(cards.contains(k)&&cards.at(k).is_array())
                for(auto& id:cards.at(k))if(id.is_string()&&connections::oneOf(id,
                    {"graphs","equipment","dist","load","delta","events","storage","traffic","units","health"})&&
                    std::find(clean.begin(),clean.end(),id)==clean.end())clean.push_back(id);
            selection[k]=clean;
        }
        if(!selection.at("order").empty())p["overview"]=selection;
    }
    return {{"format","Pulse-appearance"},{"version",1},{"prefs",p}};
}
// An export never contains autologon credentials, connections, UAC, startup
// takeovers, manual-stop barriers, or a request to create a Windows login task.
J localPlans(){
    J result=J::object();
    for(auto& [host,rt]:runtimes){
        auto& p=rt.config;
        if(!p.valid()||!p.link.empty()||p.name!=host)continue;
        auto tag=center::disk(host).value("identity","");
        if(tag.empty())continue;
        auto raw=stored(L"Runtime/"+host);
        require(raw.empty()||raw==p.encode());
        result[utf(host)]={{"id",tag},{"policy",utf(p.encode())},{"present",!raw.empty()}};
    }
    return result;
}
wstring policyValue(const J& part){return part.at("present")==true?wide(part.at("policy")):wstring{};}
void checkPlans(const J& entries){
    require(entries.is_object()&&entries.size()<=128&&entries.dump().size()<=100000);
    for(auto& [k,part]:entries.items()){
        auto host=wide(k),value=wide(part.at("policy"));
        auto p=Policy::decode(host,value);
        require(eligible(host)&&utf(host)==k&&p.link.empty()&&p.valid()&&value==p.encode()&&part.size()==3&&
            part.at("present").is_boolean()&&part.at("id").is_string()&&!part.at("id").get<string>().empty());
    }
}
void matchTargets(J& next,const J& base){
    auto& dest=next.at("plans");auto& prior=base.at("plans");
    for(auto& [k,part]:dest.items()){
        require(prior.contains(k)&&prior.at(k).at("id")==part.at("id"));
        if(part!=prior.at(k))part["present"]=true;
    }
    for(auto& [k,part]:prior.items())if(!dest.contains(k))dest[k]=part;
}
void planPreview(const J& next,const J& before,wstring& details){
    for(auto& [k,part]:next.at("plans").items()){
        auto& old=before.at("plans").at(k);
        if(old==part)continue;
        auto host=wide(k);
        require(old.at("id")==part.at("id")&&center::disk(host).at("identity")==part.at("id"));
        auto p=Policy::decode(host,policyValue(part));
        J units=J::array();
        for(auto& step:p.services)units.push_back({{"id",utf(step.unit.id())},{"optional",step.optional}});
        Policy verifiedPolicy;
        require(editProfile(host,{{"login",p.login},{"delay",p.delay},{"keep",p.keep},{"recover",p.recover},
            {"revision",old.at("policy")},{"plan",units}},&verifiedPolicy,true)&&verifiedPolicy.encode()==policyValue(part));
        details+=L"\n\n"+host+tr(L"\nSign-in / keep / recover · ",L"\nВход / удержание / восстановление · ");
        for(auto flag:{p.login,p.keep,p.recover})details+=flag?L"+ ":L"− ";
        details+=L" · "+to_wstring(p.delay)+L" s";
        if(!p.services.empty())details+=tr(L"\nSystem units run as root",L"\nСистемные службы запускаются от root");
        for(auto& step:p.services)details+=L"\n"+step.unit.id()+(step.optional?L" · ?":L"");
    }
}
void verifyApps(const J& next,wstring& details){
    const auto& apps=next.at("apps");
    if(startup==apps)return;
    std::set<wstring> paths;
    details+=tr(L"\nWindows startup apps",L"\nАвтозапуск приложений Windows");
    for(auto& row:apps){
        auto path=wide(row.at("path"));
        require(!path.empty()&&(validEntry(row)||(row.at("on")==false&&std::find(startup.begin(),startup.end(),row)!=startup.end())));
        for(auto& prior:paths)require(!sameWindowsPath(path,prior));
        paths.insert(path);
        if(row.at("on")!=true)continue;
        require(flow::loginReady(LoginLink{}));
        for(auto& step:next.at("queue"))
            if(step.at("kind")=="app")require(!sameWindowsPath(path,wide(step.at("name"))));
        details+=L"\n"+path+L" · +"+to_wstring(row.at("delay").get<int>())+L" s";
    }
}
J capture(){
    auto ui=load(uiKey,J::object());auto baseLayout=studio::layout();
    require(startup.is_array()&&load(startupKey,J::array())==startup);
    require(modes::rawState.empty()||J::parse(utf(modes::rawState),nullptr,false)==modes::data);
    require(ui.is_object()&&ui.dump().size()<=100000&&modes::valid(modes::data)&&modes::rawState==stored(modes::storage));
    require(rules.is_array()&&rules==load(ruleKey,J::array())&&flow::steps==load(flow::seqKey,J::array()));
    J flags=J::array();
    for(size_t i=0;i<fields.size();i++)flags.push_back(setting(fields[i],fallbacks[i]));
    return {{"format","Pulse-private"},{"version",1},{"ui",ui},{"profiles",modes::data},{"rules",rules},
        {"queue",flow::steps},{"apps",startup},{"plans",localPlans()},{"board",baseLayout},{"flags",flags}};
}
void validate(const J& obj){
    require(obj.is_object()&&obj.size()==10&&obj.at("format")=="Pulse-private"&&obj.at("version")==1&&
        modes::valid(obj.at("profiles"))&&obj.at("ui").is_object()&&dump(obj.at("ui")).size()<=24000);
    checkPlans(obj.at("plans"));
    require(obj.at("apps").is_array()&&obj.at("apps").size()<=64&&dump(obj.at("apps")).size()<=30000);
    auto& board=obj.at("board");auto& flags=obj.at("flags");
    require(flags.is_array()&&flags.size()==fields.size());
    for(auto& x:flags)require(x.is_number_integer()&&x>=0&&x<=4294967295ULL);
    require(obj.at("queue").is_array()&&obj.at("queue").size()<=64&&obj.at("queue").dump().size()<=100000&&
            obj.at("rules").is_array()&&obj.at("rules").size()<=64&&obj.at("rules").dump().size()<=150000);
    require(board.is_object()&&(board.empty()||(board.at("v")==6&&board.at("nodes").is_array()&&
         board.at("nodes").size()<=2048&&board.at("links").is_array()&&board.at("links").size()<=4096&&
         board.dump().size()<=420000)));
}
J appearance(const J& raw,const J& recorded){
    require(raw.at("format")=="Pulse-appearance"&&raw.at("version")==1&&raw.at("prefs").is_object());
    require(raw==portable(raw.at("prefs"))&&!raw.at("prefs").empty());
    J result=recorded;
    result["ui"].update(raw.at("prefs"));return result;
}
bool fileLocation(const wstring& path,bool visual=false){
    if(path.size()<10||path.size()>=MAX_PATH||path[1]!=L':'||path[2]!=L'\\'||path.find(L':',2)!=wstring::npos||
        !std::wstring_view(path).ends_with(visual?L".json":L".pulse"))return false;
    return GetDriveTypeW(path.substr(0,3).c_str())==DRIVE_FIXED;
}
void writeFile(const wstring& path,const J& obj,bool visual=false){
    require(fileLocation(path,visual));
    vault::Buffer output;string plain;
    if(visual){
        require(obj==portable(obj.at("prefs"))&&!obj.at("prefs").empty());plain=obj.dump(2);
    }else{
        validate(obj);require(vault::seal(filePurpose,obj,output));
    }
    const void* bytes=visual?static_cast<const void*>(plain.data()):output.data.pbData;
    auto length=visual?DWORD(plain.size()):output.data.cbData;
    // Never truncate an existing document, even after a selection race.
    Handle file{CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr)};
    require(file.value&&file.value!=INVALID_HANDLE_VALUE);
    DWORD written{};
    require(WriteFile(file.value,bytes,length,&written,nullptr)&&
        written==length&&FlushFileBuffers(file.value));
}
J readFile(const wstring& path,bool visual=false){
    require(fileLocation(path,visual));
    Handle file{CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr)};
    BY_HANDLE_FILE_INFORMATION info{};
    require(file.value&&file.value!=INVALID_HANDLE_VALUE&&GetFileType(file.value)==FILE_TYPE_DISK&&
        GetFileInformationByHandle(file.value,&info)&&!(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&
        info.nFileSizeHigh==0&&info.nFileSizeLow>0&&info.nFileSizeLow<=(visual?16384:vault::maximum));
    std::vector<BYTE> bytes(info.nFileSizeLow);DWORD got{};
    require(ReadFile(file.value,bytes.data(),info.nFileSizeLow,&got,nullptr)&&got==info.nFileSizeLow);
    if(visual){
        auto parsed=J::parse(bytes,[](int depth,J::parse_event_t,J&){require(depth<10);return true;},false);
        require(parsed==portable(parsed.at("prefs")));return parsed;
    }
    auto result=vault::unseal(filePurpose,bytes);validate(result);return result;
}
wstring choose(bool writing,bool visual=false){
    wchar_t file[MAX_PATH]{};
    if(writing){
        SYSTEMTIME tm{};GetLocalTime(&tm);
        swprintf_s(file,visual?L"Airkeep-Layout-%04d%02d%02d-%02d%02d%02d.json":L"Airkeep-%04d%02d%02d-%02d%02d%02d.pulse",tm.wYear,tm.wMonth,tm.wDay,tm.wHour,tm.wMinute,tm.wSecond);
    }
    OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=window;dialog.lpstrFilter=visual?L"Airkeep · JSON\0*.json\0":L"Airkeep\0*.pulse\0";
    dialog.lpstrFile=file;dialog.nMaxFile=MAX_PATH;dialog.lpstrDefExt=visual?L"json":L"pulse";
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_NODEREFERENCELINKS|OFN_DONTADDTORECENT|
        (writing?0:OFN_FILEMUSTEXIST);
    if(writing?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog))return file;
    return {};
}
// An interrupted transaction can only restore values still equal to one of
// the two approved states. Never overwrite third-party changes on restart.
constexpr std::array names={uiKey,modes::storage,ruleKey,flow::seqKey,studio::storage,startupKey};
constexpr std::array sections={"ui","profiles","rules","queue","board","apps"};
#include "installation_copy.hpp"
// An appearance-only restore must not reset timers, sign-in or the running
// queue. On a cold restart a restored sign-in rule still has its first tick.
void syncMemory(const J& obj,const J& from,bool undo=false){
    if(obj.at("rules")!=from.at("rules")){
        rules=obj.at("rules");if(!undo)initial=false;
        nextRule=0;
    }
    if(obj.at("queue")!=from.at("queue")){
        flow::steps=obj.at("queue");flow::outcome.clear();
    }
    if(obj.at("apps")!=from.at("apps"))startup=obj.at("apps");
    for(auto& [k,part]:obj.at("plans").items()){
        if(part==from.at("plans").at(k))continue;
        auto host=wide(k);
        if(!runtimes.contains(host))continue;
        auto& rt=runtimes.at(host);
        auto p=Policy::decode(host,wide(part.at("policy")));
        if(rt.config.encode()==p.encode())continue;
        bool disarm=rt.config.keep&&!p.keep;
        rt.config=p;
        if(disarm&&!rt.paused()){rt.armed=false;rt.lease.reset();rt.state=Run::Idle;}
    }
    if(obj.at("profiles")!=from.at("profiles")){
        modes::data=obj.at("profiles");modes::rawState=stored(modes::storage);
        modes::blockedSince=0;
    }
}
int recovered=0;
std::set<string> conflicts;
string receipt;
string signature(const J& transaction){
    auto blob=dump(transaction);
    wstring parts;
    for(size_t startAt=0;startAt<blob.size();startAt+=512*1024){
        auto piece=flow::digest(blob.substr(startAt,512*1024));
        require(piece.size()==64);parts+=piece;
    }
    return utf(flow::digest(parts));
}
DWORD presence(){
    DWORD presentMask=0;
    for(size_t i=0;i<names.size();++i)
        if(!stored(names[i]).empty())presentMask|=1u<<i;
    for(size_t i=0;i<fields.size();++i)
        if(setting(fields[i],0)==setting(fields[i],1))presentMask|=1u<<(i+names.size());
    return presentMask;
}
// Roll back each independent value only if it still contains the proposed
// change. A later UI edit must not leave the proposed queue armed on boot.
// The journal stays available until conflicts are resolved or acknowledged.
bool rewind(const J& transaction){
    conflicts.clear();receipt.clear();
    try{
        const auto& before=transaction.at("before");const auto& after=transaction.at("after");
        validate(before);validate(after);
        require(before.at("plans").size()==after.at("plans").size());
        auto restored=after;
        const DWORD existed=transaction.value("present",0u);
        for(size_t i=0;i<names.size();i++){
            auto& prev=before.at(sections[i]);auto& next=after.at(sections[i]);
            if(prev==next)continue;
            auto textValue=stored(names[i]);
            if(textValue.empty()){
                if(existed&(1u<<i))conflicts.insert(sections[i]);
                continue;
            }
            J recorded=J::parse(utf(textValue),nullptr,false);
            if(recorded==prev)continue;
            if(recorded!=next){conflicts.insert(sections[i]);continue;}
            auto oldValue=dump(prev);
            if(transaction.contains("originalText")&&transaction.at("originalText").contains(sections[i])){
                const auto& exact=transaction.at("originalText").at(sections[i]).get_ref<const string&>();
                require(J::parse(exact,nullptr,false)==prev);
                oldValue=wide(exact);
            }
            storeText(names[i],oldValue);require(stored(names[i])==oldValue);
            restored[sections[i]]=prev;
        }
        for(size_t i=0;i<fields.size();i++){
            auto& prev=before.at("flags")[i];auto& next=after.at("flags")[i];
            if(prev==next)continue;
            const auto x=setting(fields[i],0);
            if(x!=setting(fields[i],1)){
                if(existed&(1u<<(i+names.size())))conflicts.insert("flags");
                continue;
            }
            if(prev==x)continue;
            if(next!=x){conflicts.insert("flags");continue;}
            auto n=prev.get<DWORD>();remember(fields[i],n);require(setting(fields[i],n^1)==n);
        }
        for(auto& [k,part]:before.at("plans").items()){
            const auto& target=after.at("plans").at(k);
            if(part==target)continue;
            auto host=wide(k),field=L"Runtime/"+host,value=stored(field);
            if(value==policyValue(part))continue;
            const auto disk=center::disk(host);
            if(value!=policyValue(target)||part.at("id")!=target.at("id")||
               !disk.contains("identity")||disk.at("identity")!=part.at("id")){
                conflicts.insert("plans");continue;
            }
            storeText(field,policyValue(part));require(stored(field)==policyValue(part));
            restored.at("plans")[k]=part;
        }
        syncMemory(restored,after,true);
        if(!conflicts.empty()){
            receipt=signature(transaction);
            require(receipt.size()==64);
            return false;
        }
        return vault::put(pendingKey,J::object());
    }
#ifdef PULSE_TEST
    catch(const std::exception& e){fprintf(stderr,"Rewind failed %s\n",e.what());return false;}
#endif
    catch(...){return false;}
}
void recover(){
    if(IsUserAnAdmin()||!vault::present(pendingKey))return;
    try{
        agent::Guard lock;
        auto transaction=vault::get(pendingKey);
        if(transaction.is_object()&&transaction.empty())return;
        recovered=rewind(transaction)?1:-1;
    }catch(...){recovered=-1;}
}
void keepCurrent(){
    require(!IsUserAnAdmin()&&recovered<0&&!conflicts.empty()&&receipt.size()==64);
    require(approve(tr(
        L"Keep the newer settings and finish recovery? Only the interrupted import record will be cleared. The private copy from before the import stays available.",
        L"Оставить более новые настройки и завершить восстановление? Удалится только запись прерванного импорта. Личная копия до импорта сохранится.")));
    agent::Guard lock;
    auto pendingCopy=vault::get(pendingKey);
    require(pendingCopy.is_object()&&signature(pendingCopy)==receipt&&
        vault::get(stash)==pendingCopy.at("before"));
    require(vault::put(pendingKey,J::object()));
    recovered=2;receipt.clear();conflicts.clear();
}
#ifdef PULSE_TEST
int failAfter=-1,exitAfter=-1;
void checkpoint(int index){
    if(exitAfter==index)ExitProcess(170+index);
    if(failAfter==index)throw std::runtime_error("test interruption");
}
#endif
void write(const J& original,const J& next){
    validate(next);validate(original);
    auto check=vault::get(pendingKey);
    require(!vault::present(pendingKey)||(check.is_object()&&check.empty()));
    J transaction={{"before",original},{"after",next},{"present",presence()}};
    // Keep unusual formatting and key order from older clients. Most values
    // already use canonical JSON and need no extra space in the journal.
    for(size_t i=0;i<names.size();++i){
        const auto& prev=original.at(sections[i]);
        if(prev==next.at(sections[i]))continue;
        auto value=stored(names[i]);
        if(value.empty()||value==dump(prev))continue;
        auto raw=utf(value);
        require(J::parse(raw,nullptr,false)==prev);
        transaction["originalText"][sections[i]]=std::move(raw);
    }
    require(vault::put(stash,original)&&vault::get(stash)==original);
    require(vault::put(pendingKey,transaction));
#ifdef PULSE_TEST
    checkpoint(8);
#endif
    try{
        for(size_t i=0;i<names.size();i++){
            const auto& part=next.at(sections[i]);
            if(part==original.at(sections[i]))continue;
            auto textValue=stored(names[i]);require(textValue.empty()||J::parse(utf(textValue),nullptr,false)==original.at(sections[i]));
            storeText(names[i],dump(part));require(stored(names[i])==dump(part));
#ifdef PULSE_TEST
            checkpoint(int(i));
#endif
        }
        for(size_t i=0;i<fields.size();i++)if(next.at("flags")[i]!=original.at("flags")[i]){
            require(original.at("flags")[i]==setting(fields[i],fallbacks[i]));
            auto n=next.at("flags")[i].get<DWORD>();remember(fields[i],n);require(setting(fields[i],n^1)==n);
        }
#ifdef PULSE_TEST
        checkpoint(6);
#endif
        for(auto& [k,part]:next.at("plans").items()){
            auto& prev=original.at("plans").at(k);
            if(prev==part)continue;
            auto host=wide(k),field=L"Runtime/"+host;
            require(prev.at("id")==part.at("id")&&center::disk(host).at("identity")==part.at("id"));
            require(stored(field)==policyValue(prev));
            storeText(field,policyValue(part));require(stored(field)==policyValue(part));
        }
#ifdef PULSE_TEST
        checkpoint(7);
#endif
        require(vault::put(pendingKey,J::object()));
#ifdef PULSE_TEST
        checkpoint(9);
#endif
    }catch(...){
        recovered=rewind(transaction)?1:-1;
        throw;
    }
    syncMemory(next,original);recovered=0;
}
struct Stage{
    J proposed,base;
    string id;
    bool local{};
    ULONGLONG until{};
    J review(J candidate,bool personal){
        auto original=capture();
        validate(candidate);validate(original);matchTargets(candidate,original);
        local=personal;proposed=std::move(candidate);base=std::move(original);
        id=connections::newId();until=GetTickCount64()+120000;
        return {{"token",id},{"local",local},{"before",base.at("rules").size()},{"after",proposed.at("rules").size()},
            {"plans",proposed.at("plans").size()},{"apps",proposed.at("apps").size()},
            {"startupChanged",base.at("plans")!=proposed.at("plans")||base.at("apps")!=proposed.at("apps")},
            {"queue",proposed.at("queue").size()},{"profiles",proposed.at("profiles").at("profiles").size()},
            {"boardChanged",base.at("board")!=proposed.at("board")||base.at("rules")!=proposed.at("rules")||base.at("queue")!=proposed.at("queue")},
            {"appearanceChanged",base.at("ui")!=proposed.at("ui")||base.at("flags")!=proposed.at("flags")},
            {"profilesChanged",base.at("profiles")!=proposed.at("profiles")}};
    }
    void apply(const J& j){
        require(!IsUserAnAdmin()&&!id.empty()&&j.at("token")==id&&GetTickCount64()<until&&
                !modes::blocked()&&modes::temporary<0&&queue.empty()&&pendingApps.empty()&&!setup.step&&!diagnosis::trial.active()&&!console::active());
        require(base==capture());validate(proposed);
        auto next=proposed;
        wstring details=local?tr(L"Restore this private copy? Existing profiles, rules and queue will be replaced.",
            L"Восстановить личную копию? Текущие профили, правила и очередь будут заменены."):
            tr(L"Apply the imported interface settings?",L"Применить импортированные настройки интерфейса?");
        details+=tr(L"\nThe previous state will be saved locally.",L"\nПрежнее состояние будет сохранено локально.");
        if(local){
            planPreview(next,base,details);verifyApps(next,details);
            auto& adjusted=next["profiles"];adjusted["rev"]=modes::data.at("rev").get<int>()+1;
            auto& board=next["board"];
            if(!board.empty())board["token"]=base.at("board").value("token",0ull)+1;
            if(rules!=next.at("rules"))editRules({{"rules",next.at("rules")},{"base",rules}},&details);
            if(flow::steps!=next.at("queue"))flow::save({{"steps",next.at("queue")},{"old",flow::steps}},&details);
            details+=wstring(L"\n")+tr(L"Active profile · ",L"Активный профиль · ")+wide(adjusted.at("profiles").at(adjusted.at("active").get<int>()).at("name"));
        }
        require(approve(details));
        agent::Guard lock;require(base==capture());
        write(base,next);*this={};
    }
} stage;
void expire(ULONGLONG now){if(stage.until&&now>=stage.until)stage={};}
J state(){
    return {{"result",recovered},{"previous",vault::present(stash)},{"available",!IsUserAnAdmin()},
        {"conflicts",conflicts},{"canKeep",recovered<0&&!receipt.empty()&&!conflicts.empty()}};
}
void handle(const J& j){
    auto op=j.value("op","");
    require(!IsUserAnAdmin());
    if(op=="keep"){
        keepCurrent();stage={};send({{"recovery",state()},{"recoveryKept",true}});return;
    }
    if(op=="portable"){
        const auto obj=portable(load(uiKey,J::object()));
        auto path=choose(true,true);if(path.empty())return;
        writeFile(path,obj,true);require(readFile(path,true)==obj);
        notice(tr(L"Interface layout saved",L"Настройки интерфейса сохранены"));return;
    }
    if(op=="cancel"){stage={};return;}
    if(op=="export"){
        auto exportData=capture();validate(exportData);
        auto selectedPath=choose(true);if(selectedPath.empty())return;
        writeFile(selectedPath,exportData);
        require(readFile(selectedPath)==exportData);
        notice(tr(L"Private copy saved and verified",L"Личная копия сохранена и проверена"));return;
    }
    require(recovered>=0);
    if(op=="apply"){
        bool restoreNative=stage.local;stage.apply(j);
        if(restoreNative){
            prefs=Preferences{};prefs.read(hasController(),profile);
            russian=setting(L"Russian",0)==1;compact=setting(L"Compact",1)==1;
            display.hover=option(L"HoverDelay",1);display.scan=option(L"InventoryInterval",1);
            display.fullscreen=setting(L"HideFullscreen",1)!=0;
            bell::init();registerModes();dismiss();locateStrip();drawStrip();
            modes::holdManual(GetTickCount64(),60);modes::publish();modes::status();
        }
        auto response=studio::state();response["init"]=load(uiKey,J::object());response["version"]=PULSE_VERSION;
        updateAppearance(response.at("init"));
        response["recovery"]=state();response["config"]=configuration();response["page"]=4;response["restoredSettings"]=true;
        send(response);return;
    }
    J proposed;
    if(op=="previous")proposed=vault::get(stash);
    else if(op=="import"){
        auto path=choose(false);if(path.empty())return;
        proposed=readFile(path);
    }else if(op=="appearance"){
        auto path=choose(false,true);if(path.empty())return;
        proposed=appearance(readFile(path,true),capture());
    }
    else require(false);
    send({{"recoveryReview",stage.review(std::move(proposed),op!="appearance")}});
}
} // namespace rescue
