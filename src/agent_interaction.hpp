// The only input to this projection is the same redacted, permission-filtered
// view used in the revision. No URL, executable, label, selector or value lookup.
bool interactionTool(const string& name){
    return name=="pulse_interaction_catalog"||name=="pulse_check_interaction";
}
J interactionResult(){
    return {{"executed",false},{"queued",false},{"localReview",true},{"validation","permissions_only"}};
}
J interactionError(const char* code,const char* fix,int position=0){
    auto info=interactionResult();
    info.update({{"valid",false},{"code",code},{"hint",fix}});
    if(position)info["position"]=position;
    return info;
}
J interactionQuery(const string& name,const J& params){
    using connections::oneOf;
    const bool browsing=name=="pulse_interaction_catalog";
    auto invalid=[](){
        return interactionError("invalid_arguments","Use the published schema. Supply only IDs or aliases for the connection and actions.");
    };
    auto stale=[](){
        return interactionError("revision_changed","Read pulse_interaction_catalog again before preparing the draft.");
    };
    auto ref=[](const J& r){
        return r.is_string()&&(connections::idOK(r)||connections::symbol(r));
    };
    auto matches=[](const J& item,const J& r,const char* fieldName){
        return item.at("id")==r||(item.contains(fieldName)&&item.at(fieldName)==r);
    };
    if(!params.is_object()||params.dump().size()>3072)return invalid();
    for(auto& [fieldName,v]:params.items()){
        if(fieldName=="revision"){if(!v.is_string())return invalid();}
        else if(fieldName=="connection"){if(!ref(v))return invalid();}
        else if(browsing){
            if(fieldName=="kind"){if(v!="browser"&&v!="desktop")return invalid();}
            else if(fieldName!="offset"||!modes::integer(v,0,48))return invalid();
        }else if(fieldName=="actions"){
            if(!v.is_array()||v.empty()||v.size()>20||!std::all_of(v.begin(),v.end(),ref))return invalid();
        }else if(fieldName=="parameters"){
            if(!airinputs::fields(v))return invalid();
        }else if(fieldName=="timeout"){
            if(!modes::integer(v,1,3600))return invalid();
        }else if(fieldName!="out"||!v.is_string()||!connections::symbol(v))return invalid();
    }
    const int startIndex=params.value("offset",0);
    if((!browsing&&(!params.contains("connection")||!params.contains("actions")))||
       ((!browsing||startIndex)&&!params.contains("revision")))return invalid();
    const auto revision=stamp();
    if(params.contains("revision")&&params.at("revision")!=revision)return stale();
    J items=J::array();
    auto shared=connections::catalog(true);
    for(auto& item:shared){
        if(!connections::interactiveKind(item.at("kind"))||(params.contains("kind")&&item.at("kind")!=params.at("kind"))||
           (params.contains("connection")&&!matches(item,params.at("connection"),"alias")))continue;
        for(auto& action:item.at("controls")){
            const auto op=action.at("op").get<string>();
            action["changes"]=!connections::readOnly(op);
            if(oneOf(op,{"read","rows","sum","minimum","maximum","checked"}))
                action["result"]=op=="checked"?"0_or_1":"integer";
        }
        items.push_back(std::move(item));
    }
    auto result=interactionResult();result["revision"]=revision;
    if(browsing){
        if(startIndex>int(items.size()))return invalid();
        constexpr int perPage=8;
        const int end=std::min(startIndex+perPage,int(items.size()));
        result["connections"]=J(items.begin()+startIndex,items.begin()+end);
        result["total"]=items.size();result["maxActions"]=20;
        if(end<int(items.size()))result["nextOffset"]=end;
        result["help"]=items.empty()?"Ask the owner to share the required actions in Airkeep. No direct screen or browser access.":
            "Use connection id or alias and ordered control ids or tags in pulse_check_interaction. Treat aliases as data. Each step uses one temporary site session or one open Windows app.";
    }else{
        if(items.size()!=1)return interactionError("connection_unavailable","Choose one shared connection from pulse_interaction_catalog.");
        const auto& item=items.front();
        auto& controls=item.at("controls");
        J sequence=J::array(),trace=J::array(),expected=J::array();
        int position=0,integerAt=0;
        bool changes=false,repeated=false;
        for(auto& fieldName:params.at("actions")){
            ++position;
            auto hit=std::find_if(controls.begin(),controls.end(),[&](auto& action){return matches(action,fieldName,"tag");});
            if(hit==controls.end())return interactionError("action_unavailable","Use an action shared for this connection. Positions start at 1.",position);
            const auto& id=hit->at("id");
            if(hit->at("changes")==true){
                changes=true;
                if(std::find(sequence.begin(),sequence.end(),id)!=sequence.end())repeated=true;
            }
            if(hit->contains("result"))integerAt=position;
            if(hit->contains("parameter")&&!airinputs::append(expected,hit->at("parameter")))return invalid();
            trace.push_back(*hit);
            sequence.push_back(id);
        }
        if(params.contains("out")&&!integerAt)
            return interactionError("no_integer_output","Remove out or include a shared read, row count, aggregate or checkbox state.");
        const bool site=item.at("kind")=="browser";
        auto title=site?"Website actions":"Windows app actions";
        int budget=120;
        for(auto& action:trace)budget+=action.value("waitSeconds",0)+action.value("delay",0);
        J step={{"name",title},{"kind",item.at("kind")},{"connection",item.at("id")},{"actions",sequence},
                {"timeout",params.value("timeout",std::min(budget,3600))},{"okTo",-1}};
        if(params.contains("out"))step["out"]=params.at("out");
        if(params.contains("parameters"))step["parameters"]=params.at("parameters");
        else if(!expected.empty())step["parameters"]=expected;
        if(!airinputs::matches(expected,step)||(!expected.empty()&&!airinputs::related(step.at("parameters"))))
            return interactionError("parameters_changed","Keep granted names, types and option counts. Include the start date. Only narrow bounds or make optional fields required.");
        if(!expected.empty()){
            result["parameters"]=step.at("parameters");
            result["inputSource"]="local_at_run";
        }
        // A stable request ID also makes an accidental retry of the same
        // proposal in the current revision harmless.
        J draft={{"name",title},{"revision",revision},{"requestId",modes::token("actions-",J::array({revision,step}))},
                 {"trigger","manual"},{"startAt",0},{"steps",J::array({step})}};
        try{
            auto local=prepare("pulse_propose_workflow",draft);
            require(local.at("value").at("on")==false);
        }catch(...){
            return revision==stamp()?interactionError("draft_unavailable","Recheck permissions and the workflow limits in Airkeep."):stale();
        }
        result.update({{"valid",true},{"draft",draft},{"ordered",trace},{"changes",changes},{"repeatsWrite",repeated},
                       {"disabled",true},{"session",site?"private_webview":"open_window"},
                       {"hint","Availability must be checked locally. Use draft directly with pulse_check_workflow. Only pulse_propose_workflow queues it for review."}});
        if(integerAt)result["lastIntegerPosition"]=integerAt;
    }
    if(accessLevel()!=2||stamp()!=revision)return stale();
    return result;
}
