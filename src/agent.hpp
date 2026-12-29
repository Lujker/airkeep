// Local, opt-in JSON-RPC. Proposed edits and run requests stay inert until reviewed.
namespace diagnosis { J check(const J&);J proposal(const J&); }
namespace agent {
using center::require;
constexpr auto accessKey=L"AgentAccess.v1",boxKey=L"AgentDraft.v1",lastKey=L"AgentLast.v1";
constexpr auto runKey=L"AgentRequests.v1",logKey=L"AgentAudit.v1";
int configured(){
    if(IsUserAnAdmin())return 0;
    const auto value=setting(accessKey,0);
    return value<=3?int(value):0;
}
bool draftsEnabled(){return configured()>=2;}
int accessLevel(){
    if(IsUserAnAdmin())return 0;
    const auto v=configured();
    if(connections::scope::active)return v>=2?2:0;
    return v==3?0:v;
}
struct Guard {
    Handle mutex{CreateMutexW(nullptr,FALSE,L"Local\\WSLPulseDraft-v1")};
    Guard(){
        require(mutex.value!=nullptr);
        auto result=WaitForSingleObject(mutex.value,1000);
        require(result==WAIT_OBJECT_0||result==WAIT_ABANDONED);
    }
    ~Guard(){ReleaseMutex(mutex.value);}
};
#include "action_clients.hpp"
bool canRequest(){return !connections::scope::active&&accessLevel()==2&&setting(runKey,0)==1;}
string stamp(){
    auto revisionParts=J::array({utf(stored(modes::storage)),utf(stored(ruleKey)),utf(stored(flow::seqKey)),utf(stored(L"CanvasStudio.v1")),connections::catalog(true)});
    auto rev=connections::scope::revision();if(!rev.empty())revisionParts.push_back(rev);
    return modes::token("v",revisionParts);
}
void audit(const string& id,const string& status){
    auto historyRows=load(logKey,J::array());
    if(!historyRows.is_array()||historyRows.size()>64)historyRows=J::array();
    if(historyRows.size()==64)historyRows.erase(historyRows.begin());
    historyRows.push_back({{"id",modes::token("a",id)},{"status",status}});
    storeText(logKey,dump(historyRows));
}
bool replay(const string& id){
    auto auditLog=load(logKey,J::array());
    auto token=modes::token("a",id);
    return !auditLog.is_array()||std::any_of(auditLog.begin(),auditLog.end(),[&](auto& x){return x.is_object()&&x.value("id","")==token;});
}
J workflowTriggers(){
    // Same order as dashboard::eventMatches and the Studio trigger picker.
    return J::array({"login","daily","service","memory","app","resume","wsl","manual","system"});
}
void bindEvent(J& flowRule,const J& args){
    if(!args.contains("trigger")){
        for(auto keyName:{"time","threshold","triggerMachine","triggerService","triggerApp","event","eventValue","eventApp"})require(!args.contains(keyName));
    }else{
        const auto names=workflowTriggers();
        const auto pos=std::find(names.begin(),names.end(),args.at("trigger"));
        require(pos!=names.end());
        const int event=static_cast<int>(pos-names.begin());
        for(auto item:{std::pair{"time",1},{"threshold",3},{"triggerApp",4},{"triggerService",2}})
            require(args.contains(item.first)==(event==item.second));
        require(!args.contains("triggerMachine")||event==2||event==6);
        const auto machine=args.value("triggerMachine",""),unit=args.value("triggerService",""),exe=args.value("triggerApp","");
        require((machine.empty()?event!=6:bootName(wide(machine)))&&
            (event!=2||(flow::textOK(unit)&&!unit.empty()))&&(event!=4||(flow::textOK(exe)&&!exe.empty())));
        flowRule.update(J{{"t",event},{"windows",machine.empty()},{"machine",machine},{"unit",unit},
            {"triggerApp",exe},{"time",args.value("time","09:00")},{"limit",args.value("threshold",85)},{"c",event==3?2:0}});
        if(event==8){
            auto desc=J{{"kind",args.at("event")},{"value",args.value("eventValue",0)},{"subject",args.value("eventApp","")}};
            // Local file names are deliberately limited to the on-device editor.
            require(desc.at("kind")!="file"&&scene::valid(desc));flowRule["watch"]=desc;
        }else{
            for(auto field:{"event","eventValue","eventApp"})require(!args.contains(field));
            flowRule.erase("watch");
        }
        if(event!=0)flowRule.erase("beforeQueue");
    }
    if(args.contains("beforeQueue")){
        require(flowRule.at("t")==0&&args.at("beforeQueue").is_boolean());
        flowRule["beforeQueue"]=args.at("beforeQueue");
    }
}
J nodeKinds(){
    return J::array({"note","wait","distro","unit","service","probe","compare","logic","branch","log","sub","repeat","parallel","http","channel","browser","desktop","tune"});
}
J graphContract(){
    // Fields describe the public contract only. Private arguments never enter
    // the catalog, including when a locally-created step cannot be proposed.
    J result=J::object();
    for(auto& k:nodeKinds()){
        string kind=k,executor="pulse",output="none";
        J inputs=J::array();
        if(kind=="probe")output="integer|boolean";
        if(kind=="compare"){inputs=J::array({"integer"});output="boolean";}
        if(kind=="logic"){inputs=J::array({"boolean","boolean?"});output="boolean";}
        if(kind=="branch")inputs=J::array({"boolean"});
        if(kind=="distro"||kind=="unit")executor="wsl";
        if(kind=="service")executor="windows";
        if(connections::handles(kind)){
            executor=kind=="desktop"?"uia":kind=="browser"?"webview2":"winhttp";
            if(kind!="channel")output="integer";
        }
        result[kind]={{"executor",executor},{"inputs",inputs},{"output",output},
            {"needsConnection",connections::handles(kind)},{"group",flow::graphOps::group(kind)},
            {"ports",kind=="branch"?"true/false":"success/error"}};
    }
    return result;
}
void checkTargets(const J& graph);
string supported(const J& r){
    if(!r.contains("graph"))return r.value("windows",false)&&r.at("a")==2&&r.at("next")==-1?"ok":"unsupported";
    if(!flow::validChain(r))return "invalid_or_unsupported";
    try{checkTargets(r);}catch(...){return "connection_denied";}
    return "ok";
}
J capabilities(){
    return {{"schema",3},{"kinds",nodeKinds()},{"contract",graphContract()},
        {"editOperations",J::array({"insert","replace","remove","move","set"})},
        {"outcomes",J::array({"ok","yes","no","assumed","disabled","profile","paused","missing","failed","invalid","timeout","cancelled","blocked"})},
        {"preserveOnly",J::array({"app","script","builtin"})},
        {"limits",{{"steps",20},{"depth",4},{"edits",32}}},{"ports",J::array({"okTo","failTo"})},
        {"triggers",workflowTriggers()},
        {"connections",connections::catalog(true)},{"requestActions",canRequest()},{"directExecution",false},{"localReview",true}};
}
J description(){
    auto cfg=modes::defaults();auto list=load(ruleKey,J::array());
    J result={{"revision",stamp()},{"profileIndex",cfg["active"]},{"profiles",J::array()},{"rules",J::array()},
        {"queue",J::array()},{"draftPending",!stored(boxKey).empty()}};
    // Read the latest state even if the stdio process predates a UI change.
    auto currentCfg=load(modes::storage,modes::defaults());
    if(modes::valid(currentCfg))cfg=currentCfg;
    result["profileIndex"]=cfg["active"];
    for(auto& n:modes::importedIds(cfg)){
        size_t index=n.get<size_t>();const auto& p=cfg.at("profiles").at(index);
        result["profiles"].push_back({{"index",index},{"preset",index<6?modes::defaults()["profiles"][index]["name"]:J(nullptr)},
            {"budget",p["budget"]},{"skipApps",p["apps"]},{"skipOptional",p["optional"]}});
    }
    if(list.is_array())for(size_t i=0;i<list.size();++i){
        auto& r=list[i];if(!validRule(r))continue;
        auto support=accessLevel()==2?supported(r):"summary_only";
        bool editable=support=="ok";
        result["rules"].push_back({{"index",i},{"trigger",r.at("t")},{"action",r.at("a")},{"enabled",r.at("on")},
            {"workflow",r.contains("graph")},{"editable",editable},{"support",support},{"route",flow::routeKey(r)},
            {"folderDepth",r.contains("folders")?r.at("folders").size():0},
            {"context",r.contains("canvasHost")?(r.at("canvasHost")==""?"windows":"wsl"):
                       (r.value("windows",false)?"windows":"wsl")}});
    }
    result["canvas"]={{"schema",2},{"maxGraphDepth",4},{"maxNodes",20},{"maxLoops",10},{"maxParallel",4},{"maxFolderDepth",4},{"manualTrigger",7},{"contextStartsWorkflow",false}};
    if(accessLevel()==2){
        result["capabilities"]=capabilities();
        auto auditLog=load(logKey,J::array());
        if(auditLog.is_array()&&!auditLog.empty()&&auditLog.back().is_object()){
            const auto code=auditLog.back().value("status","");
            if(flow::graphOps::oneOf(code,{"pending","dismissed","revoked","ran","cancelled","restored","applied"}))
                result["lastReview"]=code;
        }
    }
    auto queueConfig=load(flow::seqKey,J::array());
    if(library::validSequence(queueConfig))for(auto& x:queueConfig)
        result["queue"].push_back({{"kind",x.at("kind")},{"on",x.at("on")},{"delay",x.at("delay")},{"gate",x.at("gate")}});
    MEMORYSTATUSEX mem{sizeof(mem)};
    if(GlobalMemoryStatusEx(&mem)){result["memoryPercent"]=mem.dwMemoryLoad;result["availableMiB"]=mem.ullAvailPhys/1048576;}
    return result;
}
J tools(int level){
    J result=J::array();
    auto add=[&](string name,string desc,J props,J keys){
        result.push_back({{"name",name},{"description",desc},{"inputSchema",{{"type","object"},{"properties",props},
            {"required",keys},{"additionalProperties",false}}}});
    };
    add("pulse_summary","Read local memory, earlier launch limits, automation codes and ordered startup gates. No paths or arguments.",J::object(),J::array());
    add("pulse_check_optimization","Read live numeric diagnostics and test RAM threshold (%) with duration/cooldown (seconds). Window up to 15 min, 5 point recovery. Memory in MiB, appCpu in hundredths of total CPU. Missing counters are -1. No names, changes or guarantees of savings.",
        {{"threshold",{{"type","integer"},{"minimum",50},{"maximum",99}}},
         {"duration",{{"type","integer"},{"minimum",10},{"maximum",600}}},
         {"cooldown",{{"type","integer"},{"minimum",60},{"maximum",3600}}}},J::array());
    if(level==2){
        J text={{"type","string"}},flag={{"type","boolean"}},number={{"type","integer"}};
        J common={{"revision",text},{"requestId",text},{"name",text},{"index",number}};
        J keys=J::array({"revision","requestId","name"});
        const J ref={{"type","string"},{"minLength",1},{"maxLength",33},
                     {"pattern","^(c[0-9a-f]{32}|[A-Za-z][A-Za-z0-9_]{0,23})$"}};
        J variable={{"type","string"},{"pattern","^[A-Za-z][A-Za-z0-9_]{0,23}$"}};
        J field={{"type","object"},{"additionalProperties",false},{"required",J::array({"key","type","required"})},
            {"properties",{{"key",variable},{"type",{{"type","string"},{"enum",J::array({"text","integer","date","choice"})}}},
                {"required",flag},{"min",number},{"max",number},{"after",variable},{"choices",{{"type","integer"},{"minimum",2},{"maximum",24}}}}}};
        J inputSpecs={{"type","array"},{"minItems",1},{"maxItems",airinputs::limit},{"items",field},
            {"description","Descriptors in first-use order only. Copy the control.parameter schema. Optional tightening: require a field, narrow integer min/max, or link a date to an earlier date key via after. Never supply values, labels or credentials. Only the local owner can run."}};
        auto localOnly=[&](const char* title){
            result.back()["annotations"]={{"title",title},{"readOnlyHint",true},{"destructiveHint",false},
                                          {"idempotentHint",true},{"openWorldHint",false}};
        };
        add("pulse_interaction_catalog","List only shared website and Windows actions. Filters by kind or connection ID/alias. For the next page, send nextOffset as offset with the same revision and filters. No screen or site access.",
            {{"kind",{{"type","string"},{"enum",J::array({"browser","desktop"})}}},{"connection",ref},
             {"offset",{{"type","integer"},{"minimum",0},{"maximum",48}}},{"revision",text}},J::array());
        localOnly("List shared website and app actions");
        add("pulse_check_interaction","Build one manual draft from shared IDs or aliases in order. Never connects, runs or queues. Optional out is the last integer read. Use the returned draft with pulse_check_workflow or, after user review, pulse_propose_workflow.",
            {{"revision",text},{"connection",ref},{"parameters",inputSpecs},{"actions",{{"type","array"},{"minItems",1},{"maxItems",20},{"items",ref}}},
             {"timeout",{{"type","integer"},{"minimum",1},{"maximum",3600},{"description","Seconds for the entire step (default 120)."}}},
             {"out",{{"type","string"},{"pattern","^[A-Za-z][A-Za-z0-9_]{0,23}$"}}}},
            J::array({"revision","connection","actions"}));
        localOnly("Check a proposed sequence without running it");
        add("pulse_storage_watch","Simulate a daily low-space warning on the Windows system drive. Only queue=true requests a disabled draft for local review. No cleanup or guest actions.",
            {{"revision",text},{"requestId",text},{"time",{{"type","string"},{"description","Local HH:MM"}}},
             {"minimumGiB",{{"type","integer"},{"minimum",1},{"maximum",1024}}},
             {"language",{{"type","string"},{"enum",J::array({"en","ru"})}}},{"queue",flag}},
            J::array({"revision","requestId","time","minimumGiB"}));
        auto p=common;p["trigger"]={{"type","string"},{"enum",J::array({"login","daily","memory","resume"})}};
        p["time"]=text;p["threshold"]=number;keys.push_back("trigger");
        add("pulse_propose_rule","Draft a Windows notification or change timing of an existing notification. Daily uses HH:MM, memory uses threshold percent. Requires review.",p,keys);
        p=common;p.erase("index");p["kind"]={{"type","string"},{"enum",J::array({"note","wait"})}};
        p["gate"]=text;p["delay"]=number;p["limit"]=number;p["timeout"]=number;
        add("pulse_propose_component","Draft a wait or notification for the workflow editor. Optional gate ready/time/net/cpu/ram/port, limit, delay and timeout in seconds. Requires review.",p,J::array({"revision","requestId","name","kind"}));
        auto wf=common;
        wf["trigger"]={{"type","string"},{"enum",workflowTriggers()}};
        wf["event"]={{"type","string"},{"enum",J::array({"cpu","free","battery","batteryPower","ac","online","removable","game","foreground","fullscreen","exit"})}};
        wf["eventValue"]=number;wf["eventApp"]=text;
        wf["triggerMachine"]=text;wf["triggerService"]=text;wf["beforeQueue"]=flag;
        wf["folders"]={{"type","array"},{"maxItems",4},{"items",{{"type","string"},{"maxLength",48}}},
                       {"description","Visual group path inside the host. Does not change the trigger."}};
        wf["canvasHost"]={{"type","string"},{"description","Visual WSL context only. Empty for Windows."}};
        wf["time"]=text;wf["threshold"]=number;wf["triggerApp"]=text;wf["startAt"]=number;
        J node={{"kind",{{"type","string"},{"enum",nodeKinds()}}},
            {"name",text},{"machine",text},{"gate",{{"type","string"},{"enum",J::array({"time","ready","net","cpu","ram","port"})}}},
            {"limit",number},{"delay",number},{"timeout",number},{"okTo",number},{"failTo",number}};
        for(auto keyName:{"sensor","subject","arg","arg2","op","out"})node[keyName]=text;
        node["sensor"]["enum"]=J::array({"number","bool","cpu","memory","free","vm","disk","battery","ac","hour","online","tcp","serviceUp","appUp","distroUp","unitUp","wslFree","uptime","foreground","fullscreen","removable"});
        node["tune"]={{"type","string"},{"enum",J::array({"pace","awake"})}};node["minutes"]=number;node["level"]=number;
        node["value"]={{"type",J::array({"integer","boolean"})}};node["upper"]=number;node["format"]=flag;
        node["op"]["description"]="Compare gt/ge/lt/le/eq/ne or inclusive between and its complement outside (value through upper). Logic and/or/not.";
        for(auto f:{"connection","payload","method","pointer","severity"})node[f]=text;
        node["channels"]={{"type","array"},{"items",text},{"maxItems",3}};
        node["parameters"]=inputSpecs;
        node["actions"]={{"type","array"},{"items",text},{"minItems",1},{"maxItems",20}};
        node["expect"]=number;node["retries"]=number;
        node["loops"]=number;node["interval"]=number;
        J partSchema={{"type","object"},{"properties",{{"name",text},{"startAt",number},{"steps",{{"type","array"},{"items",{{"type","object"}}},{"minItems",1},{"maxItems",20}}}}},
            {"required",J::array({"name","startAt","steps"})},{"additionalProperties",false}};
        node["parts"]={{"type","array"},{"items",{{"oneOf",J::array({number,partSchema})}}},{"minItems",1},{"maxItems",4}};
        wf["steps"]={{"type","array"},{"minItems",1},{"maxItems",20},{"items",{{"type","object"},
            {"properties",node},{"required",J::array({"name","kind","okTo"})},{"additionalProperties",false}}}};
        add("pulse_propose_workflow","Draft a disabled workflow for local review. Zero-based startAt and okTo (-1 ends). Omit failTo to stop on error. All steps reachable, no cycles. Daily needs time HH:MM, memory threshold 1..100, app triggerApp, wsl triggerMachine, service triggerService and optional triggerMachine for WSL. System needs event plus eventApp (EXE name for game, foreground or exit) or eventValue (CPU or battery percent, free MiB). Tune needs tune, minutes 5/15/30/60, level (pace 5/10 seconds, awake 0 sleep or 1 display). Login accepts beforeQueue. Distro requires machine=name, unit requires machine. No shell, paths or arguments. Delay 0..3600, timeout 1..3600 seconds. Gate limit is CPU %, free MiB or TCP port. Probe writes out. Compare arg with integer value using op ge/gt/le/lt/eq/ne into out. Logic and/or/not takes arg, arg2 and writes out. Branch tests boolean arg. Format true expands {id} in note/log. Parts are inline {name,startAt,steps} objects or saved check indices for sub, repeat (loops 1..10, interval seconds) or parallel (2..4). Only sub supports nested groups and host actions. Maximum depth 4. Optional index proposes a replacement.",wf,J::array({"revision","requestId","name","trigger","startAt","steps"}));
        add("pulse_inspect_workflow","Analyze a saved workflow by zero-based rule index. Returns structure and ordered action IDs only for authorized workflows. No paths, private names, messages or command arguments.",{{"revision",text},{"index",number}},J::array({"revision","index"}));
        wf["sample"]={{"type","object"},{"description","Dry run only. Supply a zero-based target or a one-based trace targetPath. No commands or real readings."},
            {"additionalProperties",false},{"properties",{{"cpu",number},{"memory",number},{"diskMiB",number},{"freeMiB",number},
                {"online",flag},{"portReady",flag},{"target",number},{"targetPath",text},
                {"outcome",{{"type","string"},{"enum",J::array({"ok","fail","timeout","cancel"})}}},
                {"inputs",{{"type","object"},{"maxProperties",64},{"description","Sensor output names mapped to an integer, boolean or null for unavailable. No constants."},
                    {"additionalProperties",{{"type",J::array({"integer","boolean","null"})}}}}}}}};
        add("pulse_check_workflow","Check a proposed workflow without saving or executing. Same input as pulse_propose_workflow. Returns redacted topology and typed outputs.",wf,J::array({"revision","requestId","name","trigger","startAt","steps"}));
        J change={{"index",number},{"branch",number}};
        J edit={{"revision",text},{"requestId",text},{"index",number},{"copyAs",text},
            {"folders",wf.at("folders")},{"canvasHost",text},{"beforeQueue",flag},
            {"trigger",wf.at("trigger")},{"event",wf.at("event")},{"eventValue",number},{"eventApp",text},{"triggerMachine",text},{"triggerService",text},{"triggerApp",text},{"time",text},{"threshold",number},
            {"path",{{"type","array"},{"maxItems",4},{"items",{{"type","object"},{"properties",change},{"required",J::array({"index","branch"})},{"additionalProperties",false}}}}},
            {"startAt",number},{"node",number},{"okTo",number},{"failTo",number},{"delay",number},{"timeout",number},{"on",flag}};
        edit["edits"]={{"type","array"},{"minItems",1},{"maxItems",32},{"items",{
            {"type","object"},{"properties",{{"op",{{"type","string"},{"enum",J::array({"move","remove","set","insert","replace"})}}},
            {"node",number},{"ref",text},{"to",number},{"okTo",number},{"failTo",number},{"on",flag},{"delay",number},{"timeout",number},
            {"step",{{"type","object"},{"properties",node},{"additionalProperties",false}}}}},
            {"required",J::array({"op","node"})},{"additionalProperties",false}}}};
        add("pulse_revise_workflow","Draft a disabled copy or revision without reading private fields. Zero-based path of group indices and branches, then optional node to rewire, bypass or retime. failTo -1 clears failure. copyAs creates a copy. Optional folders, canvasHost, trigger fields as for pulse_propose_workflow and beforeQueue. Optional ordered edits: set, move (reindex preserving links), remove (bypass via success; no failure port), insert (on success after node, default delay 0), replace (supply a complete step without ports, retain identity, enabled state and ports). Indices refer to the current state after previous edits. Optional ref checks step identity. Local review required.",edit,J::array({"revision","requestId","index"}));
        edit["sample"]=wf.at("sample");
        add("pulse_check_revision","Validate a revision exactly like pulse_revise_workflow and return redacted topology without queuing.",edit,J::array({"revision","requestId","index"}));
        if(canRequest())add("pulse_propose_optimization","Request a temporary dashboard refresh interval (trial: pace and minutes required) or end a trial previously requested by MCP (undoTrial: no pace or minutes). Use sampleToken from pulse_check_optimization and a fresh summary revision. Requires local confirmation.",
            {{"revision",text},{"requestId",text},{"sampleToken",text},{"action",{{"type","string"},{"enum",J::array({"trial","undoTrial"})}}},
             {"pace",{{"type","integer"},{"enum",J::array({5,10})}}},{"minutes",{{"type","integer"},{"enum",J::array({5,15,30,60})}}}},
            J::array({"revision","requestId","sampleToken","action"}));
        if(canRequest())add("pulse_request_action","Request run of an enabled manual workflow, cancellation of that run, or restore of the last board checkpoint. Requires local confirmation.",
            {{"revision",text},{"requestId",text},{"action",{{"enum",J::array({"run","cancel","restore"})},{"type","string"}}},{"index",number}},
            J::array({"revision","requestId","action"}));
    }
    return result;
}
J schemaFor(const string& name){
    for(auto& tool:tools(2))if(tool.at("name")==name)return tool.at("inputSchema").at("properties");
    throw std::runtime_error("unknown tool");
}
J wiredCopy(const J& original){
    require(flow::validChain(original));
    auto wf=original;wf["on"]=true;
    if(wf.at("v")==1){
        wf["v"]=2;wf["startAt"]=0;
        int idx=0,n=int(wf.at("graph").size());
        for(auto& step:wf["graph"]){
            int next=++idx<n?idx:-1;
            step["okTo"]=step.at("on")==true&&step.value("finish",false)?-1:next;
            if(!step.contains("failTo")&&step.at("skip")==true&&next>=0)step["failTo"]=next;
            step.erase("finish");step["skip"]=false;
        }
    }
    wf.erase("board");
    return wf;
}
#include "forecast.hpp"
string stepRef(const J& row){
    return modes::token("s",row.contains("stepId")?row.at("stepId"):row);
}
J topology(const J& wf,bool sharedActions=false){
    J outline=J::array();
    int idx=0;
    for(auto& e:wf.at("graph")){
        J info={{"index",idx++},{"ref",stepRef(e)}};
        for(auto prop:{"kind","gate","okTo","failTo","on","delay","timeout","loops","interval"})
            if(e.contains(prop))info[prop]=e.at(prop);
        if(connections::handles(e.at("kind"))&&e.contains("out"))info["output"]="integer";
        if(sharedActions&&connections::interactiveKind(e.at("kind"))){
            // Only already authorized opaque IDs can be joined to the shared
            // catalog. A local-only action keeps the entire plan redacted.
            info["connection"]=e.at("connection");
            info["actions"]=e.at("actions");
            if(e.contains("parameters"))info["parameters"]=e.at("parameters");
        }
        if(e.at("kind")=="tune"){
            info["setting"]=e.at("tune");info["minutes"]=e.at("minutes");
            if(e.at("tune")=="priority")info["preserveOnly"]=true;
            else info["level"]=e.at("level");
        }
        if(e.at("kind")=="probe")info["output"]=flow::graphOps::numeric(e.at("sensor"))?"integer":"boolean";
        if(e.at("kind")=="logic"||e.at("kind")=="compare")info["output"]="boolean";
        if(flow::graphOps::oneOf(e.at("kind"),{"app","script","builtin"}))info["preserveOnly"]=true;
        if(flow::graphOps::group(e.at("kind"))){
            info["branches"]=e.at("parts").size();
            for(auto& child:e.at("parts"))info["parts"].push_back(topology(child,sharedActions));
        }
        outline.push_back(info);
    }
    J result={{"startAt",wf.at("startAt")},{"steps",outline}};
    if(wf.contains("t")){
        result["trigger"]=wf.at("t");
        result["source"]=wf.value("windows",true)?"windows":"wsl";
        if(wf.at("t")==8)result["event"]=wf.at("watch").at("kind");
        if(wf.at("t")==0)result["beforeQueue"]=wf.value("beforeQueue",false);
    }
    return result;
}
J inspect(const J& args){
    require(args.size()==2&&args.at("revision")==stamp());
    auto list=load(ruleKey,J::array());
    require(list.is_array()&&modes::integer(args.at("index"),0,int(list.size())-1));
    auto& original=list.at(args.at("index").get<size_t>());
    auto support=supported(original);
    if(support=="invalid_or_unsupported")return {{"supported",false},{"reason",support},{"editable",false}};
    auto wf=wiredCopy(original);
    auto result=topology(wf,support=="ok");
    result["support"]=support;
    result["editable"]=support=="ok";
    result.update(J{{"trigger",wf.at("t")},{"enabled",original.at("on")},
        {"folderDepth",wf.contains("folders")?wf.at("folders").size():0},
        {"context",wf.value("canvasHost",wf.value("machine","")).empty()?"windows":"wsl"},
        {"connected",flow::validWires(wf)},{"canNest",flow::validPart(wf)},{"trace",J::array()}});
    // Registry records are untrusted. Export only numeric locations, durations and known statuses.
    auto route=flow::routeKey(original);
    auto runs=load(flow::runsKey,J::array());
    if(runs.is_array())for(auto& run:runs){
        if(!run.is_object()||run.value("id","")!=route||!run.contains("events")||!run.at("events").is_array())continue;
        J clean=J::array();
        for(auto& event:run.at("events")){
            if(!event.is_array()||event.size()!=3||!event[0].is_string()||!event[1].is_string()||!event[2].is_number_unsigned())continue;
            auto path=event[0].get<string>();
            if(path.size()<=24&&path.find_first_not_of("1234567890/")==string::npos&&flow::graphOps::oneOf(event[1],
                {"ok","yes","no","failed","disabled","profile","timeout","missing","invalid","paused","cancelled","blocked"})&&clean.size()<128)
                clean.push_back(event);
        }
        result["trace"]=clean;
    }
    require(accessLevel()==2&&args.at("revision")==stamp());
    return result;
}
// Copied branches become distinct objects. Re-evaluating the same pending
// request must return the same IDs without persisting an extra draft.
void identify(J& wf,const J& args,bool renew=false){
    auto seed=modes::token("p",J::array({args.at("revision"),args.at("requestId")}));
    if(renew||!wf.contains("flowId"))wf["flowId"]=modes::token("f",seed);
    int ordinal=0;
    auto visit=[&](auto& self,J& graph,int depth)->void{
        require(depth<=4);
        for(auto& step:graph.at("graph")){
            ++ordinal;
            if(renew||!step.contains("stepId"))step["stepId"]=modes::token("n",J::array({seed,ordinal}));
            if(flow::graphOps::group(step.at("kind")))for(auto& part:step.at("parts"))self(self,part,depth+1);
        }
    };
    visit(visit,wf,0);
}
bool permittedField(const string& type,const string& field){
    using flow::graphOps::oneOf;
    if(oneOf(field,{"kind","name","machine","gate","limit","delay","timeout","okTo","failTo"}))return true;
    if(type=="tune")return oneOf(field,{"tune","level","minutes"});
    if(type=="probe")return oneOf(field,{"out","sensor","subject","value"});
    if(type=="logic")return oneOf(field,{"out","arg","arg2","op"});
    if(type=="compare")return oneOf(field,{"out","arg","op","value","upper"});
    if(type=="branch")return field=="arg";
    if(type=="repeat")return oneOf(field,{"parts","interval","loops"});
    if(type=="parallel"||type=="sub")return field=="parts";
    if(type=="note"||type=="log")return field=="format";
    if(type=="channel")return oneOf(field,{"connection","channels","payload","severity"});
    if(type=="http")return oneOf(field,{"connection","method","payload","expect","pointer","retries","out"});
    if(connections::interactiveKind(type))return oneOf(field,{"connection","actions","parameters","out"});
    return false;
}
J decodeSteps(const J& rowsIn,const J& list,const J& schema,int initialDepth=0){
        auto& allowed=schema.at("steps").at("items").at("properties");
        auto decode=[&](auto& self,const J& rows,int depth)->J{
        require(depth<=4&&rows.is_array()&&!rows.empty()&&rows.size()<=20);
        J graph=J::array();
        for(auto& row:rows){
            require(row.is_object());
            for(auto& [keyName,v]:row.items()){
                require(allowed.contains(keyName)&&permittedField(row.at("kind"),keyName));
                auto& fieldType=allowed.at(keyName).at("type");
                require(keyName=="value"?v.is_number_integer()||v.is_boolean():fieldType=="array"?v.is_array():
                    fieldType=="boolean"?v.is_boolean():fieldType=="integer"?v.is_number_integer():v.is_string());
            }
            auto type=row.at("kind").get<string>();
            require(type=="tune"||type=="note"||type=="wait"||type=="distro"||type=="unit"||type=="service"||flow::graphOps::operation(type));
            auto item=flow::migration(type,row.at("name"),row.value("machine",""),"");
            item["okTo"]=row.at("okTo");item["delay"]=0;item["gate"]="time";
            for(auto field:{"delay","gate","limit","timeout","failTo"})if(row.contains(field))item[field]=row.at(field);
            if(type=="tune"){
                require(flow::graphOps::oneOf(row.at("tune"),{"pace","awake"}));
                for(auto prop:{"tune","minutes","level"})item[prop]=row.at(prop);
            }
            if(type=="probe")require(row.at("sensor")!="fileExists");
            if(flow::graphOps::operation(type)){
                for(auto prop:{"sensor","subject","out","arg","arg2","op","value","upper","loops","interval"})if(row.contains(prop))item[prop]=row.at(prop);
                if(type=="probe"&&row.at("sensor")=="appUp")require(row.contains("subject"));
            }
            if(connections::handles(type)){
                for(auto prop:{"connection","channels","actions","parameters","payload","method","pointer","severity","expect","retries"})
                    if(row.contains(prop))item[prop]=row.at(prop);
                connections::authorize(item,true);
            }
            if(row.contains("format"))item["format"]=row.at("format");
            if(flow::graphOps::group(type)){
                require(row.at("parts").size()<=4);item["parts"]=J::array();
                for(auto& ref:row.at("parts")){
                    if(ref.is_object()){
                        require(ref.size()==3&&library::validName(ref.at("name")));
                        auto nested=self(self,ref.at("steps"),depth+1);
                        item["parts"].push_back(J{{"name",ref.at("name")},{"v",2},{"on",true},{"startAt",ref.at("startAt")},{"graph",std::move(nested)}});
                        continue;
                    }
                    require(modes::integer(ref,0,int(list.size())-1));
                    auto part=wiredCopy(list.at(ref.get<size_t>()));require(flow::validPart(part));
                    for(auto& child:part.at("graph"))child.erase("stepId");
                    item["parts"].push_back(J{{"name",part.at("name")},{"v",2},{"on",true},{"startAt",part.at("startAt")},{"graph",part.at("graph")}});
                }
            }
            graph.push_back(std::move(item));
        }
        return graph;
        };
    return decode(decode,rowsIn,initialDepth);
}
void checkTargets(const J& graph){
    for(auto& step:graph.at("graph")){
        if(connections::handles(step.at("kind")))connections::authorize(step,true);
        if(flow::graphOps::group(step.at("kind")))for(auto& part:step.at("parts"))checkTargets(part);
    }
}
// Remap every port atomically. Never turn a removed failure branch into a success.
void editBatch(J& wf,const J& edits,const J& list){
    require(edits.is_array()&&!edits.empty()&&edits.size()<=32);
    auto& nodes=wf.at("graph");
    for(auto& edit:edits){
        int count=int(nodes.size());
        require(edit.is_object()&&modes::integer(edit.at("node"),0,count-1));
        const int from=edit.at("node");const auto action=edit.at("op").get<string>();
        auto& editedNode=nodes.at(from);
        if(edit.contains("ref"))require(edit.at("ref")==stepRef(editedNode));
        for(auto& [prop,v]:edit.items()){
            if(prop=="op"||prop=="node"||prop=="ref")continue;
            if(action=="set")require((prop=="on"&&v.is_boolean())||
                (flow::graphOps::oneOf(prop,{"okTo","failTo","delay","timeout"})&&v.is_number_integer()));
            else require((action=="move"&&prop=="to")||((action=="insert"||action=="replace")&&prop=="step"));
        }
        if(action=="set"){
            for(auto prop:{"delay","timeout","okTo","failTo","on"})if(edit.contains(prop)){
                if(string(prop)=="failTo"&&edit.at(prop)==-1)editedNode.erase(prop);
                else editedNode[prop]=edit.at(prop);
            }
            continue;
        }
        if(action=="insert"||action=="replace"){
            require((action=="replace"||count<20)&&edit.at("step").is_object());
            auto step=edit.at("step");require(!step.contains("failTo")&&!step.contains("okTo"));
            step["okTo"]=editedNode.at("okTo");
            auto built=decodeSteps(J::array({step}),list,schemaFor("pulse_propose_workflow"));
            if(action=="replace"){
                auto replacement=built.at(0);
                for(auto prop:{"stepId","failTo","on"})if(editedNode.contains(prop))replacement[prop]=editedNode.at(prop);
                editedNode=std::move(replacement);
            }else{
                editedNode["okTo"]=count;nodes.push_back(built.at(0));
            }
            continue;
        }
        std::vector<int> order;
        for(int i=0;i<count;++i)if(i!=from)order.push_back(i);
        if(action=="move"){
            require(modes::integer(edit.at("to"),0,count-1));
            order.insert(order.begin()+edit.at("to").get<int>(),from);
        }else require(action=="remove"&&count>1&&!editedNode.contains("failTo"));
        auto remap=[&](int i){
            if(action=="remove"&&i==from)i=editedNode.at("okTo");
            if(i==-1)return -1;
            auto at=std::find(order.begin(),order.end(),i);require(at!=order.end());
            return int(at-order.begin());
        };
        wf["startAt"]=remap(wf.at("startAt"));
        J updated=J::array();
        for(int i:order){
            auto next=nodes.at(i);next["okTo"]=remap(next.at("okTo"));
            if(next.contains("failTo")){
                auto target=remap(next.at("failTo"));require(target>=0);next["failTo"]=target;
            }
            updated.push_back(std::move(next));
        }
        nodes=std::move(updated);
    }
    wf.erase("board");
}
// Both the desktop and MCP ask for the same constrained, inert graph. Nothing
// from an approved cleanup (folders, exclusions or permission) can be replayed.
J storageWatch(const J& args){
    require(args.is_object()&&args.dump().size()<=900);
    for(const auto& [fieldName,item]:args.items()){
        require(flow::graphOps::oneOf(fieldName,{"revision","requestId","time","minimumGiB","language","queue"}));
        if(fieldName=="queue")require(item.is_boolean());
    }
    const auto lang=args.value("language","en");
    require((lang=="en"||lang=="ru")&&modes::integer(args.at("minimumGiB"),1,1024));
    require(args.at("time").is_string()&&args.at("time").get<string>().size()==5);
    const int limitMiB=args.at("minimumGiB").get<int>()*1024;
    const bool ru=lang=="ru";
    auto chain=J::array({
        J{{"name",ru?"Свободно на системном диске":"Free space on the system drive"},{"kind","probe"},
            {"sensor","disk"},{"out","available"},{"okTo",1}},
        J{{"name",ru?"Места меньше порога":"Below the free space threshold"},{"kind","compare"},{"arg","available"},
            {"op","lt"},{"value",limitMiB},{"out","low"},{"okTo",2}},
        J{{"name",ru?"Нужно предупредить?":"Notify?"},{"kind","branch"},{"arg","low"},{"okTo",3},{"failTo",4}},
        J{{"name",ru?"Мало места на системном диске · {available} МиБ":"System drive low · {available} MiB free"},
            {"kind","note"},{"format",true},{"okTo",-1}},
        J{{"name",ru?"Свободного места достаточно":"Free space is sufficient"},{"kind","log"},{"okTo",-1}}
    });
    return {{"name",ru?"Место на системном диске":"System drive space"},{"revision",args.at("revision")},
        {"requestId",args.at("requestId")},{"trigger","daily"},{"time",args.at("time")},{"startAt",0},{"steps",std::move(chain)}};
}
J prepare(const string& kind,const J& args){
    if(kind=="pulse_storage_watch"){
        require(args.value("queue",false));
        return prepare("pulse_propose_workflow",storageWatch(args));
    }
    if(kind=="pulse_propose_optimization")return diagnosis::proposal(args);
    if(connections::scope::active){
        require(kind=="pulse_propose_workflow"&&args.at("trigger")=="manual"&&args.size()==6);
        for(auto field:{"revision","requestId","name","startAt","steps"})require(args.contains(field));
        for(auto& step:args.at("steps")){
            require(connections::interactiveKind(step.at("kind")));
            for(auto& [field,v]:step.items())require(connections::oneOf(field,{"name","kind","connection","actions","parameters","delay","timeout","okTo","failTo","out"}));
        }
    }
    if(kind=="pulse_request_action"){
        require(canRequest()&&args.at("revision")==stamp()&&library::validName(args.at("requestId")));
        auto action=args.at("action").get<string>();
        require(flow::graphOps::oneOf(action,{"run","cancel","restore"}));
        J info={{"operation",action},{"id",args.at("requestId")}};
        if(action=="restore"){
            require(!connections::scope::locked()&&args.size()==3&&vault::present(L"CanvasRestore.v1"));
            info["token"]=load(L"CanvasStudio.v1",J::object()).at("token");
        }else{
            auto list=load(ruleKey,J::array());
            require(args.size()==4&&list.is_array()&&modes::integer(args.at("index"),0,int(list.size())-1));
            const auto& wf=list.at(args.at("index").get<size_t>());
            require(flow::validChain(wf)&&wf.at("on")==true&&wf.at("t")==7&&!airinputs::has(wf.at("graph")));
            checkTargets(wf);
            info["index"]=args.at("index");info["title"]=wf.at("name");info["route"]=flow::routeKey(wf);
        }
        return info;
    }
    if(kind=="pulse_revise_workflow"){
        require(args.is_object()&&args.dump().size()<=16384&&args.at("revision")==stamp()&&library::validName(args.at("requestId")));
        auto fields=schemaFor(kind);
        for(auto& [keyName,v]:args.items()){
            auto t=fields.at(keyName).at("type");
            require(t=="array"?v.is_array():t=="integer"?v.is_number_integer():t=="boolean"?v.is_boolean():v.is_string());
        }
        auto list=load(ruleKey,J::array());require(list.is_array()&&modes::integer(args.at("index"),0,int(list.size())-1));
        int idx=args.at("index");
        if(connections::scope::locked())checkTargets(list.at(idx));
        auto draft=wiredCopy(list.at(idx));
        if(list.at(idx).contains("board"))draft["board"]=list.at(idx).at("board");
        if(args.contains("copyAs")){
            require(list.size()<64&&library::validName(args.at("copyAs")));
            draft["name"]=args.at("copyAs");draft.erase("canvasId");draft.erase("flowId");idx=-1;
        }
        for(auto prop:{"folders","canvasHost"})if(args.contains(prop))draft[prop]=args.at(prop);
        bindEvent(draft,args);
        auto* graph=&draft;
        if(args.contains("path")){
            require(args.at("path").size()<=4);
            for(auto& item:args.at("path")){
                require(item.size()==2&&modes::integer(item.at("index"),0,19)&&modes::integer(item.at("branch"),0,3));
                auto& node=graph->at("graph").at(item.at("index").get<size_t>());
                require(flow::graphOps::group(node.at("kind")));
                graph=&node.at("parts").at(item.at("branch").get<size_t>());
            }
        }
        if(args.contains("startAt"))(*graph)["startAt"]=args.at("startAt");
        for(auto prop:{"okTo","failTo","delay","timeout","on"})if(args.contains(prop)){
            require(modes::integer(args.at("node"),0,19));
            auto& target=graph->at("graph").at(args.at("node").get<size_t>());
            if(string(prop)=="failTo"&&args.at(prop)==-1)target.erase(prop);
            else target[prop]=args.at(prop);
        }
        if(args.contains("edits"))editBatch(*graph,args.at("edits"),list);
        identify(draft,args,idx<0);draft["on"]=true;
        require(flow::validChain(draft));checkTargets(draft);draft["on"]=false;
        return {{"workflow",true},{"profile",false},{"index",idx},{"value",draft},{"id",args.at("requestId")}};
    }
    const bool component=kind=="pulse_propose_component";
    const bool workflow=kind=="pulse_propose_workflow";
    require(workflow||component||kind=="pulse_propose_rule");
    require(args.is_object()&&args.dump().size()<=(workflow?16384u:2048u)&&args.at("revision")==stamp()&&
        library::validName(args.at("name"))&&library::validName(args.at("requestId")));
    auto schema=schemaFor(kind);
    for(auto& [keyName,v]:args.items()){
        require(schema.contains(keyName));auto type=schema.at(keyName).at("type");
        require(type=="array"?v.is_array():type=="integer"?v.is_number_integer():type=="boolean"?v.is_boolean():v.is_string());
    }
    if(workflow){
        auto list=load(ruleKey,J::array());require(list.is_array());
        if(args.contains("index"))require(modes::integer(args.at("index"),0,int(list.size())-1)&&
            flow::validChain(list.at(args.at("index").get<size_t>())));
        if(args.contains("index")&&connections::scope::locked())checkTargets(list.at(args.at("index").get<size_t>()));
        auto& draftSteps=args.at("steps");
        require(!draftSteps.empty()&&draftSteps.size()<=20);
        require(args.contains("trigger"));
        J wf={{"name",args.at("name")},{"script",0},{"on",true},{"v",2},{"a",2},{"next",-1},
              {"startAt",args.at("startAt")},{"graph",J::array()}};
        bindEvent(wf,args);
        if(wf.at("t")==0&&args.contains("index")&&!args.contains("beforeQueue")){
            const auto& prior=list.at(args.at("index").get<size_t>());
            if(prior.contains("beforeQueue"))wf["beforeQueue"]=prior.at("beforeQueue");
        }
        for(auto field:{"folders","canvasHost"}){
            if(args.contains(field))wf[field]=args.at(field);
            else if(args.contains("index")){
                const auto& prior=list.at(args.at("index").get<size_t>());
                if(prior.contains(field))wf[field]=prior.at(field);
            }
        }
        wf["graph"]=decodeSteps(draftSteps,list,schema);
        if(args.contains("index")){
            const auto& original=list.at(args.at("index").get<size_t>());
            if(original.contains("flowId"))wf["flowId"]=original.at("flowId");
        }
        identify(wf,args);
        // Validate as enabled to reject unreachable actions, then return an inert draft.
        require(flow::validChain(wf));checkTargets(wf);wf["on"]=false;
        return {{"workflow",true},{"profile",false},{"index",args.value("index",-1)},{"value",wf},{"id",args.at("requestId")}};
    }
    if(component){
        require(args.at("kind")=="note"||args.at("kind")=="wait");
        auto step=flow::migration(args.at("kind"),args.at("name"),"","");
        for(auto k:{"gate","delay","limit","timeout"})if(args.contains(k))step[k]=args.at(k);
        require(flow::valid(step));
        return {{"component",true},{"profile",false},{"index",-1},{"value",step},{"id",args.at("requestId")}};
    }
    auto list=load(ruleKey,J::array());
    if(args.contains("index"))require(modes::integer(args.at("index"),0,int(list.size())-1));
    int pos=args.value("index",-1);
    J candidate;
    {
        require(pos>=0||list.size()<64);
        if(pos>=0){
            auto& prev=list.at(pos);
            require(validRule(prev)&&!prev.contains("graph")&&prev.value("windows",false)&&prev["a"]==2&&prev["next"]==-1);
        }
        auto t=args.at("trigger");int trigger=t=="login"?0:t=="daily"?1:t=="memory"?3:t=="resume"?5:-1;
        require(trigger>=0&&(trigger!=1||args.contains("time"))&&(trigger!=3||args.contains("threshold")));
        candidate={{"windows",true},{"machine",""},{"name",args.at("name")},{"t",trigger},{"c",trigger==3?2:0},
            {"a",2},{"next",-1},{"unit",""},{"script",0},{"time",args.value("time","09:00")},{"on",pos>=0&&list[pos]["on"]==true},
            {"limit",args.contains("threshold")?args.at("threshold"):J(85)}};
        require(validRule(candidate));
    }
    return {{"profile",false},{"index",pos},{"value",candidate},{"id",args.at("requestId")}};
}
J watchPreview(const J& args,bool desktop=false){
    auto workflowDraft=prepare("pulse_propose_workflow",storageWatch(args)).at("value");
    int at=args.at("minimumGiB").get<int>()*1024;
    J result={{"queued",false},{"applied",false},{"readOnly",true},{"systemDrive",true},
              {"time",args.at("time")},{"minimumMiB",at},{"workflow",topology(workflowDraft)}};
    result["low"]=Forecast{}.simulate(workflowDraft,{{"diskMiB",at-1}});
    result["enough"]=Forecast{}.simulate(workflowDraft,{{"diskMiB",at}});
    if(desktop)result["draft"]=std::move(workflowDraft);
    return result;
}
#include "agent_interaction.hpp"
J invoke(const string& name,const J& params,int level){
    require(level>0&&params.is_object());
    if(name=="pulse_summary"){require(params.empty());return description();}
    if(name=="pulse_check_optimization")return diagnosis::check(params);
    require(level==2);
    if(interactionTool(name))return interactionQuery(name,params);
    if(name=="pulse_storage_watch"&&!params.value("queue",false))return watchPreview(params);
    if(name=="pulse_inspect_workflow")return inspect(params);
    if(name=="pulse_check_workflow"||name=="pulse_check_revision"){
        J args=params;auto sampleData=J::object();
        if(args.contains("sample")){sampleData=args.at("sample");args.erase("sample");}
        auto check=prepare(name=="pulse_check_revision"?"pulse_revise_workflow":"pulse_propose_workflow",args).at("value");
        auto result=topology(check);
        result["forecast"]=Forecast{}.simulate(check,sampleData);
        auto before=load(ruleKey,J::array());
        bool replace=args.contains("index")&&!args.contains("copyAs");
        auto prior=replace?before.at(args.at("index").get<size_t>()):J::object();
        auto previousGraph=prior.value("graph",J::array());
        size_t changed=0;
        for(size_t i=0;i<check.at("graph").size();++i)
            if(i>=previousGraph.size()||check.at("graph").at(i)!=previousGraph.at(i))++changed;
        result["review"]={{"replaces",replace},{"changedSteps",changed},{"before",previousGraph.size()},{"after",check.at("graph").size()},
            {"newTrigger",check.at("t")},{"disabled",true},{"localApproval",true},{"revision",stamp()}};
        result["valid"]=true;result["queued"]=false;return result;
    }
    Guard lock;
    auto proposal=prepare(name,params);
    if(accessLevel()!=2||!stored(boxKey).empty()||stored(lastKey)==wide(proposal.at("id"))||replay(proposal.at("id")))throw std::runtime_error("pending");
    J envelope={{"name",name},{"params",params}};
    if(auto* owner=connections::scope::active){
        require(owner->at("propose")==true);
        envelope["client"]=owner->at("id");envelope["grant"]=owner->at("revision");
    }
    auto payload=dump(envelope);
    storeText(boxKey,payload);require(stored(boxKey)==payload);
    audit(proposal.at("id"),"pending");
    return {{"queued",true},{"applied",false},{"review","Airkeep > Settings > MCP"}};
}
#include "action_rpc.hpp"
struct Session{
    bool hello{},initializedClient{},structured{};
    string mailHash,actionHash;
    J respond(const J& j){
        J id=j.is_object()&&j.contains("id")?j.at("id"):J(nullptr);
        auto error=[&](int code,string message)->J{return {{"jsonrpc","2.0"},{"id",id},{"error",{{"code",code},{"message",message}}}};};
        if(j.is_discarded())return error(-32700,"Parse error");
        if(!j.is_object()||!j.contains("method")||!j.at("method").is_string()||!j.contains("jsonrpc")||j.at("jsonrpc")!="2.0")
            return error(-32600,"Invalid request");
        string method=j.at("method");
        if(!j.contains("id")){
            if(hello&&method=="notifications/initialized")initializedClient=true;
            return nullptr;
        }
        if(!id.is_number_integer()&&!id.is_string())return error(-32600,"Invalid id");
        const bool messaging=!mailHash.empty(),scoped=!actionHash.empty();
        J owner;
        std::optional<Guard> transaction;
        std::optional<connections::scope::Binding> sessionBinding;
        if(scoped){
            try{
                require(!messaging);
                transaction.emplace();
                owner=clients::identity(actionHash);
                sessionBinding.emplace(owner);
            }catch(...){return error(-32001,"Action key unavailable");}
        }
        auto availableTools=[&](int level){return scoped?actionTools(owner):messaging?letterbox::tools(level):tools(level);};
        int level=messaging?letterbox::access(mailHash):accessLevel();if(!level)return error(-32001,"MCP disabled in Airkeep");
        J result=J::object();
        try{
            // Modern clients may start with any method. Client identity is
            // optional display metadata and can never select an access level.
            constexpr auto versionField="io.modelcontextprotocol/protocolVersion";
            constexpr auto capsField="io.modelcontextprotocol/clientCapabilities";
            constexpr auto infoField="io.modelcontextprotocol/clientInfo";
            constexpr auto currentVersion="2026-07-28";
            auto paramsAt=j.find("params");
            const J* meta=paramsAt!=j.end()&&paramsAt->is_object()&&paramsAt->contains("_meta")?&paramsAt->at("_meta"):nullptr;
            const bool modern=method=="server/discover"||(!hello&&method!="initialize")||
                (meta&&(meta->contains(versionField)||meta->contains(capsField)));
            if(modern){
                if(!meta||!meta->is_object()||!meta->contains(versionField)||!meta->at(versionField).is_string()||
                    !meta->contains(capsField)||!meta->at(capsField).is_object())
                    return error(-32602,"Request metadata must include protocolVersion and clientCapabilities");
                if(meta->contains(infoField)){
                    const auto& info=meta->at(infoField);
                    if(!info.is_object()||!info.contains("name")||!info.at("name").is_string()||
                       !info.contains("version")||!info.at("version").is_string())return error(-32602,"Invalid clientInfo");
                }
                if(meta->at(versionField)!=currentVersion){
                    auto rejected=error(-32022,"Unsupported protocol version");
                    rejected["error"]["data"]={{"supported",J::array({currentVersion})},{"requested",meta->at(versionField)}};
                    return rejected;
                }
            }
            if(modern&&method=="server/discover"){
                // Only advertise versions that accept per-request metadata.
                // Older clients keep using initialize on the same transport.
                result={{"supportedVersions",J::array({currentVersion})},{"capabilities",{{"tools",J::object()}}}};
            }else if(!modern&&method=="initialize"&&!hello){
                string ver=j.at("params").at("protocolVersion");
                if(ver!="2025-03-26"&&ver!="2025-06-18")ver="2025-11-25";
                result={{"protocolVersion",ver},{"capabilities",{{"tools",J::object()}}},{"serverInfo",{{"name",scoped?"airkeep-actions":"wsl-pulse"},{"version",PULSE_VERSION}}}};
                if(scoped)result["instructions"]=actionInstructions(owner);
                structured=ver!="2025-03-26";hello=true;
            }else if(method=="ping"){}
            else if(!modern&&!initializedClient)return error(-32602,"Initialize first");
            else if(method=="tools/list"){
                if(modern&&paramsAt->contains("cursor"))return error(-32602,"Invalid cursor");
                result["tools"]=availableTools(level);
            }else if(method=="tools/call"){
                auto& p=j.at("params");string name=p.at("name");
                if(modern){
                    if((p.contains("arguments")&&!p.at("arguments").is_object())||p.contains("inputResponses")||p.contains("requestState"))
                        return error(-32602,"Invalid tool request");
                    const auto available=availableTools(level);
                    if(std::none_of(available.begin(),available.end(),[&](const auto& t){return t.at("name")==name;}))
                        return error(-32602,"Unknown tool");
                }
                string text;
                try{auto params=p.value("arguments",J::object());
                    auto value=scoped?scopedInvoke(name,params,level,owner):
                        messaging?letterbox::invoke(mailHash,name,params):invoke(name,params,level);
                    text=value.dump();
                    if(scoped||(!messaging&&interactionTool(name))){
                        if(value.contains("valid")&&value.at("valid")==false)result["isError"]=true;
                        if(modern||structured)result["structuredContent"]=std::move(value);
                    }
                }
                catch(...){text=scoped?"Unavailable action, invalid draft or changed permission. Refresh the shared catalog.":messaging?"Message unavailable. Check access, input, expiry or rate limit.":"Invalid, duplicate, stale or unauthorized proposal. Read pulse_summary and review pending changes.";result["isError"]=true;}
                result["content"]=J::array({{{"type","text"},{"text",text}}});
            }else return error(-32601,"Unknown method");
            if(modern){
                result["resultType"]="complete";
                result["_meta"]={{"io.modelcontextprotocol/serverInfo",{{"name",scoped?"airkeep-actions":messaging?"airkeep-mail":"airkeep"},{"version",PULSE_VERSION}}}};
            }
        }catch(...){return error(-32602,"Invalid parameters");}
        return {{"jsonrpc","2.0"},{"id",id},{"result",result}};
    }
};
// A broken MCP launch must not enter the GUI path or start the login queue.
// Preserve the three exact supported command lines and fail closed for mixed
// or incomplete endpoint switches, including a quoted or mistyped suffix.
enum class Endpoint { Other, Invalid, General, Inbox, Actions };
Endpoint endpoint(wstring line){
    if(line.starts_with(L"--pulse-boot "))return Endpoint::Other;
    if(line==L"--mcp")return Endpoint::General;
    if(line==L"--mcp --inbox")return Endpoint::Inbox;
    if(line==L"--mcp --actions")return Endpoint::Actions;
    for(auto& c:line)if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';
    for(const auto* flag:{L"--mcp",L"--actions",L"--inbox"})
        if(line.find(flag)!=wstring::npos)return Endpoint::Invalid;
    return Endpoint::Other;
}
int run(bool messaging=false,bool actions=false){
    Session session;
    if(actions){
        if(messaging)return 3;
        try{session.actionHash=clients::fromEnvironment();clients::identity(session.actionHash);}catch(...){return 3;}
    }else if(GetEnvironmentVariableW(clients::variable,nullptr,0))return 3;
    else if(messaging){
        try{session.mailHash=letterbox::fromEnvironment();if(!letterbox::access(session.mailHash))return 3;}catch(...){return 3;}
    }else if(!accessLevel())return 3;
    auto input=GetStdHandle(STD_INPUT_HANDLE),output=GetStdHandle(STD_OUTPUT_HANDLE);
    if(GetFileType(input)!=FILE_TYPE_PIPE||GetFileType(output)!=FILE_TYPE_PIPE)return 4;
    char buf[4096];DWORD used{};string line;
    while(ReadFile(input,buf,sizeof(buf),&used,nullptr)&&used){
        for(DWORD i=0;i<used;++i){
            if(buf[i]!='\n'){if(line.size()>=32768)return 5;line+=buf[i];continue;}
            if(line.empty())continue;
            // Each graph adds a parts array, a branch, a steps array and a node.
            auto bounded=[](int n,J::parse_event_t,const J&){if(n>28)throw std::runtime_error("depth");return true;};
            J request;
            try{request=J::parse(line,bounded,false);}catch(...){return 6;}
            line.clear();
            auto response=session.respond(request);if(response.is_null())continue;
            auto text=response.dump()+"\n";DWORD written{};
            if(!WriteFile(output,text.data(),DWORD(text.size()),&written,nullptr)||written!=text.size())return 7;
        }
    }
    return 0;
}
J pendingDraft(const J& request){
    auto raw=stored(boxKey);
    require(!raw.empty()&&draftsEnabled()&&request.at("token")==modes::token("d",utf(raw)));
    return restoreDraft(J::parse(utf(raw)));
}
void consume(const string& id,const string& code){
    storeText(lastKey,wide(id));storeText(boxKey,L"");require(stored(boxKey).empty());
    audit(id,code);
    recordEvent(L"MCP",tr(L"Reviewed locally · ",L"Проверено локально · ")+wide(code));
}
void publish(bool review=false){
    wchar_t file[32768]{};GetModuleFileNameW(nullptr,file,32768);
    J info={{"review",review},{"level",draftsEnabled()?2:accessLevel()},{"personal",configured()==3},{"path",utf(file)},{"requests",canRequest()}};
    try{if(!IsUserAnAdmin())info["mailClients"]=letterbox::info(letterbox::database());}catch(...){}
    try{if(!IsUserAnAdmin())info["actionClients"]=clients::info(clients::database());}catch(...){info["clientError"]=true;}
    auto raw=stored(boxKey);
    if(!raw.empty()&&draftsEnabled()){
        try{
            auto draftRequest=J::parse(utf(raw));
            info["draft"]=restoreDraft(draftRequest);
        }catch(...){info["stale"]=true;}
        info["token"]=modes::token("d",utf(raw));
    }
    send({{"agent",info}});
}
void handle(const J& request){
    auto op=request.at("op");
    if(op=="access"){
        require(modes::integer(request.at("level"),0,3));int level=request.at("level");
        if(level==3&&configured()!=3)require(approve(tr(L"Allow personal action keys only? The general MCP endpoint will be disabled. Every draft requires review.",
            L"Оставить только личные ключи действий? Общий доступ MCP отключится. Каждый черновик требует проверки.")));
        else if(level!=3&&level>accessLevel())require(approve(tr(L"Allow local MCP clients to read the summary and use the selected access level?",L"Разрешить локальным MCP-клиентам читать сводку и использовать выбранный уровень доступа?")));
        Guard lock;
        remember(accessKey,level);require(configured()==level);
        if(!level||level==3)diagnosis::disconnect();
        if(level==3){
            remember(runKey,0);
            auto box=load(boxKey,J::object());
            if(!box.contains("client"))storeText(boxKey,L"");
        }
        if(level<2){
            remember(runKey,0);
            storeText(boxKey,L"");
        }
        recordEvent(L"MCP",tr(L"Access changed",L"Доступ изменён"));
    }else if(op=="requests"){
        require(accessLevel()==2&&request.at("on").is_boolean());
        const bool on=request.at("on");
        if(on)require(approve(tr(L"Allow local MCP clients to request a manual run, cancellation, restore or temporary refresh interval? Each request needs your confirmation in Airkeep.",L"Разрешить клиентам MCP запрашивать ручной запуск, отмену, восстановление или временное изменение частоты обновления? Каждый запрос нужно подтвердить в Airkeep.")));
        Guard lock;remember(runKey,on?1:0);require(canRequest()==on);
        if(!on&&!stored(boxKey).empty()){
            auto box=load(boxKey,J::object());
            if(box.value("name","")=="pulse_request_action"||box.value("name","")=="pulse_propose_optimization")consume(box.at("params").at("requestId"),"revoked");
        }
        recordEvent(L"MCP",on?tr(L"Action requests allowed",L"Запросы действий разрешены"):tr(L"Action requests disabled",L"Запросы действий выключены"));
    }else if(op=="dismiss"){
        Guard lock;auto raw=stored(boxKey);
        require(!raw.empty()&&request.at("token")==modes::token("d",utf(raw)));
        auto req=J::parse(utf(raw),nullptr,false);
        if(req.is_object()&&req.contains("params")&&req["params"].is_object()){
            auto id=req["params"].value("requestId","");storeText(lastKey,wide(id));audit(id,"dismissed");
        }
        storeText(boxKey,L"");require(stored(boxKey).empty());
        recordEvent(L"MCP",tr(L"Draft cleared",L"Черновик удалён"));
    }
    if(op=="review"){
        require(draftsEnabled()&&request.at("token")==modes::token("d",utf(stored(boxKey))));
        modes::publish();
    }
    publish(op=="review");
}
} // namespace agent

namespace connections::study {
J agents(){
    J list=J::array();
    if(!agent::draftsEnabled())return list;
    auto db=agent::clients::database();
    for(auto& [id,it]:db.at("profiles").items()){
        if(it.at("explore")!=true)continue;
        list.push_back({{"id",id},{"name",it.at("name")},{"propose",it.at("propose")},{"navigate",it.value("navigate",false)},{"revision",it.at("revision")}});
    }
    return list;
}
J owner(const string& id){
    auto list=agents();
    for(auto& entry:list)if(entry.at("id")==id)return entry;
    throw std::invalid_argument("access ended");
}
} // namespace connections::study
