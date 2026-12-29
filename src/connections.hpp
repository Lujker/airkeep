// Capability records stay local to this Windows profile. A workflow contains
// only opaque IDs and the non-secret text/template explicitly written by its author.
namespace connections {
using center::require;
constexpr auto dbKey=L"Targets.v1";
bool oneOf(const string& s,std::initializer_list<const char*> names){
    return std::any_of(names.begin(),names.end(),[&](const char* n){return s==n;});
}
bool plain(const string& s,size_t limit){
    return s.size()<=limit&&std::none_of(s.begin(),s.end(),[](unsigned char c){return c<32||c==127;});
}
// The same symbol grammar is used by graph outputs, the local data permission
// and templates. A connection never takes a variable from an unlisted source.
bool symbol(const string& id){
    return !id.empty()&&id.size()<=24&&id.front()!='_'&&!(id.front()>='0'&&id.front()<='9')&&
        id.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_")==string::npos;
}
using Names=std::set<string>;
bool fieldNames(const string& fields,Names& names){
    if(fields.empty())return true;
    if(!plain(fields,320))return false;
    size_t i=0;
    for(;;){
        auto end=fields.find(',',i);
        auto part=fields.substr(i,end-i);
        auto from=part.find_first_not_of(' ');
        if(from==string::npos)return false;
        auto name=part.substr(from,1+part.find_last_not_of(' ')-from);
        if(!symbol(name)||!names.insert(name).second)return false;
        if(end==string::npos)return true;
        i=end+1;
    }
}
template<class F> string substitute(const string& body,F read){
    string out;
    for(size_t i=0;i<body.size();){
        auto end=body[i]=='{'?body.find('}',i):string::npos;
        if(end!=string::npos&&end>i+1){
            auto field=body.substr(i+1,end-i-1);
            if(field.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789")==string::npos){
                require(symbol(field));
                out+=read(field);i=end+1;continue;
            }
        }
        out+=body[i++];
    }
    require(out.size()<=8192);return out;
}
J jsonBody(const string& data);
void preflight(const J& row,const string& fields){
    Names granted;require(fieldNames(fields,granted));
    auto testPayload=substitute(row.value("payload",""),[&](const string& field){
        require(granted.contains(field));return "0";
    });
    require(row.at("kind")!="http"||testPayload.empty()||!jsonBody(testPayload).is_discarded());
}
bool idOK(const string& id){
    return id.size()==33&&id[0]=='c'&&id.find_first_not_of("0123456789abcdef",1)==string::npos;
}
string newId(){
    std::array<unsigned char,16> b{};
    require(!BCryptGenRandom(nullptr,b.data(),ULONG(b.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    string id="c";for(auto c:b)id+=std::format("{:02x}",c);
    return id;
}
J records(){
    if(!vault::present(dbKey))return J::object();
    auto data=vault::get(dbKey);
    require(data.is_object()&&data.size()<=48);
    return data;
}
std::vector<string> targets(const J& row){
    std::vector<string> ids{row.at("connection").get<string>()};
    if(row.contains("channels")){
        auto& additional=row.at("channels");
        require(row.at("kind")=="channel"&&additional.is_array()&&additional.size()<=3);
        for(auto& id:additional)ids.push_back(id.get<string>());
    }
    require(std::set<string>(ids.begin(),ids.end()).size()==ids.size());
    for(auto& id:ids)require(idOK(id));
    return ids;
}
bool interactiveKind(const string& kind){return kind=="browser"||kind=="desktop";}
bool readOnly(const string& op){return oneOf(op,{"open","wait","read","rows","sum","minimum","maximum","snapshot","checked"});}
bool forAgentAction(const string& op){return !oneOf(op,{"assist","file","snapshot"});}
bool agentControl(const J& item){
    return forAgentAction(item.at("op"))&&!item.value("agentHidden",false);
}
#include "action_scope.hpp"
bool validControl(const J& action,bool writeAccess,bool desktop){
    const auto op=action.at("op").get<string>(),selector=action.value("selector",""),input=action.value("input","");
    const bool prompt=action.contains("ask");
    if(!airinputs::allowed(action)||!idOK(action.at("id"))||!plain(action.at("label"),80)||action.at("label")==""||
        !plain(selector,320)||!plain(input,512)||(!writeAccess&&!readOnly(op)))return false;
    if(action.contains("repaired")&&(!action.at("repaired").is_boolean()||action.value("match","").empty()))return false;
    if(action.contains("match")&&(!action.at("match").is_string()||!plain(action.at("match"),120)))return false;
    if(action.contains("route")&&op!="navigate")return false;
    if(action.contains("condition")!=action.contains("waitSeconds"))return false;
    if(action.contains("condition")&&(!action.at("condition").is_string()||!action.at("waitSeconds").is_number_integer()||
        action.at("waitSeconds")<1||action.at("waitSeconds")>120||
        !pulse::interactive::allowedCondition(op,action.at("condition"),action.at("waitSeconds").get<unsigned>())))return false;
    if(action.contains("pauseBefore")&&(!desktop||!action.at("pauseBefore").is_number_integer()||
        action.at("pauseBefore")<1||action.at("pauseBefore")>600))return false;
    if(action.contains("delay")&&(desktop||!action.at("delay").is_number_integer()||action.at("delay")<0||action.at("delay")>60))return false;
    if(op=="navigate")return !desktop&&!selector.empty()&&input.empty()&&!action.value("match","").empty()&&
        pulse::interactive::sectionPath(action.value("route",""));
    if(desktop){
        int type=action.value("type",0);
        if(oneOf(op,{"minimize","maximize","restore"}))return selector.empty()&&type==0&&input.empty();
        if(selector.empty()||type<=0)return false;
        if(op=="tab")return type==50019&&input.empty()&&!action.value("match","").empty();
        if(op=="fill")return type==50004&&(prompt||!input.empty());
        if(oneOf(op,{"checked","check","uncheck"}))return type==50002&&input.empty();
        if(!input.empty())return false;
        return op=="wait"||(op=="click"&&type==50000)||(op=="read"&&type==50020);
    }
    if(!oneOf(op,{"open","wait","read","rows","sum","minimum","maximum","snapshot","click","assist","file","fill","checked","check","uncheck","select"}))return false;
    if(oneOf(op,{"open","assist","snapshot"})!=selector.empty())return false;
    return (op=="fill"||op=="select")==(prompt||!input.empty());
}
bool validSession(const J& rec){
    if(rec.contains("alias")&&!symbol(rec.at("alias")))return false;
    const auto& controls=rec.at("controls");
    if(!rec.at("write").is_boolean()||!controls.is_array()||controls.empty()||controls.size()>48)return false;
    std::set<string> refs,tags,inputKeys;
    J prompts;
    for(const auto& item:controls){
        if(item.contains("agentHidden")&&!item.at("agentHidden").is_boolean())return false;
        if(item.contains("ask")){
            if(!inputKeys.insert(item.at("ask").at("key").get<string>()).second)return false;
            prompts.push_back(airinputs::schema(item.at("ask")));
        }
        if(item.contains("tag")&&(!agentControl(item)||!symbol(item.at("tag"))||!tags.insert(item.at("tag")).second))return false;
        if(!validControl(item,rec.at("write"),rec.at("kind")=="desktop")||!refs.insert(item.at("id")).second)return false;
    }
    if(!prompts.empty()&&!airinputs::related(prompts))return false;
    if(rec.at("kind")=="desktop"){
        auto file=wide(rec.at("path")),cls=wide(rec.at("windowClass"));
        return file.size()>3&&file[1]==L':'&&file[2]==L'\\'&&!cls.empty()&&cls.size()<257;
    }
    pulse::http::Endpoint e;
    return pulse::http::parse(wide(rec.at("url")),e);
}
bool validActions(const J& row){
    const auto& actions=row.at("actions");
    return (!row.contains("parameters")||airinputs::fields(row.at("parameters")))&&actions.is_array()&&!actions.empty()&&actions.size()<=20&&
        std::all_of(actions.begin(),actions.end(),[](auto& ref){return ref.is_string()&&idOK(ref);})&&
        !row.contains("payload")&&!row.contains("selector")&&!row.contains("input")&&!row.contains("url")&&!row.contains("secret");
}
const J& control(const J& rec,const J& ref){
    for(auto& c:rec.at("controls"))if(c.at("id")==ref)return c;
    throw std::invalid_argument("control");
}
// Shared across listings, workflow review and proposals. A date relation
// can refer to a local-only action several links back. Hide the entire chain.
bool sharedControl(const string& id,const J& rec,const J& item,bool legacyBlocked){
    const auto& controls=rec.at("controls");
    const auto* at=&item;
    for(size_t n=0;n<controls.size();++n){
        if(!scope::allows(id,*at,legacyBlocked))return false;
        if(!at->contains("ask")||!at->at("ask").contains("after"))return true;
        const auto& startKey=at->at("ask").at("after");
        auto prior=std::find_if(controls.begin(),controls.end(),[&](const J& c){
            return c.contains("ask")&&c.at("ask").at("key")==startKey;
        });
        if(prior==controls.end())return false;
        at=&*prior;
    }
    return false;
}
bool allowedActions(const J& rec,const J& row,bool forAgent=false){
    if(rec.at("kind")!=row.at("kind")||!validActions(row))return false;
    const bool legacyBlocked=forAgent&&!scope::active&&scope::locked();
    J expected=J::array();
    for(auto& ref:row.at("actions")){
        const auto& item=control(rec,ref);
        if(forAgent&&!sharedControl(row.at("connection"),rec,item,legacyBlocked))return false;
        if(item.contains("ask")&&!airinputs::append(expected,airinputs::schema(item.at("ask"))))return false;
    }
    return airinputs::matches(expected,row);
}
bool handles(const string& kind){return kind=="http"||kind=="channel"||interactiveKind(kind);}
bool valid(const J& row){
    auto kind=row.at("kind").get<string>();
    targets(row);
    if(!handles(kind)||row.at("origin")!=""||row.at("args")!=""||row.at("machine")!=""||
       !plain(row.at("name"),256)||row.at("name")==""||!plain(row.value("payload",""),4096))return false;
    for(auto& [keyName,v]:row.items()){
        if(oneOf(keyName,{"kind","name","origin","args","machine","on","gate","skip","limit","delay","timeout","okTo","failTo","stepId","connection"}))continue;
        if(interactiveKind(kind)&&oneOf(keyName,{"actions","out","parameters"}))continue;
        if(kind=="channel"&&oneOf(keyName,{"payload","channels","severity"}))continue;
        if(kind=="http"&&oneOf(keyName,{"method","payload","expect","retries","pointer","out"}))continue;
        return false;
    }
    if(interactiveKind(kind))return validActions(row);
    if(kind=="channel")return !row.value("payload","").empty()&&oneOf(row.value("severity","info"),{"info","warning","error","silent"});
    if(row.contains("expect")&&(!row.at("expect").is_number_integer()||(row.at("expect")!=0&&(row.at("expect")<100||row.at("expect")>599))))return false;
    const int expected=row.value("expect",0);
    if(expected>=300&&expected<400)return false; // redirects always take the failure route
    auto ptr=row.value("pointer","");
    if(!ptr.empty()){
        if(!plain(ptr,128)||ptr[0]!='/'||row.at("method")=="HEAD")return false;
        try{(void)J::json_pointer(ptr);}catch(...){return false;}
    }
    if(row.contains("retries")&&(!row.at("retries").is_number_integer()||row.at("retries")<0||row.at("retries")>2))return false;
    return oneOf(row.at("method"),{"GET","HEAD","POST","PUT","PATCH","DELETE"})&&
        ((row.at("method")=="GET"||row.at("method")=="HEAD")?row.value("payload","").empty():row.value("retries",0)==0);
}
bool discordId(const string& s){
    return s.size()>=15&&s.size()<=20&&s.front()!='0'&&s.find_first_not_of("0123456789")==string::npos;
}
bool discordURL(const string& s){
    const string base="https://discord.com/api/";
    if(!s.starts_with(base))return false;
    auto path=s.substr(base.size());
    if(path.starts_with("v10/"))path.erase(0,4);
    if(!path.starts_with("webhooks/"))return false;
    auto slash=path.find('/',9);
    if(slash==string::npos||!discordId(path.substr(9,slash-9)))return false;
    auto token=path.substr(slash+1);
    return token.size()>=20&&token.size()<=200&&token.find_first_not_of(
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")==string::npos;
}
bool validRecord(const J& rec){
    auto kind=rec.at("kind").get<string>(),name=rec.at("label").get<string>();
    if(!plain(name,100)||name.empty()||!rec.at("agent").is_boolean()||!rec.at("enabled").is_boolean())return false;
    if(interactiveKind(kind))return validSession(rec);
    auto secret=rec.value("secret","");
    Names fields;
    if(!plain(secret,2048)||!fieldNames(rec.value("fields",""),fields))return false;
    if(kind=="telegram"){
        auto chat=rec.value("chat","");
        return !chat.empty()&&chat.size()<=80&&chat.find_first_not_of("@_-0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")==string::npos&&
             secret.size()>=15&&secret.find(':')!=string::npos&&secret.find_first_not_of("_-:0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")==string::npos;
    }
    pulse::http::Endpoint e;
    if(!pulse::http::parse(wide(rec.at("url")),e))return false;
    if(kind=="discord"){
        return discordURL(rec.at("url"))&&secret.empty()&&rec.value("auth","none")=="none"&&
            rec.value("header","").empty()&&rec.value("headerValue","").empty()&&rec.value("method","POST")=="POST";
    }
    if(kind=="webhook"){
        const auto textKey=rec.value("textKey","text"),levelKey=rec.value("levelKey","severity");
        auto keyAllowed=[](const string& k){return symbol(k)&&!oneOf(k,{"constructor","prototype"});};
        if(!keyAllowed(textKey)||(!levelKey.empty()&&(!keyAllowed(levelKey)||textKey==levelKey)))return false;
    }
    if(!oneOf(kind,{"webhook","http"})||!oneOf(rec.value("auth","none"),{"none","bearer","key"}))return false;
    if((rec.value("auth","none")=="none")!=secret.empty())return false;
    if(kind=="http"&&!oneOf(rec.at("method"),{"GET","POST","PUT","PATCH","DELETE","HEAD"}))return false;
    const auto header=rec.value("header",""),value=rec.value("headerValue","");
    if(!header.empty()||!value.empty()){
        const auto keyLower=wide(header);
        for(auto reserved:{L"X-HTTP-Method-Override",L"X-HTTP-Method",L"X-Method-Override",L"X-Original-URL",L"X-Rewrite-URL"})
            if(!_wcsicmp(keyLower.c_str(),reserved))return false;
        if(rec.value("auth","none")=="key"&&!_wcsicmp(keyLower.c_str(),L"X-API-Key"))return false;
        if(!header.starts_with("X-")||header.size()<3||header.size()>48||header.find_first_not_of(
            "-abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")!=string::npos||value.empty()||!plain(value,512))return false;
    }
    return true;
}
bool matches(const J& rec,const J& row){
    if(rec.at("enabled")!=true)return false;
    if(interactiveKind(row.at("kind")))return allowedActions(rec,row);
    if(row.at("kind")=="channel")return oneOf(rec.at("kind"),{"telegram","webhook","discord"});
    return rec.at("kind")=="http"&&rec.at("method")==row.at("method");
}
J visibility(const J& rec){
    J result={{"agent",rec.at("agent")},{"enabled",rec.at("enabled")},{"alias",rec.value("alias","")},{"controls",J::array()}};
    for(auto& c:rec.at("controls"))
        result["controls"].push_back(J::array({c.at("id"),c.value("tag",""),c.value("agentHidden",false)}));
    return result;
}
J catalog(bool agent=false){
    J result=J::array();
    try{
        const bool legacyBlocked=agent&&!scope::active&&scope::locked();
        auto data=records();
        for(auto& [id,rec]:data.items()){
            if(!idOK(id)||!validRecord(rec)||(agent&&(rec.at("agent")!=true||rec.at("enabled")!=true)))continue;
            J item={{"id",id},{"kind",rec.at("kind")},{"method",rec.value("method","POST")}};
            if(interactiveKind(rec.at("kind"))){
                if(rec.contains("alias"))item["alias"]=rec.at("alias");
                item["method"]=rec.at("write")==true?"interactive":"read";
                item["controls"]=J::array();
                for(auto& c:rec.at("controls")){
                    if(agent&&!sharedControl(id,rec,c,legacyBlocked))continue;
                    J ui={{"id",c.at("id")},{"op",c.at("op")}};
                    if(c.contains("tag"))ui["tag"]=c.at("tag");
                    if(c.contains("ask"))ui["parameter"]=airinputs::schema(c.at("ask"));
                    if(c.contains("delay"))ui["delay"]=c.at("delay");
                    if(c.contains("pauseBefore")){ui["delay"]=c.at("pauseBefore");ui["inSession"]=true;}
                    if(c.contains("condition")){
                        ui["condition"]=c.at("condition");ui["waitSeconds"]=c.at("waitSeconds");
                    }
                    if(!agent){
                        ui["label"]=c.at("label");
                        if(c.value("agentHidden",false))ui["agentHidden"]=true;
                    }
                    item["controls"].push_back(ui);
                }
                if(agent&&item.at("controls").empty())continue;
                if(agent&&scope::active)item["method"]=std::any_of(item.at("controls").begin(),item.at("controls").end(),
                    [](const auto& c){return !readOnly(c.at("op"));})?"interactive":"read";
            }
            if(agent&&!interactiveKind(rec.at("kind"))){
                if(scope::active)continue;
                Names fields;require(fieldNames(rec.value("fields",""),fields));
                item["fields"]=fields;
            }
            if(!agent){
                pulse::http::Endpoint e;
                if(rec.contains("url"))pulse::http::parse(wide(rec.at("url")),e);
                if(rec.at("kind")=="desktop"){
                    auto file=wide(rec.at("path"));
                    e.host=file.substr(file.find_last_of(L'\\')+1);
                }
                item.update({{"label",rec.at("label")},{"agent",rec.at("agent")},{"enabled",rec.at("enabled")},
                    {"host",rec.at("kind")=="telegram"?"api.telegram.org":utf(e.host)},{"fields",rec.value("fields","")}});
            }
            result.push_back(item);
        }
    }catch(...){}
    return result;
}
void authorize(const J& row,bool forAgent=false){
    auto data=records();
    for(auto& id:targets(row)){
        auto& rec=data.at(id);
        require(validRecord(rec)&&matches(rec,row)&&(!forAgent||rec.at("agent")==true));
        if(interactiveKind(rec.at("kind")))require(allowedActions(rec,row,forAgent));
        else {require(!forAgent||!scope::active);preflight(row,rec.value("fields",""));}
    }
}
wstring actionLabel(const string& op);
wstring describe(const J& row){
    auto data=records();wstring text;
    for(auto& id:targets(row)){
        auto& rec=data.at(id);require(validRecord(rec)&&matches(rec,row));
        if(!interactiveKind(rec.at("kind")))preflight(row,rec.value("fields",""));
        text+=L"\n   → "+wide(rec.at("label"))+L" · "+wide(rec.value("method",rec.at("kind").get<string>()));
        if(interactiveKind(rec.at("kind")))for(auto& ref:row.at("actions")){
            auto& action=control(rec,ref);
            text+=L"\n      "+actionLabel(action.at("op"))+L" · "+wide(action.at("label"));
            if(action.contains("ask"))text+=L" · "+wide(action.at("ask").at("key"))+tr(L" (this run only)",L" (на один запуск)");
        }
    }
    if(!row.value("payload","").empty())text+=L"\n   "+wide(row.at("payload"));
    return text;
}
struct Response {
    bool ok=false;
    string code="unavailable";
    int value=0;
};
using Alive=std::function<bool()>;
// A user may revoke access even while a request is waiting. Cancel only work
// referencing the disabled endpoint, never an unrelated transfer.
struct Use {
    std::vector<string> ids;
    std::atomic<bool> revoked=false;
    static inline std::mutex guard;
    static inline std::vector<std::weak_ptr<Use>> registry;
    static std::shared_ptr<Use> begin(const std::vector<string>& ids){
        auto use=std::make_shared<Use>();use->ids=ids;
        std::lock_guard lock(guard);
        std::erase_if(registry,[](auto& ref){return ref.expired();});
        registry.push_back(use);return use;
    }
    static void revoke(const string& id){
        std::lock_guard lock(guard);
        for(auto& ref:registry)if(auto p=ref.lock()){
            if(std::find(p->ids.begin(),p->ids.end(),id)!=p->ids.end())p->revoked=true;
        }
    }
};
string expand(const string& body,const J& values,const string& allow){
    Names fields;require(fieldNames(allow,fields));
    return substitute(body,[&](const string& field){
        require(fields.contains(field)&&values.contains(field));
        auto& v=values.at(field);require(v.is_number_integer()||v.is_boolean());
        return v.dump();
    });
}
J jsonBody(const string& data){
    return J::parse(data,[](int depth,J::parse_event_t,const J&){require(depth<=32);return true;},false);
}
struct Request {
    pulse::http::Endpoint target;
    wstring method,headers;
    string body;
};
Request build(const J& row,const J& rec,const J& values){
    Request req;
    require(validRecord(rec)&&matches(rec,row));
    auto kind=rec.at("kind").get<string>();
    const bool telegram=kind=="telegram";
    auto address=telegram?"https://api.telegram.org/bot"+rec.at("secret").get<string>()+"/sendMessage":rec.at("url").get<string>();
    if(kind=="discord")address+="?wait=true";
    require(pulse::http::parse(wide(address),req.target));
    req.method=kind=="http"?wide(row.at("method")):L"POST";
    auto body=expand(row.value("payload",""),values,rec.value("fields",""));
    if(kind=="http"){
        require(body.empty()||!jsonBody(body).is_discarded());
        req.body=body;
    }else{
        auto severity=row.value("severity","info");
        if(telegram){
            auto text=(severity=="warning"?"⚠ ":severity=="error"?"❗ ":"")+body;
            req.body=J{{"chat_id",rec.at("chat")},{"text",text},{"disable_notification",severity=="silent"}}.dump();
        }else if(kind=="discord"){
            auto text=(severity=="warning"?"⚠ ":severity=="error"?"❗ ":"")+body;
            require(!text.empty()&&wide(text).size()<=2000);
            J message={{"content",text},{"allowed_mentions",{{"parse",J::array()}}}};
            if(severity=="silent")message["flags"]=1<<12;
            req.body=message.dump();
        }else{
            J message=J::object();
            message[rec.value("textKey","text")]=body;
            auto level=rec.value("levelKey","severity");
            if(!level.empty())message[level]=severity;
            req.body=message.dump();
        }
    }
    req.headers=L"Accept: application/json\r\n";
    if(!req.body.empty())req.headers+=L"Content-Type: application/json; charset=utf-8\r\n";
    if(!telegram&&kind!="discord"){
        auto auth=rec.value("auth","none");
        if(auth!="none")req.headers+=(auth=="key"?L"X-API-Key: ":L"Authorization: Bearer ")+wide(rec.at("secret"))+L"\r\n";
        if(!rec.value("header","").empty())req.headers+=wide(rec.at("header"))+L": "+wide(rec.at("headerValue"))+L"\r\n";
    }
    return req;
}
// No response data leaves the transport. A service-specific acknowledgment is
// required even with a 2xx response. A generic endpoint acknowledges by status.
bool acknowledged(const string& kind,int status,const string& response){
    if(status<200||status>=300)return false;
    if(kind=="telegram"||kind=="discord"){
        auto body=jsonBody(response);
        if(!body.is_object())return false;
        if(kind=="telegram")return body.contains("ok")&&body.at("ok")==true;
        return status==200&&body.contains("id")&&body.at("id").is_string()&&discordId(body.at("id").get<string>());
    }
    return true;
}
J testRow(const J& rec,const string& id){
    const bool api=rec.at("kind")=="http";
    J row={{"name","Test"},{"kind",api?"http":"channel"},
           {"connection",id},{"machine",""},{"args",""},{"origin",""},{"payload",api?"":"Airkeep · Test"},{"timeout",8}};
    if(api)row["method"]=rec.at("method");
    require(valid(row));
    return row;
}
J inspectDelivery(const J& rec,const string& id){
    require(idOK(id)&&!interactiveKind(rec.at("kind")));
    auto row=testRow(rec,id);
    auto request=build(row,rec,J::object());
    // Deliberately omit the body, route, headers, chat ID and credential lengths.
    auto kind=rec.at("kind").get<string>();
    J fields=J::array();
    if(!request.body.empty()){
        auto payload=jsonBody(request.body);
        require(payload.is_object());
        for(auto& field:payload.items())fields.push_back(field.key());
    }
    return {{"id",id},{"method",utf(request.method)},{"fields",fields},{"kind",kind},
        {"confirmation",kind=="telegram"?"ok":kind=="discord"?"id":"status"}};
}
// Suppress duplicate notifications only after an acknowledged delivery.
// A write is never silently repeated. GET/HEAD opt in to at most two retries.
Response sendOne(const J& row,const J& rec,const string& id,const J& values,const Alive& alive){
    auto request=build(row,rec,values);
    if(!alive())return {false,"cancelled"};
    const bool notify=row.at("kind")=="channel";
    static std::mutex guard;
    static std::map<string,ULONGLONG> recent;
    auto fingerprint=modes::token("d",J::array({id,request.body}));
    static std::set<string> active;
    // A slow recipient must not block timeout or cancellation for a different
    // channel. Reserve the exact message only for the lifetime of this call.
    struct Delivery {
        const string& id;
        bool reserved=false;
        ~Delivery(){if(reserved){std::lock_guard lock(guard);active.erase(id);}}
    } delivery{fingerprint};
    if(notify){
        std::lock_guard lock(guard);
        auto now=GetTickCount64();
        std::erase_if(recent,[&](auto& p){return p.second<=now;});
        if(recent.contains(fingerprint))return {true,"duplicate"};
        if(!active.insert(fingerprint).second)return {false,"busy"};
        delivery.reserved=true;
    }
    const auto attempts=notify?1:1+row.value("retries",0);
    const auto timeout=1000u*row.value("timeout",10u);
    pulse::http::Response res;
    for(int pass=0;pass<attempts&&alive();++pass){
        if(pass){
            for(int i=0;i<pass*5&&alive();++i)Sleep(100);
        }
        res=pulse::http::call(request.target,request.method,request.headers,request.body,timeout,alive);
        if(res.complete&&res.status<500)break;
    }
    if(!alive())return {false,"timeout"};
    if(!res.complete)return {false,"unavailable"};
    int status=int(res.status),expected=row.value("expect",0);
    string code=std::to_string(status);
    if(status>=300&&status<400)return {false,"redirect"};
    if(expected?status!=expected:status<200||status>=300)return {false,code,status};
    if(notify&&!acknowledged(rec.at("kind"),status,res.body))return {false,"rejected"};
    if(notify){
        std::lock_guard lock(guard);
        if(recent.size()>=256)recent.erase(recent.begin());
        recent[fingerprint]=GetTickCount64()+30000;
    }else if(!row.value("pointer","").empty()){
        try{
            auto body=jsonBody(res.body);
            auto value=body.at(J::json_pointer(row.at("pointer").get<string>()));
            if(value.is_boolean())return {true,code,value==true?1:0};
            require(value.is_number_integer()&&value>=-1000000000&&value<=1000000000);
            return {true,code,value.get<int>()};
        }catch(...){return {false,"json"};}
    }
    return {true,code,status};
}
namespace dock {
using Host=pulse::interactive::BrowserHost;
std::atomic<std::shared_ptr<Host>> pendingHost;
struct Lease {
    std::shared_ptr<Host> item=std::make_shared<Host>();
    Lease(){
        std::shared_ptr<Host> vacant;
        require(pendingHost.compare_exchange_strong(vacant,item));
    }
    ~Lease(){pendingHost.store(nullptr);}
};
bool active(){
    auto host=pendingHost.load();
    return host&&(host->parent.load()||host->requested);
}
bool cancel(){
    auto host=pendingHost.load();
    if(!host)return false;
    host->cancelled=true;return true;
}
void tick(){
    auto host=pendingHost.load();
    if(!host||host->cancelled||!host->requested||host->parent.load())return;
    if(!primary.window||!IsWindowVisible(primary.window)||IsIconic(primary.window)){
        if(!primary.show(-1)){host->cancelled=true;return;}
    }
    if(primary.ready&&!host->cancelled)host->parent=primary.window;
}
} // namespace dock
pulse::interactive::Action localAction(const J& item){
    return {item.at("op"),item.value("selector",""),item.value("input",""),item.value("type",0),item.value("delay",item.value("pauseBefore",0u)),
        item.value("route",""),item.value("match",""),item.value("condition",""),item.value("waitSeconds",0u),item.value("repaired",false)};
}
// Build the whole manual form before the first step. Disabled branches never request input.
// Identical references inside nested groups share an answer. Changed targets invalidate the form.
airinputs::Plan inputPlan(const J& graph){
    auto data=records();
    airinputs::Plan result;
    auto collect=[&](auto& self,const J& nodes)->void{
        for(auto& row:nodes){
            if(!row.value("on",true))continue;
            if(airinputs::nested(row))for(auto& part:row.at("parts"))self(self,part.at("graph"));
            if(!interactiveKind(row.at("kind")))continue;
            auto id=row.at("connection").get<string>();
            auto& rec=data.at(id);
            require(validRecord(rec)&&matches(rec,row));
            if(!row.contains("parameters"))continue;
            auto& params=row.at("parameters");
            for(auto& ref:row.at("actions")){
                auto& item=control(rec,ref);
                if(!item.contains("ask"))continue;
                auto it=std::find_if(params.begin(),params.end(),[&](const J& f){return f.at("key")==item.at("ask").at("key");});
                require(it!=params.end()&&result.add(id,rec,item,*it));
            }
        }
    };
    collect(collect,graph.at("graph"));
    require(!result.sheet.empty()&&result.ready());
    return result;
}
Response interaction(const J& row,const J& rec,const Alive& alive,const pulse::interactive::Trace& trace,const airinputs::Values& inputs={}){
    require(validRecord(rec)&&matches(rec,row));
    pulse::interactive::Request session;
    bool desktop=rec.at("kind")=="desktop";
    session.target=wide(rec.at(desktop?"path":"url"));session.ru=russian;session.write=rec.at("write");
    if(desktop)session.windowClass=wide(rec.at("windowClass"));
    for(auto& ref:row.at("actions")){
        auto& item=control(rec,ref);
        auto action=localAction(item);
        if(item.contains("ask")){
            const auto* binding=inputs?inputs->resolve(row.at("connection"),rec,item):nullptr;
            require(binding!=nullptr);
            action.skipInput=binding->skip;
            action.input=binding->value;
        }
        session.actions.push_back(std::move(action));
    }
    if(std::all_of(session.actions.begin(),session.actions.end(),[](auto& a){return a.skipInput;}))
        return {true,"skipped",0};
    if(desktop){
        auto outcome=pulse::interactive::desktop(session,alive,trace);
        return {outcome.ok,outcome.code,outcome.value};
    }
    dock::Lease docked;
    session.host=docked.item;
    auto outcome=pulse::interactive::browser(session,[&]{return !session.host->cancelled&&alive();},trace);
    if(session.host->cancelled)return {false,"cancelled"};
    return {outcome.ok,outcome.code,outcome.value};
}
Response execute(const J& row,const J& values,const Alive& running,const pulse::interactive::Trace& trace={},const airinputs::Values& inputs={}){
    try{
        auto end=GetTickCount64()+1000ull*std::clamp(row.value("timeout",10),1,3600);
        if(!valid(row)||IsUserAnAdmin())return {false,"blocked"};
        auto ids=targets(row);
        const auto grant=Use::begin(ids);
        auto alive=[&]{return running()&&GetTickCount64()<end&&!grant->revoked;};
        if(!alive())return {false,"cancelled"};
        auto data=records();
        // Validate every destination and substitution before the first network call.
        if(interactiveKind(row.at("kind"))){
            auto reply=interaction(row,data.at(ids[0]),alive,trace,inputs);
            if(grant->revoked||!running())return {false,"cancelled"};
            if(!reply.ok&&GetTickCount64()>=end)return {false,"timeout"};
            return reply;
        }
        for(auto& id:ids)build(row,data.at(id),values);
        Response outcome{true,"ok"};string codes;
        for(auto& id:ids){
            if(!alive())return {false,"cancelled"};
            auto reply=sendOne(row,data.at(id),id,values,alive);
            if(grant->revoked)return {false,"cancelled"};
            if(!reply.ok)outcome.ok=false;
            outcome.value=reply.value;
            codes+=(codes.empty()?"":",")+reply.code;
        }
        outcome.code=codes;return outcome;
    }catch(...){return {false,"blocked"};}
}
J state(string status=""){
    return {{"connectionTargets",catalog()},{"connectionStatus",status}};
}
namespace local {
namespace ua=pulse::interactive;
std::map<string,ua::App> choices;
std::map<string,std::pair<string,ua::Action>> issued;
struct Recorder {
    std::future<ua::Tape> worker;
    std::shared_ptr<ua::Recording> signal;
    string connection;
    J last;
    void cancel(){if(signal)signal->cancel=true;}
    ~Recorder(){cancel();}
    void start(const string& id,const J& target){
        require(!worker.valid()&&target.at("enabled")==true&&target.at("kind")=="desktop"&&target.at("write")==true);
        ua::Request req;
        req.target=wide(target.at("path"));req.windowClass=wide(target.at("windowClass"));req.ru=russian;req.write=true;
        for(auto& c:target.at("controls"))
            req.actions.push_back({c.at("op"),c.value("selector",""),"",c.value("type",0)});
        require(approve(tr(L"Record approved button presses in this app?",L"Записать нажатия разрешённых кнопок приложения?")+
            wstring(L"\n\n")+wide(target.at("label"))+L"\n"+req.target+L"\n\n"+
            tr(L"No keys or field contents. Stops at 20 actions. Automatically discarded on lock or after 10 minutes.",
               L"Без клавиш и содержимого полей. До 20 действий. При блокировке или через 10 минут запись сбросится.")));
        signal=std::make_shared<ua::Recording>();connection=id;last=nullptr;
        worker=std::async(std::launch::async,ua::record,req,signal);
    }
    void poll(){
        if(!worker.valid())return;
        if(!done(worker)){
            J status={{"active",true},{"ready",signal->ready.load()},{"paused",signal->pause.load()},{"count",signal->count.load()}};
            if(status!=last){send({{"recording",status}});last=std::move(status);}
            return;
        }
        J result={{"active",false},{"code","blocked"}};
        try{
            auto tape=worker.get();
            if(tape.code=="ok"&&!signal->cancel){
                auto data=records();
                auto& rec=data.at(connection);
                require(validRecord(rec)&&rec.at("enabled")==true);
                J steps=J::array();
                for(auto& action:tape.actions){
                    auto& c=rec.at("controls").at(action.index);require(c.at("op")=="click");
                    steps.push_back({{"id",c.at("id")},{"label",c.at("label")},{"delay",action.delay}});
                }
                result.update({{"steps",steps},{"target",connection},{"label",rec.at("label")},{"code","ok"}});
            }else result["code"]=signal->cancel?"cancelled":tape.code;
        }catch(...){}
        signal.reset();connection.clear();last=nullptr;
        send({{"recording",result}});
    }
} recorder;
struct Selection {
    std::future<ua::Pick> work;
    std::shared_ptr<std::atomic<bool>> cancel;
    string app;
    int index=0;
};
Selection selection;
void stop(){
    recorder.cancel();
    if(selection.cancel)*selection.cancel=true;
    choices.clear();issued.clear();
}
void list(){
    if(selection.work.valid())return;
    stop();
    J outgoing=J::array();
    for(auto& app:ua::windows()){
        auto token=newId();
        auto name=app.path.substr(app.path.find_last_of(L'\\')+1);
        choices[token]=app;
        outgoing.push_back({{"id",token},{"name",utf(name)},{"pid",app.pid}});
    }
    send({{"localApps",outgoing}});
}
void selectItem(const J& j){
    require(!selection.work.valid()&&issued.size()<96);
    auto appId=j.at("app").get<string>();
    const auto app=choices.at(appId);
    selection.cancel=std::make_shared<std::atomic<bool>>(false);
    selection.app=appId;selection.index=j.at("index").get<int>();
    require(selection.index>=0&&selection.index<48);
    selection.work=std::async(std::launch::async,[app,cancel=selection.cancel]{
        return ua::pick(app,[cancel]{return !cancel->load();});
    });
    send({{"pickResult",{{"code","waiting"}}}});
}
void poll(){
    if(!done(selection.work))return;
    ua::Pick value;
    try{value=selection.work.get();}catch(...){}
    J answer={{"code",value.code},{"index",selection.index},{"app",selection.app}};
    if(*selection.cancel)answer["code"]="cancelled";
    else if(value.code=="ok"){
        auto id=newId();issued[id]={selection.app,value.control};
        answer.update({{"ref",id},{"type",value.control.type},{"selector",value.control.selector}});
    }
    selection.cancel.reset();send({{"pickResult",answer}});
}
void resolve(J& rec){
    auto id=rec.at("app").get<string>();
    auto& app=choices.at(id);
    rec["path"]=utf(app.path);rec["windowClass"]=utf(app.windowClass);rec.erase("app");
    for(auto& item:rec.at("controls")){
        if(oneOf(item.at("op"),{"minimize","maximize","restore"}))continue;
        auto& picked=issued.at(item.at("ref").get<string>());
        require(picked.first==id);item["selector"]=picked.second.selector;
        item["type"]=picked.second.type;item.erase("ref");
    }
}
} // namespace local
std::future<Response> test;
void pollGuide();
void poll(){
    dock::tick();local::poll();local::recorder.poll();pollGuide();
    if(!done(test))return;
    Response r;
    try{r=test.get();}catch(...){}
    send(state((r.ok?"ok:":"error:")+r.code));
}
wstring actionLabel(const string& op){
    if(op=="open")return tr(L"Open page",L"Открыть страницу");
    if(op=="wait")return tr(L"Wait",L"Дождаться элемента");
    if(op=="navigate")return tr(L"Follow link",L"Перейти по ссылке");
    if(op=="tab")return tr(L"Select tab",L"Открыть вкладку");
    if(op=="click")return tr(L"Click",L"Нажать");
    if(op=="read")return tr(L"Read number",L"Прочитать число");
    if(op=="rows")return tr(L"Count rows",L"Посчитать строки");
    if(op=="sum")return tr(L"Column sum",L"Сумма по столбцу");
    if(op=="minimum")return tr(L"Column minimum",L"Минимум по столбцу");
    if(op=="maximum")return tr(L"Column maximum",L"Максимум по столбцу");
    if(op=="fill")return tr(L"Enter text",L"Ввести текст");
    if(op=="select")return tr(L"Choose an option",L"Выбрать пункт");
    if(op=="check")return tr(L"Check the box",L"Установить флажок");
    if(op=="uncheck")return tr(L"Uncheck the box",L"Снять флажок");
    if(op=="checked")return tr(L"Read checkbox state",L"Проверить флажок");
    if(op=="assist")return tr(L"User sign-in",L"Ручной вход");
    if(op=="file")return tr(L"Manual file selection",L"Выбор файла вручную");
    if(op=="snapshot")return tr(L"Confirm PNG",L"Сохранить PNG с подтверждением");
    if(op=="restore")return tr(L"Restore",L"Восстановить размер");
    if(op=="minimize")return tr(L"Minimize",L"Свернуть");
    if(op=="maximize")return tr(L"Maximize",L"Развернуть");
    return wide(op);
}
#include "study.hpp"
#include "interaction_setup.hpp"
void pollGuide(){setup::guide.poll();}
bool revoking(const J& j){
    const auto op=j.at("op").get<string>();
    return (op=="enabled"||op=="agent")&&j.at("on")==false;
}
void handle(const J& j){
    auto op=j.at("op").get<string>();
    if(op=="read"){send(state());return;}
    require(!IsUserAnAdmin()&&(!test.valid()||revoking(j)));
    if(op=="recordPause"||op=="recordStop"||op=="recordCancel"){
        auto session=local::recorder.signal;require(session&&local::recorder.worker.valid());
        if(op=="recordPause")session->pause=!session->pause;
        else if(op=="recordStop")session->stop=true;
        else session->cancel=true;
        return;
    }
    require(!local::recorder.worker.valid()||revoking(j));
    require((!setup::guide.token&&!setup::guide.reopen)||revoking(j));
    if(op=="record"){
        auto data=records();auto id=j.at("id").get<string>();
        require(!local::selection.work.valid()&&idOK(id)&&data.contains(id)&&validRecord(data.at(id)));
        local::recorder.start(id,data.at(id));return;
    }
    if(op=="apps")return local::list();
    if(op=="pick")return local::selectItem(j);
    if(op=="cancelPick")return local::stop();
    auto data=records();
    if(op=="add"){
        require(data.size()<48);
        auto rec=j.at("target");require(!rec.contains("alias"));
        rec["enabled"]=true;
        bool interactive=interactiveKind(rec.at("kind"));
        if(rec.at("kind")=="desktop")local::resolve(rec);
        if(interactive)for(auto& control:rec.at("controls")){
            require(!control.contains("tag")&&!control.contains("agentHidden"));
            control["id"]=newId();
        }
        require(rec.dump().size()<=32768&&validRecord(rec));
        for(auto& [id,existing]:data.items())require(existing.at("label")!=rec.at("label"));
        pulse::http::Endpoint e;
        if(rec.contains("url"))pulse::http::parse(wide(rec.at("url")),e);
        auto destinationLabel=rec.at("kind")=="telegram"?L"Telegram · "+wide(rec.at("chat")):e.origin();
        wstring details;
        if(rec.at("kind")=="desktop")destinationLabel=wide(rec.at("path"));
        if(interactive){
            details+=rec.at("write")==true?tr(L"\nAllow clicks, input and form submission",L"\nРазрешить нажатия, ввод и отправку форм"):
                tr(L"\nRead only",L"\nТолько чтение");
            for(auto& c:rec.at("controls"))details+=L"\n · "+wide(c.at("label"))+L" ("+actionLabel(c.at("op"))+L")";
        }
        require(approve(tr(L"Allow a new destination?",L"Разрешить новое подключение?")+wstring(L"\n")+wide(rec.at("label"))+
            L"\n"+destinationLabel+(interactive?L"":L" · "+wide(rec.value("method",rec.at("kind").get<string>())))+details+L"\nMCP · "+(rec.at("agent")==true?L"+":L"−")+
            (interactive?L"":wstring(tr(L"\nAllowed variables · ",L"\nРазрешённые переменные · "))+wide(rec.value("fields","")))));
        data[newId()]=std::move(rec);
    }else{
        auto id=j.at("id").get<string>();require(idOK(id)&&data.contains(id));
        auto& rec=data.at(id);
        auto label=wide(rec.at("label"));
        if(op=="preview"){
            auto overview=state();
            overview["connectionPreview"]=inspectDelivery(rec,id);
            send(overview);return;
        }
        if(op=="test"){
            require(rec.at("enabled")==true);
            require(!interactiveKind(rec.at("kind")));
            const bool api=rec.at("kind")=="http";
            require(!api||rec.at("method")=="GET"||rec.at("method")=="HEAD");
            if(!approve(tr(L"Send a real test to ",L"Отправить настоящую проверку в ")+label+L"?"))return;
            auto row=testRow(rec,id);
            test=std::async(std::launch::async,[row]{
                auto end=GetTickCount64()+8000;
                return execute(row,J::object(),[&]{return GetTickCount64()<end;});
            });
            send(state("testing"));return;
        }
        if(op=="remove"){
            require(approve(tr(L"Delete the connection? Linked steps will fail until reassigned.",L"Удалить подключение? Связанные шаги потребуют новой цели.")+wstring(L"\n")+label));
            data.erase(id);
        }else{
            require(op=="enabled"||op=="agent");require(j.at("on").is_boolean());
            if(op=="agent"&&j.at("on")==true&&interactiveKind(rec.at("kind"))){
                require(std::any_of(rec.at("controls").begin(),rec.at("controls").end(),agentControl));
                require(approve(L"MCP · "+label+setup::guide.exposureText(rec)));
            }else if(j.at("on")==true)require(approve((op=="agent"?L"MCP · ":L"")+label+tr(L"\nAllow use?",L"\nРазрешить использование?")));
            rec[op]=j.at("on");
        }
    }
    require(vault::put(dbKey,data));
    if(op=="remove"||(op=="enabled"&&j.at("on")==false)){
        const auto id=j.at("id").get<string>();
        Use::revoke(id);
        if(local::recorder.connection==id)local::recorder.cancel();
    }
    recordEvent(L"Airkeep",tr(L"Connections updated",L"Подключения изменены"));
    send(state("saved"));
}
} // namespace connections
