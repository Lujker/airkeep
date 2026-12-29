// Included from desktop.hpp, only in the monitor. No administrator helper,
// console scripts, writes from MCP or guessed plans on Modern Standby devices.
namespace airpower {
struct Scheme {
    GUID id{};
    wstring name;
    string kind;
    bool operator==(const Scheme& s)const{
        return IsEqualGUID(id,s.id)&&name==s.name&&kind==s.kind;
    }
};
struct Catalog {
    std::vector<Scheme> rows;
    int selected=-1;
    bool valid()const{return selected>=0&&size_t(selected)<rows.size();}
    bool operator==(const Catalog&)const=default;
    // HTML collapses spaces. Avoid offering a change or an undo the user
    // cannot identify from the names in the selection and confirmation.
    static wstring displayed(const wstring& value){
        wstring clean;
        bool space=false;
        for(wchar_t c:value){
            if(iswspace(c)||c==0x00a0){space=true;continue;}
            if(space&&!clean.empty())clean+=L' ';
            clean+=c;space=false;
        }
        return clean;
    }
    bool distinct(const Scheme& item)const{
        auto name=displayed(item.name);
        if(name.empty())return false;
        int matches=0;
        for(const auto& row:rows){
            auto other=displayed(row.name);
            if(CompareStringOrdinal(name.c_str(),-1,other.c_str(),-1,TRUE)==CSTR_EQUAL&&++matches>1)return false;
        }
        return matches==1;
    }
};
Catalog windowsPlans(){
    GUID* active=nullptr;
    auto code=PowerGetActiveScheme(nullptr,&active);
    GUID picked{};
    if(active){picked=*active;LocalFree(active);}
    if(code!=ERROR_SUCCESS||IsEqualGUID(picked,GUID_NULL))return {};
    Catalog out;
    for(ULONG n=0;n<64;++n){
        GUID id{};DWORD bytes=sizeof(id);
        auto result=PowerEnumerate(nullptr,nullptr,nullptr,ACCESS_SCHEME,n,reinterpret_cast<PUCHAR>(&id),&bytes);
        if(result==ERROR_NO_MORE_ITEMS)return out;
        if(result!=ERROR_SUCCESS||bytes!=sizeof(id)||IsEqualGUID(id,GUID_NULL))return {};
        wchar_t label[256]{};bytes=sizeof(label);
        if(PowerReadFriendlyName(nullptr,&id,nullptr,nullptr,reinterpret_cast<PUCHAR>(label),&bytes)!=ERROR_SUCCESS||
           !bytes||bytes>sizeof(label)||bytes%sizeof(wchar_t)||!label[0])continue;
        wstring name(label,wcsnlen_s(label,bytes/sizeof(wchar_t)));
        if(std::any_of(name.begin(),name.end(),[](wchar_t c){return c<32||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069);}))continue;
        if(IsEqualGUID(id,picked))out.selected=int(out.rows.size());
        string kind=IsEqualGUID(id,GUID_TYPICAL_POWER_SAVINGS)?"balanced":
            IsEqualGUID(id,GUID_MAX_POWER_SAVINGS)?"save":IsEqualGUID(id,GUID_MIN_POWER_SAVINGS)?"fast":"custom";
        out.rows.push_back({id,std::move(name),std::move(kind)});
    }
    return {};
}
struct Session {
    Catalog cached;
    std::optional<Scheme> original,applied;
    unsigned revision{};
    bool undoable()const{
        return cached.valid()&&applied&&original&&cached.rows[cached.selected]==*applied&&
            std::find(cached.rows.begin(),cached.rows.end(),*original)!=cached.rows.end()&&
            cached.distinct(*applied)&&cached.distinct(*original);
    }
    J refresh(Catalog next,string status={}){
        cached=std::move(next);
        if(!undoable()){original.reset();applied.reset();}
        if(!++revision)++revision;
        J entries=J::array();
        if(cached.valid()){
            const bool known=cached.distinct(cached.rows[cached.selected]);
            for(const auto& item:cached.rows)
                entries.push_back({{"name",utf(item.name)},{"kind",item.kind},{"selectable",known&&cached.distinct(item)}});
        }
        if(!cached.valid())status="unavailable";
        return {{"rows",std::move(entries)},{"selected",cached.selected},{"revision",revision},{"code",std::move(status)},
                {"restore",undoable()?utf(original->name):string{}}};
    }
    template<class Get,class Set,class Ask>
    J act(const J& input,Get get,Set set,Ask ask){
        string op=input.at("op").get<string>();
        auto now=get();
        if(op=="read")return refresh(std::move(now));
        if((op!="choose"&&op!="restore")||!cached.valid()||now!=cached||input.at("revision")!=revision)
            return refresh(std::move(now),"changed");
        const auto from=now.rows[now.selected];
        const bool undo=op=="restore";
        if(undo&&!undoable())return refresh(std::move(now),"changed");
        int index=undo?int(std::find(now.rows.begin(),now.rows.end(),*original)-now.rows.begin()):
            input.at("index").is_number_integer()&&input.at("index")>=0&&input.at("index")<64?
                input.at("index").get<int>():-1;
        if(index<0||size_t(index)>=now.rows.size()||index==now.selected)return refresh(std::move(now),"changed");
        const auto desired=now.rows[index];
        if(!now.distinct(from)||!now.distinct(desired))
            return refresh(std::move(now),"ambiguous");
        // Real confirmations are replayed by the trusted window dispatcher.
        // Capture the exact plan names and recheck identity after the prompt.
        if(!ask(from,desired))return refresh(std::move(now),"cancelled");
        auto fresh=get();
        if(fresh!=now)return refresh(std::move(fresh),"changed");
        if(!set(desired.id))return refresh(get(),"denied");
        auto seen=get();
        if(!seen.valid()||seen.rows[seen.selected]!=desired)return refresh(std::move(seen),"changed");
        if(undo||original==desired){original.reset();applied.reset();}
        else{if(!original)original=from;applied=desired;}
        return refresh(std::move(seen),undo?"restored":"applied");
    }
};
Session session;
void handle(const J& request){
    auto answer=session.act(request,windowsPlans,
        [](GUID id){return PowerSetActiveScheme(nullptr,&id)==ERROR_SUCCESS;},
        [](const Scheme& from,const Scheme& desired){
            return approve(wstring(tr(L"Change Windows power plan?",L"Сменить схему электропитания Windows?"))+
                L"\n\n"+from.name+L" → "+desired.name+
                tr(L"\n\nThe change persists after you exit Airkeep and can affect heat, battery life and sleep. You can switch back in Windows.",
                   L"\n\nИзменение останется после выхода из Airkeep. Возможны изменения нагрева, времени работы от батареи и перехода в сон. Вернуть схему можно и в Windows."));
        });
    SYSTEM_POWER_STATUS status{};
    if(GetSystemPowerStatus(&status)){
        if(status.ACLineStatus<=1)answer["ac"]=status.ACLineStatus==1;
        if(status.BatteryLifePercent<=100&&!(status.BatteryFlag&128))answer["battery"]=status.BatteryLifePercent;
    }
    send({{"localPower",std::move(answer)}});
}
}