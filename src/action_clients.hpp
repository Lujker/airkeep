// An action key is a capability for the local stdio endpoint. The Windows
// account is still the trust boundary. No secrets go in argv, settings JSON,
// a workflow, a proposal envelope or an audit record.
namespace clients {
namespace scope=connections::scope;
constexpr auto variable=L"AIRKEEP_ACTION_KEY";
string verifier(const string& raw){
    require(raw.size()==68&&raw.starts_with("aka_")&&raw.find_first_not_of("0123456789abcdef",4)==string::npos);
    auto hash=utf(flow::digest(wide(raw)));require(hash.size()==64);return hash;
}
string fromEnvironment(){
    wchar_t buffer[96]{};
    auto len=GetEnvironmentVariableW(variable,buffer,96);
    SetEnvironmentVariableW(variable,nullptr);
    auto raw=len==68?utf(wstring(buffer,len)):"";
    SecureZeroMemory(buffer,sizeof(buffer));
    auto hash=verifier(raw);
    SecureZeroMemory(raw.data(),raw.size());
    return hash;
}
J database(){
    require(!IsUserAnAdmin());
    if(!vault::present(scope::key)){
        require(setting(scope::personal,0)==0);
        return {{"profiles",J::object()},{"audit",J::array()},{"revision",""}};
    }
    auto db=vault::get(scope::key);
    require(db.is_object()&&db.at("profiles").is_object()&&db.at("profiles").size()<=12&&
        db.at("audit").is_array()&&db.at("audit").size()<=64&&connections::idOK(db.at("revision")));
    return db;
}
J identity(const string& hash){
    require(draftsEnabled()&&hash.size()==64);
    auto db=database();
    auto id=letterbox::lookup(db,hash);
    J owner=db.at("profiles").at(id);
    owner.erase("hash");owner["id"]=id;return owner;
}
J eligible(){
    J result=J::array();
    auto targets=connections::catalog();
    for(auto& target:targets){
        if(!connections::interactiveKind(target.at("kind"))||target.at("agent")!=true||target.at("enabled")!=true)continue;
        J actions=J::array();
        for(const auto& item:target.at("controls"))
            if(connections::agentControl(item))actions.push_back(item);
        if(!actions.empty())result.push_back({{"id",target.at("id")},{"label",target.at("label")},
            {"kind",target.at("kind")},{"controls",std::move(actions)}});
    }
    return result;
}
// Only the local settings view gets the human labels. The RPC projection is
// separately filtered in connections::catalog(true).
J info(const J& db){
    auto local=eligible();
    J result={{"clients",J::array()},{"audit",db.at("audit")},{"revision",db.at("revision")},
              {"locked",scope::locked()},{"targets",std::move(local)}};
    for(auto& [id,it]:db.at("profiles").items()){
        auto visible=it;visible.erase("hash");visible.erase("revision");visible["id"]=id;
        result["clients"].push_back(std::move(visible));
    }
    return result;
}
void save(J& db,const string& id,const string& op){
    db["revision"]=connections::newId();
    letterbox::audit(db,id,op,graphs::now());
    require(vault::put(scope::key,db));
    remember(scope::personal,1);require(setting(scope::personal,0)==1);
}
J manage(const J& request){
    Guard lock;
    auto db=database();auto& profiles=db.at("profiles");
    auto op=request.at("op").get<string>(),id=request.value("id","");
    require(request.at("before")==db.at("revision"));
    const bool create=op=="add",edit=op=="rights",rotate=op=="rotate";
    string raw;
    if(create){
        require(id.empty()&&profiles.size()<12);
        string name=letterbox::safe(request.at("name"),64);
        require(name!="[hidden]"&&name.find_first_of("\t\n")==string::npos&&connections::plain(name,64));
        for(auto& other:profiles)require(other.at("name")!=name);
        id=connections::newId();
        profiles[id]={{"name",name}};
    }else require(profiles.contains(id));
    auto& owner=profiles[id];
    wstring question=wide(owner.at("name"))+L" · MCP\n";
    if(create||edit){
        require(draftsEnabled());
        auto& grants=request.at("grants");
        require(grants.is_object()&&grants.size()<=48&&request.at("propose").is_boolean()&&request.at("explore").is_boolean());
        const bool explore=request.at("explore"),propose=request.at("propose");
        const bool navigate=request.value("navigate",false);
        require((!navigate||explore)&&(!grants.empty()||explore));
        auto targets=eligible();
        size_t count=0,writes=0;
        question+=propose?tr(L"Allow local drafts for review",L"Предлагать черновики для проверки"):tr(L"Read and validate only",L"Только чтение и проверка");
        if(explore)question+=tr(L"\nReceive a temporary list of controls only when you share it.",L"\nПолучать временный список элементов только с вашего отдельного разрешения.");
        if(navigate)question+=tr(L"\nExplore sections only after a separate timed grant. Pages and tabs may change state.",
            L"\nОткрывать разделы только с отдельным временным разрешением. Страницы и вкладки могут менять состояние.");
        for(auto& [targetId,actions]:grants.items()){
            require(actions.is_array()&&!actions.empty()&&actions.size()<=48);
            auto it=std::find_if(targets.begin(),targets.end(),[&](const auto& t){return t.at("id")==targetId;});
            require(it!=targets.end());
            std::set<string> seen;
            for(auto& action:actions){
                require(action.is_string()&&seen.insert(action.get<string>()).second);
                auto& item=connections::control(*it,action);
                require(connections::agentControl(item));
                ++count;
                if(!connections::readOnly(item.at("op")))++writes;
                question+=L"\n · "+wide(it->at("label"))+L" / "+wide(item.at("label"))+L" · "+connections::actionLabel(item.at("op"));
            }
        }
        require(count<=96);
        question+=L"\n\n"+wstring(tr(L"Actions that can change data when run locally · ",L"Изменяющих действий при локальном запуске · "))+to_wstring(writes);
        question+=tr(L"\nThe agent cannot run these actions.",L"\nАгент не сможет самостоятельно запустить эти действия.");
        if(!scope::locked())question+=tr(L"\nThis switches website and app access to personal keys, even after the last key is revoked.",
            L"\nДоступ к сайтам и окнам перейдёт на личные ключи и останется таким даже после отзыва последнего ключа.");
        owner["grants"]=grants;owner["propose"]=propose;owner["explore"]=explore;owner["navigate"]=navigate;
    }else if(rotate){
        require(draftsEnabled());
        question+=tr(L"Replace the key and stop the old connection?",L"Заменить ключ и отключить старое подключение?");
    }else{
        require(op=="revoke");
        question+=tr(L"Revoke the key and pending access?",L"Отозвать ключ и доступ к сеансу?");
    }
    require(approve(question));
    if(create||rotate){
        raw="aka_"+connections::newId().substr(1)+connections::newId().substr(1);
        owner["hash"]=verifier(raw);
    }
    if(op=="revoke")profiles.erase(id);
    else owner["revision"]=connections::newId();
    save(db,id,op);
    auto result=info(db);
    if(!raw.empty()){result["issued"]=raw;result["client"]=id;}
    return result;
}
} // namespace clients
