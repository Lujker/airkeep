// Included from sequence.hpp. Values belong to one run and cannot enter commands.
namespace graphOps {
bool operation(const string& type){
    return connections::handles(type)||type=="probe"||type=="compare"||type=="logic"||type=="branch"||type=="log"||
           type=="parallel"||type=="repeat"||type=="sub";
}
bool group(const string& type){return type=="parallel"||type=="repeat"||type=="sub";}
using connections::symbol;
bool oneOf(const string& v,std::initializer_list<const char*> names){
    return std::any_of(names.begin(),names.end(),[&](const char* n){return v==n;});
}
bool numeric(const string& id){
    return oneOf(id,{"number","cpu","memory","free","vm","disk","battery","wslFree","uptime","hour"});
}
bool scalar(const J& v){return v.is_number_integer()&&v>=-1000000000&&v<=1000000000;}
bool check(const J& row){
    auto type=row.at("kind").get<string>();
    if(!operation(type)||row.at("origin")!=""||row.at("args")!=""||row.at("name")==""||wide(row.at("name")).size()>128)return false;
    auto host=row.at("machine").get<string>();
    if(!host.empty()&&type!="probe")return false;
    if(connections::handles(type))return connections::valid(row)&&
        (!row.contains("out")||(type!="channel"&&symbol(row.at("out"))));
    if(type=="log")return true;
    if(group(type)){
        auto& branches=row.at("parts");
        if(!branches.is_array()||branches.empty()||branches.size()>4||
           (type=="parallel"?branches.size()<2:branches.size()!=1))return false;
        return type!="repeat"||(scalar(row.at("loops"))&&row.at("loops")>=1&&row.at("loops")<=10&&
            scalar(row.at("interval"))&&row.at("interval")>=0&&row.at("interval")<=300);
    }
    if(type!="branch"&&!symbol(row.at("out")))return false;
    if(type=="probe"){
        auto sensor=row.at("sensor").get<string>();
        auto subject=row.value("subject","");
        if(!textOK(subject))return false;
        if(oneOf(sensor,{"distroUp","unitUp","wslFree","uptime"})){
            if(!eligible(wide(host)))return false;
            return sensor!="unitUp"||!service(J{{"unit",subject}}).empty();
        }
        if(!host.empty())return false;
        if(sensor=="foreground")return scene::valid({{"kind","foreground"},{"subject",subject},{"value",0}});
        if(sensor=="fileExists")return scene::fileName(wide(subject));
        if(sensor=="fullscreen"||sensor=="removable")return true;
        if(sensor=="appUp"||sensor=="serviceUp")return !subject.empty()&&subject.find_first_of("\\/")==string::npos;
        if(sensor=="number")return scalar(row.at("value"));
        if(sensor=="bool")return row.at("value").is_boolean();
        if(sensor=="tcp")return scalar(row.at("value"))&&row.at("value")>0&&row.at("value")<=65535;
        return numeric(sensor)||sensor=="online"||sensor=="ac";
    }
    if(!symbol(row.at("arg")))return false;
    if(type=="branch")return true;
    auto op=row.at("op").get<string>();
    if(type=="compare"){
        if(!scalar(row.at("value")))return false;
        if(op=="between"||op=="outside")return row.contains("upper")&&scalar(row.at("upper"))&&row.at("value")<=row.at("upper");
        return oneOf(op,{"gt","ge","eq","lt","le","ne"});
    }
    return op=="not"||((op=="and"||op=="or")&&symbol(row.at("arg2")));
}
using Types=std::map<string,bool>; // true = integer, false = flag
bool declare(const J& nodes,Types& types){
    for(auto& row:nodes){
        string type=row.at("kind");
        if(group(type)){
            for(auto& part:row.at("parts"))if(!declare(part.at("graph"),types))return false;
        }else if(connections::handles(type)&&row.contains("out")){
            if(!types.emplace(row.at("out").get<string>(),true).second)return false;
        }else if(type=="probe"||type=="compare"||type=="logic"){
            if(!types.emplace(row.at("out").get<string>(),type=="probe"&&numeric(row.at("sensor"))).second)return false;
        }
    }
    return true;
}
bool typed(const J& nodes,const Types& types){
    for(auto& row:nodes){
        string type=row.at("kind");
        if(group(type)){for(auto& part:row.at("parts"))if(!typed(part.at("graph"),types))return false;}
        if(type=="branch"||type=="logic"||type=="compare"){
            auto expects=[&](const string& id){return types.contains(id)&&types.at(id)==(type=="compare")&&id!=row.value("out","");};
            if(!expects(row.at("arg"))||(type=="logic"&&row.at("op")!="not"&&!expects(row.at("arg2"))))return false;
        }
    }
    return true;
}
// Require data on every route to a consumer. This runs only after validWires
// has bounded each DAG and checked every index. Walk the graph in topological
// order so merges take the intersection of the predecessor environments.
using Names=connections::Names;
using Bound=std::optional<Names>;
void mergeFields(Bound& result,const Names& next){
    if(!result)result=next;
    else std::erase_if(*result,[&](const auto& k){return !next.contains(k);});
}
bool dataflow(const J& graph,const Names& outer,Names& exits,bool retry=false){
    auto& nodes=graph.at("graph");
    std::array<Bound,20> known{};
    std::array<bool,20> visited{};
    std::vector<int> order;
    auto visit=[&](auto& self,int i)->void{
        if(i<0||visited[i])return;
        visited[i]=true;
        auto& step=nodes.at(i);
        self(self,step.at("okTo"));
        if(step.at("on")==true)self(self,step.value("failTo",-1));
        order.push_back(i);
    };
    int start=graph.at("startAt");
    if(start<0){exits=outer;return true;}
    visit(visit,start);known[start]=outer;
    Bound finalFields;
    auto merge=[&](int i,const Names& names){mergeFields(i<0?finalFields:known[i],names);};
    for(auto at=order.rbegin();at!=order.rend();++at){
        const auto& row=nodes.at(*at);
        const auto& input=known[*at].value();
        if(row.at("on")!=true){merge(row.at("okTo"),input);continue;}
        auto success=input;
        auto kind=row.at("kind").get<string>();
        if(group(kind)){
            for(auto& child:row.at("parts")){
                Names values;
                if(!dataflow(child,input,values,retry))return false;
                success.insert(values.begin(),values.end());
            }
        }else{
            auto bound=[&](const char* fieldName){return input.contains(row.at(fieldName).get<string>());};
            if(oneOf(kind,{"compare","logic","branch"})&&!bound("arg"))return false;
            if(kind=="logic"&&row.at("op")!="not"&&!bound("arg2"))return false;
            if(retry&&oneOf(kind,{"note","log"})&&row.value("format",false)){
                auto text=row.at("name").get<string>();
                for(size_t p=0;(p=text.find('{',p))!=string::npos;++p){
                    auto end=text.find('}',p+1);if(end==string::npos)break;
                    auto id=text.substr(p+1,end-p-1);
                    if(symbol(id)&&!input.contains(id))return false;
                }
            }
            if(connections::handles(kind)){
                auto testPayload=connections::substitute(row.value("payload",""),[&](const string& field){
                    require(input.contains(field));return "0";
                });
                if(kind=="http"&&!testPayload.empty()&&connections::jsonBody(testPayload).is_discarded())return false;
            }
            if((oneOf(kind,{"compare","logic","probe"})||connections::handles(kind))&&row.contains("out"))
                success.insert(row.at("out").get<string>());
        }
        merge(row.at("okTo"),success);
        // A false branch still completes normally. An error port cannot
        // assume an output exists after a denied action or timeout.
        if(row.contains("failTo")||kind=="branch")merge(row.value("failTo",-1),input);
    }
    exits=finalFields.value_or(outer);
    return finalFields.has_value();
}
string message(const string& text,const J& vars){
    string result;
    for(size_t i=0;i<text.size();){
        auto end=text[i]=='{'?text.find('}',i):string::npos;
        if(end!=string::npos){
            auto id=text.substr(i+1,end-i-1);
            if(symbol(id)){result+=vars.contains(id)?vars.at(id).dump():"?";i=end+1;continue;}
        }
        result+=text[i++];
    }
    return result;
}
struct Session {
    airinputs::Values inputs;
    std::mutex guard;
    Sample current;
    bool stop=false;
    bool choseNo=false; // Main branch only, read after joining the worker.
    ULONGLONG until{};
    // Only the owning worker writes these fields. The UI reads after future::get.
    ULONGLONG finishedAt{};
    string stopReason;
    J result=J::object(),events=J::array(),completed=J::array(),waitNotes=J::array();
    void finishChild(const string& where,const string& code,ULONGLONG begin){
        const auto end=GetTickCount64();
        std::lock_guard lock(guard);
        if(completed.size()<128)completed.push_back(J::array({where,code,end>=begin?end-begin:0}));
    }
    std::vector<std::pair<string,string>> messages;
    void trace(const string& where,const string& detail){
        std::lock_guard lock(guard);
        if(events.size()==48)events.erase(events.begin());
        events.push_back(J::array({where,detail}));
    }
    bool alive(){
        std::lock_guard lock(guard);
        return !stop&&GetTickCount64()<=until;
    }
    Sample read(){
        std::lock_guard lock(guard);return current;
    }
    bool delay(int ms){
        for(int left=ms;left>0;left-=50){
            if(!alive())return false;
            Sleep(DWORD(std::min(left,50)));
        }
        return alive();
    }
};
using Run=std::shared_ptr<Session>;
Run task;
J values=J::object(),traceLog=J::array();
bool paused=false;
ULONGLONG pauseStart{};
bool sensitive(string tag){
    for(auto& c:tag)if(c>='A'&&c<='Z')c+=32;
    for(auto fragment:{"pass","secret","cookie","token","key","auth","credential","bearer","otp","pin","private"})
        if(tag.find(fragment)!=string::npos)return true;
    return false;
}
J visibleVars(const J& input){
    J result=J::object();
    for(auto& [label,val]:input.items()){
        if(!sensitive(label)&&(val.is_boolean()||val.is_number_integer()))result[label]=val;
        else result[label]="•••";
    }
    return result;
}
void trace(const string& where,const string& detail){
    if(traceLog.size()==48)traceLog.erase(traceLog.begin());
    traceLog.push_back(J::array({where,sensitive(detail)?"•••":detail}));
}
void reset(){
    values=J::object();traceLog=J::array();paused=false;task.reset();
}
J readSensor(const J& row,const Sample& metrics){
    auto sensor=row.at("sensor").get<string>();
    if(sensor=="number"||sensor=="bool")return row.at("value");
    if(sensor=="cpu"&&metrics.cpu>=0)return metrics.cpu;
    if(sensor=="memory"&&metrics.memory>=0)return metrics.memory;
    if(sensor=="free"&&metrics.memory>=0)return metrics.available/1048576;
    if(sensor=="vm"&&metrics.vm)return *metrics.vm/1048576;
    if(sensor=="fullscreen"||sensor=="foreground"||sensor=="fileExists"||sensor=="removable"){
        auto sampleValue=sensor=="removable"?scene::removable():sensor=="fileExists"?scene::fileStamp(wide(row.at("subject"))):
            scene::foreground(sensor=="foreground"?wide(row.at("subject")):wstring{},sensor=="fullscreen");
        return sampleValue?J(bool(*sampleValue)):J(nullptr);
    }
    if(sensor=="online")return threshold("net",0,0,0);
    if(sensor=="tcp")return availablePort(row.at("value"));
    if(sensor=="appUp")return appRunning(wide(row.at("subject")));
    if(sensor=="serviceUp"){
        auto state=winState(row.at("subject"));if(state>=0)return state==1;
    }
    if(sensor=="hour"){SYSTEMTIME stamp{};GetLocalTime(&stamp);return stamp.wHour;}
    if(sensor=="disk"){
        ULARGE_INTEGER bytes{};
        auto root=std::filesystem::path(systemFile(L"cmd.exe")).root_path();
        if(GetDiskFreeSpaceExW(root.c_str(),&bytes,nullptr,nullptr))return bytes.QuadPart/1048576;
    }
    if(sensor=="battery"||sensor=="ac"){
        SYSTEM_POWER_STATUS powerData{};
        if(GetSystemPowerStatus(&powerData)){
            if(sensor=="battery"&&powerData.BatteryLifePercent<=100)return powerData.BatteryLifePercent;
            if(sensor=="ac"&&powerData.ACLineStatus<=1)return powerData.ACLineStatus==1;
        }
    }
    auto m=wide(row.at("machine"));
    if(m.empty()||!eligible(m)||guestBlocked(m)||Runtime::heldAt(stored(L"Hold/"+m),bootStamp(),Runtime::clockSeconds()))return nullptr;
    auto up=query(true);if(!up)return nullptr;
    bool runningDistro=std::find(up->begin(),up->end(),m)!=up->end();
    if(sensor=="distroUp")return runningDistro;
    if(!runningDistro)return nullptr;
    if(sensor=="unitUp"){
        int state=activeState(J{{"machine",row.at("machine")},{"unit",row.at("subject")}});
        if(state>=0)return state==1;
        return nullptr;
    }
    auto info=capture(systemFile(L"wsl.exe"),prefix(m)+(sensor=="wslFree"?L"df -Pk /":L"cat /proc/uptime"),true,true,4000);
    if(info&&!info->empty()){
        std::wistringstream line(info->back());wstring label;uint64_t total{},used{},avail{};
        if(sensor=="wslFree"){if(info->size()>1&&line>>label>>total>>used>>avail)return avail/1024;}
        else if(line>>total)return total;
    }
    return nullptr;
}
bool evaluate(const J& row,J& vars,const Run& run,const string& path){
    string type=row.at("kind");
    if(type=="wait")return true;
    if(connections::handles(type)){
        int position=0;
        auto response=connections::execute(row,vars,[&]{return run->alive();},[&](int n,const string& op){
            position=n;
            run->trace(path+"/"+std::to_string(n),type+" · "+op);
        },run->inputs);
        run->trace(path,type+" · "+response.code);
        if(!response.ok){
            std::lock_guard lock(run->guard);
            if(oneOf(response.code,{"waitReady","waitChange","waitPositive","waitChecked","waitUnchecked","waitTarget","waitBaseline"})){
                if(run->waitNotes.size()<16)run->waitNotes.push_back(J::array({path,position,response.code}));
                run->stopReason=(response.code=="waitBaseline"||response.code=="waitTarget")?"blocked":"timeout";
            }
            else if(response.code=="cancelled"||response.code=="timeout")run->stopReason=response.code;
            else if(oneOf(response.code,{"blocked","locked","protected","origin","busy"}))run->stopReason="blocked";
        }
        if(row.contains("out")&&(response.ok||response.value!=0))vars[row.at("out").get<string>()]=response.value;
        return response.ok;
    }
    if(type=="log"||type=="note"){
        auto text=row.at("name").get<string>();
        if(row.value("format",false))text=message(text,vars);
        std::lock_guard lock(run->guard);
        if(run->messages.size()>=24)return false;
        run->messages.emplace_back(type=="note"?row.value("delivery","windows"):"log",text);return true;
    }
    J value;
    if(type=="probe")value=readSensor(row,run->read());
    else{
        auto argument=row.at("arg").get<string>();
        if(!vars.contains(argument)){run->trace(path,"? "+argument);return false;}
        auto a=vars.at(argument);
        if(type=="compare"){
            if(!a.is_number_integer())return false;
            const auto& b=row.at("value");string op=row.at("op");
            if(op=="between"||op=="outside"){
                const bool within=a>=b&&a<=row.at("upper");
                value=op=="between"?within:!within;
            }else value=op=="ge"?a>=b:op=="gt"?a>b:op=="lt"?a<b:op=="le"?a<=b:op=="eq"?a==b:a!=b;
        }else{
            if(!a.is_boolean())return false;
            if(type=="branch"){run->trace(path,argument+" = "+a.dump());return a.get<bool>();}
            auto op=row.at("op").get<string>();
            if(op=="not")value=!a.get<bool>();
            else {
                string other=row.at("arg2");
                if(!vars.contains(other)||!vars.at(other).is_boolean())return false;
                bool b=vars.at(other);
                value=op=="and"?(a.get<bool>()&&b):(a.get<bool>()||b);
            }
        }
    }
    string out=row.at("out");
    run->trace(path,out+" = "+(value.is_null()?"?":value.dump()));
    if(value.is_null()){vars.erase(out);return false;}
    vars[out]=value;return true;
}
struct Result {bool ok;J vars;};
Result lane(const J& part,J vars,const Run& run,string path){
    auto& nodes=part.at("graph");int index=part.at("startAt");
    bool ok=true;
    for(int count=0;index>=0&&count<20;count++){
        auto& row=nodes.at(index);
        auto loc=path+"/"+std::to_string(index+1);
        const auto begin=GetTickCount64();
        if(!run->alive())return {false,vars};
        if(!row.at("on").get<bool>()){run->finishChild(loc,"disabled",begin);index=row.at("okTo");continue;}
        run->trace(loc,row.at("kind"));
        if(!run->delay(1000*row.at("delay").get<int>()))return {false,vars};
        auto until=GetTickCount64()+1000ull*row.at("timeout").get<int>();
        bool gatePassed=false;
        while(run->alive()&&GetTickCount64()<=until){
            auto snap=run->read();
            if(threshold(row.at("gate"),row.at("limit"),snap.cpu,snap.available)){gatePassed=true;break;}
            if(!run->delay(250))return {false,vars};
        }
        ok=gatePassed&&evaluate(row,vars,run,loc)&&GetTickCount64()<=until;
        bool branch=row.at("kind")=="branch";
        bool timedOut=!gatePassed||GetTickCount64()>until;
        if(branch&&(timedOut||!vars.contains(row.at("arg").get<string>()))){
            run->finishChild(loc,timedOut?"timeout":"failed",begin);
            return {false,vars};
        }
        run->finishChild(loc,branch?(ok?"yes":"no"):ok?"ok":timedOut?"timeout":"failed",begin);
        run->trace(loc,branch?(ok?"true":"false"):(ok?"OK":"×"));
        index=ok?row.at("okTo").get<int>():row.value("failTo",-1);
        if(branch)ok=true;
    }
    return {ok&&index<0&&run->alive(),vars};
}
bool execute(const J& row,J vars,const Run& run,string path){
    string type=row.at("kind");
    bool ok=true;
    if(type=="parallel"){
        std::vector<std::future<Result>> jobs;
        size_t id=0;
        for(auto& part:row.at("parts"))jobs.push_back(std::async(std::launch::async,lane,part,vars,run,path+"/"+std::to_string(++id)));
        auto base=vars;
        for(auto& f:jobs){
            auto result=f.get();if(!result.ok)ok=false;
            for(auto& [keyName,v]:result.vars.items())if(!base.contains(keyName))vars[keyName]=v;
        }
    }else if(type=="sub"||type=="repeat"){
        int times=type=="repeat"?row.at("loops").get<int>():1;
        auto originalVars=vars;
        for(int pass=1;pass<=times;pass++){
            if(pass>1&&!run->delay(1000*row.at("interval").get<int>()))return false;
            auto result=lane(row.at("parts")[0],originalVars,run,path+"/"+std::to_string(pass));
            vars=std::move(result.vars);ok=result.ok;if(!ok)break;
        }
    }else{
        ok=evaluate(row,vars,run,path);
        if(type=="branch"&&!ok){
            auto branchInput=row.at("arg").get<string>();
            run->choseNo=vars.contains(branchInput)&&vars.at(branchInput)==false;
        }
    }
    // Judge completion against the worker clock, not the next UI timer tick.
    // UI frames can be delayed by a settings refresh or modal confirmation.
    run->finishedAt=GetTickCount64();
    {std::lock_guard lock(run->guard);if(run->finishedAt>run->until||run->stop)return false;}
    run->result=std::move(vars);
    return ok;
}
} // graphOps
