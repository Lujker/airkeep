// Called inside the temporary registry hive. No real account or MCP key.
    assert(evaluate(L"guideRoot().querySelectorAll('[data-study-item]').length")==0);
    assert(evaluate(L"guideButton('studyJourney').click();guideButton('studyShare').click();true")==true);
    auto consent=request("shareStudy");
    auto& reviewState=session.learning;
    assert(consent.at("journey")==true&&!consent.contains("elements"));
    try{reviewState.prepare(consent);assert(false);}catch(const desk::Prompt& q){
        assert(q.text.find(L"127.0.0.1")!=std::wstring::npos&&!reviewState.active());
        desk::accepted=q.text;
    }
    auto receipt=reviewState.prepare(consent);
    session.page->journey=reviewState.journey;
    net::setup::reply(session.token,receipt);
    for(auto dest:{reportTest?"Analytics":"Orders",reportTest?"Orders":"History"}){
        if(std::string(dest)=="History")assert(tool("airkeep_inspect_interface",{{"query","Overview"}}).at("elements").empty());
        auto visible=tool("airkeep_inspect_interface",{{"query",dest}});
        auto& first=visible.at("elements").at(0);
        assert(visible.dump().find("127.0.0.1")==std::string::npos&&first.at("role")=="link");
        auto move=tool("airkeep_visit_section",{{"session",visible.at("session")},{"screen",visible.at("screen")},{"element",first.at("id")}});
        assert(move.at("queued")==true);
        session.visit(reviewState.poll());
        assert(waitUpdate("visited"));
        assert(session.currentTarget()&&reviewState.active());
        assert(evaluate(L"!!guideRoot().querySelector('[data-trail]')")==true);
    }
    auto ready=tool("airkeep_inspect_interface");
    assert(ready.at("trail").size()==2);
    for(auto avoid:{"private-option","This week","Today","local-only","127.0.0.1","/reports","#total"})
        assert(ready.dump().find(avoid)==std::string::npos);
    auto stepFor=[&](const std::string& label,const std::string& method)->J{
        for(auto& row:ready.at("elements")){
            const auto& permitted=row.at("actions");
            if(row.at("label")==label&&std::find(permitted.begin(),permitted.end(),method)!=permitted.end())
                return {{"element",row.at("id")},{"action",method}};
        }
        assert(false);return {};
    };
    J reportSteps=J::array();
    if(reportTest){
        reportSteps.push_back(stepFor("Period","select"));
        reportSteps.push_back(stepFor("Refresh","click"));
    }
    auto measuredReportStep=stepFor("Total","read");
    measuredReportStep["condition"]=reportTest?"changed":"positive";
    measuredReportStep["waitSeconds"]=7;
    reportSteps.push_back(measuredReportStep);
    J intent={{"session",ready.at("session")},{"steps",reportSteps}};
    auto sentPlan=tool("airkeep_propose_actions",intent);
    assert(sentPlan.at("submitted")==true&&sentPlan.at("executed")==false);
    auto notice=reviewState.poll();
    assert(notice.at("code")=="proposal"&&notice.at("steps").size()==reportSteps.size()+2);
    net::setup::reply(session.token,notice);
    assert(pump([&]{return evaluate(L"!!guideButton('studyAdd')")==true;}));
    assert(evaluate(L"guideButton('studyAdd').click();true")==true);
    auto acceptStudy=request("takeStudy");
    assert(session.currentTarget());
    net::setup::reply(session.token,reviewState.take(acceptStudy));
    session.page->journey=false;
    assert(evaluate(L"guideRoot().querySelectorAll('li[data-index]').length")==reportSteps.size()+2);
    if(reportTest)assert(evaluate(LR"((()=>{
        const el=guideRoot().querySelector('[data-field=input]')
        if(!el||el.value!=='')return false
        el.focus();el.value='This week';el.dispatchEvent(new Event('input',{bubbles:true}))
        el.blur();return true
    })())")==true);
    assert(tool("airkeep_inspect_interface").at("valid")==false&&net::records().empty());
