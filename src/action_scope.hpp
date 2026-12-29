// Called from the connection catalog and every MCP reference resolution.
// A scoped identity belongs to one synchronous RPC (or local draft recheck).
// The legacy endpoint loses browser/app access when an owner opts in, even
// after the final key is revoked. Deleting a client must never broaden access.
namespace scope {
constexpr auto key=L"ActionClients.v1",personal=L"PersonalActions.v1";
thread_local const J* active{};
struct Binding {
    const J* prior{active};
    explicit Binding(const J& row){active=&row;}
    ~Binding(){active=prior;}
    Binding(const Binding&)=delete;
    Binding& operator=(const Binding&)=delete;
};
bool locked(){
    return setting(personal,0)!=0||vault::present(key)||setting(L"AgentAccess.v1",0)==3;
}
string revision(){
    return active?active->at("revision").get<string>():locked()?"keyed":"";
}
bool allows(const string& id,const J& action,bool legacyBlocked){
    if(!agentControl(action))return false;
    if(!active)return !legacyBlocked;
    const auto& grants=active->at("grants");
    if(!grants.contains(id))return false;
    const auto& list=grants.at(id);
    return list.is_array()&&std::find(list.begin(),list.end(),action.at("id"))!=list.end();
}
} // namespace scope
