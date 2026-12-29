// Included from air-guide.cpp, inside its isolated test hive. Two applications
// of one saved rule in fresh private sessions. No controller can leave loopback.
{
    const auto connectionId=net::newId();
    auto formGrant=rec;
    formGrant["url"]="http://127.0.0.1:"+std::to_string(_wtoi(textPort))+"/input-report";
    formGrant["write"]=true;formGrant["agent"]=true;formGrant["label"]="Parameters";
    formGrant["controls"]=J::array();
    auto fieldStep=step;
    fieldStep["actions"]=J::array();fieldStep["connection"]=connectionId;fieldStep["out"]="amount";
    fieldStep["parameters"]=J::array();
    auto addField=[&](const char* op,const char* keyName,J spec=J()){
        auto ref=net::newId();
        J item={{"op",op},{"id",ref},{"label",keyName},{"selector",std::string("#")+keyName}};
        if(!spec.is_null()){
            spec["key"]=keyName;
            item["ask"]=spec;
            fieldStep["parameters"].push_back(airinputs::schema(spec));
        }
        if(item.at("op")=="read"){item["condition"]="changed";item["waitSeconds"]=4;}
        formGrant["controls"].push_back(item);
        fieldStep["actions"].push_back(ref);
    };
    addField("fill","fromDate",J{{"type","date"},{"required",true}});
    addField("fill","toDate",J{{"type","date"},{"required",true},{"after","fromDate"}});
    addField("select","source",J{{"type","choice"},{"choices",J::array({"Local list one","Other list two"})},{"required",true}});
    addField("fill","area",J{{"type","text"},{"required",true}});
    addField("fill","limit",J{{"type","integer"},{"min",1},{"max",10},{"required",false}});
    addField("click","apply");
    addField("read","total");
    assert(net::validRecord(formGrant)&&net::allowedActions(formGrant,fieldStep));
    auto grants=J{{connectionId,formGrant}};
    assert(desk::vault::put(net::dbKey,grants)&&net::records()==grants);
    auto clean=monitored;
    clean["graph"][0]=fieldStep;
    assert(graph::validChain(clean));
    assert(!graph::beginChain(clean,GetTickCount64()));
    auto wrong=clean;wrong["t"]=1;assert(!graph::validChain(wrong));
    wrong=clean;wrong["graph"][0].erase("parameters");assert(!net::allowedActions(formGrant,wrong["graph"][0]));
    wrong=clean;wrong["graph"][0]["parameters"][4]["min"]=0;
    assert(!net::allowedActions(formGrant,wrong["graph"][0]));
    auto inner=clean;
    auto& group=inner["graph"][0];
    group.erase("stepId");group.erase("connection");group.erase("parameters");group.erase("actions");group.erase("out");group["kind"]="sub";
    group["parts"]=J::array({J{{"name","Nested report"},{"on",true},{"v",2},{"graph",clean.at("graph")},{"startAt",0}}});
    assert(graph::validChain(inner)&&net::inputPlan(inner).sheet.size()==5);
    // Reusing an approved field across groups is allowed without repeating it on the form.
    inner["graph"][0]["okTo"]=1;
    inner["graph"].push_back(fieldStep);
    assert(net::inputPlan(inner).sheet.size()==5);
    desk::rules=J::array({clean});
    pulse::storeText(dashboard::ruleKey,dashboard::dump(desk::rules));
    graph::recent=J::array();
    J startOnce={{"cmd","runManual"},{"index",0},{"rule",clean}};
    auto answer=[&](int i){
        desk::busy=true;surface.dispatch(startOnce);desk::busy=false;
        assert(!graph::running);
        auto posted=evaluate(LR"((()=>!!document.querySelector('#runInputs'))())");
        assert(posted==true);
        if(i<0){
            assert(evaluate(LR"((()=>{document.querySelector('#runInputs [data-a=close]').click();return !document.querySelector('#runInputs')})())")==true);
            return J{};
        }
        auto submit=dashboard::wide("window.demoPeriod="+std::to_string(i)+R"(;(()=>{
            const fields=[...document.querySelectorAll('[data-run-field]')]
            if(fields.length!==5||fields.some(t=>t.value!==''))return false
            const values=window.demoPeriod?['2025-11-02','2025-11-28','1','SYNTHETIC_ANSWER_8f969','7']:['2024-02-01','2024-02-29','0','SYNTHETIC_ANSWER_8f969','']
            fields.forEach((f,j)=>f.value=values[j])
            document.querySelector('#runInputs button[type=submit]').click()
            return !document.querySelector('#runInputs')
        })())");
        assert(evaluate(submit.c_str())==true);
        return command("runManual");
    };
    for(int i=0;i<2;++i){
        auto requestRun=answer(i);
        assert(requestRun.at("rule")==clean&&requestRun.at("inputValues").size()==5);
        auto spec=net::inputPlan(clean);
        airinputs::Values testInputs;
        for(auto patch:{J{{"toDate","2023-02-29"}},J{{"toDate","2020-01-01"}},J{{"area"," "}},
                        J{{"limit",2.5}},J{{"source",2}},J{{"url","https://else.invalid"}}}){
            auto supplied=requestRun.at("inputValues");supplied.update(patch);
            assert(!spec.bind(supplied,testInputs).empty()&&!testInputs);
        }
        assert(spec.bind(requestRun.at("inputValues"),testInputs).empty());
        auto otherTarget=formGrant;otherTarget["url"]="https://else.invalid";
        assert(!testInputs->resolve(connectionId,otherTarget,formGrant["controls"].front()));
        desk::busy=true;
        try{surface.dispatch(requestRun);assert(false);}catch(const desk::Prompt& q){
            assert(q.text.find(L"SYNTHETIC_ANSWER")==std::wstring::npos&&q.text.find(L"Local list one")==std::wstring::npos);
            desk::accepted=q.text;
        }
        surface.dispatch(requestRun);desk::busy=false;
        assert(graph::running&&graph::manualValues&&desk::accepted.empty());
        assert(pump([&]{
            if(auto host=net::dock::pendingHost.load();host&&host->requested)host->parent=surface.window;
            graph::tick(GetTickCount64());
            return !graph::running;
        }));
        assert(!graph::manualValues&&!graph::graphOps::task);
        assert(graph::recent.back().at("status")=="ok");
        assert(graph::graphOps::values.at("amount")== (i?274:163));
        assert(graph::recent.size()==size_t(i+1));
        assert(dashboard::load(dashboard::ruleKey,J::array())==desk::rules&&desk::rules[0]==clean&&net::records()==grants);
        auto lastState=graph::config();
        auto privateExport=desk::rescue::capture();
        desk::rescue::validate(privateExport);
        assert(privateExport.at("rules")==desk::rules);
        for(auto token:{"SYNTHETIC_ANSWER","Local list one","Other list two","2024-02-29","2025-11-28"}){
            for(auto& output:{lastState,net::catalog(true),net::catalog(false),privateExport,dashboard::load(graph::runsKey,J::array())})
                assert(output.dump().find(token)==std::string::npos);
        }
        answer(-1);
        assert(graph::config()==lastState&&desk::rules[0]==clean);
    }
    auto staleAnswers=answer(1);
    auto beforeLock=graph::config();
    desk::pending=staleAnswers;desk::lockInputs();
    assert(desk::pending.is_null());
    desk::busy=true;surface.dispatch(staleAnswers);desk::busy=false;
    assert(!graph::running&&!graph::manualValues&&graph::config()==beforeLock);
    std::cout<<"Session lock invalidated both the pending confirmation and the stale form. Private export clean."<<std::endl;
    std::cout<<"Input form and live loopback reports: one saved graph, results 163 and 274. No stored answers, no replay on cancellation."<<std::endl;
}
