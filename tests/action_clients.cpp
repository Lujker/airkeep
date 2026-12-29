// Called only after the widget redirects HKCU to a new volatile test branch.
int actionClientTests(){
    using dashboard::J;
    namespace api=desk::agent;
    namespace keyRing=desk::agent::clients;
    assert(api::endpoint(L"--mcp")==api::Endpoint::General);
    assert(api::endpoint(L"--mcp --actions")==api::Endpoint::Actions);
    assert(api::endpoint(L"--mcp --inbox")==api::Endpoint::Inbox);
    for(const auto* option:{L"--mcp --actions --inbox",L"--MCP --action",L"--actions",L"--inbox",
                            L"--mcp extra",L"--mcp --actions ",L"--host --mcp",L"\"--mcp\""})
        assert(api::endpoint(option)==api::Endpoint::Invalid);
    for(const auto* option:{L"",L"--host",L"--widget",L"--login --widget",L"--tray",L"--pulse-boot Distro--mcp"})
        assert(api::endpoint(option)==api::Endpoint::Other);
    namespace net=desk::connections;
    using std::string;
    using dashboard::wide;
    auto id=[](int n){return std::format("c{:032x}",n);};
    {
        net::setup::Session tour;
        tour.window=id(3);
        auto bind=[&](int n){
            pulse::interactive::Element control{{"tab","orders"+std::to_string(n),"",50019},"Sales"};
            return tour.element(control).at("ref").get<string>();
        };
        auto oldRef=bind(900);
        auto path=J::array();
        for(int screen=0;screen<=8;++screen){
            tour.releaseStudyRefs(path);
            assert(tour.selections.size()==1+path.size());
            for(int i=0;i<40;++i){
                auto ref=bind(screen*40+i);
                tour.studyRefs.insert(ref);
                if(!i)path.push_back({{"ref",ref}});
            }
        }
        tour.releaseStudyRefs(path,true);
        tour.clearStudy();
        assert(tour.selections.size()==10&&tour.studyRefs.empty()&&tour.selections.contains(oldRef));
        for(auto& step:path)assert(tour.selections.contains(step.at("ref").get<string>()));
    }
    auto denied=[](auto operation){try{operation();return false;}catch(const desk::Prompt&){return false;}catch(...){return true;}};
    auto manage=[&](J req){
        req["before"]=keyRing::database().at("revision");
        desk::busy=true;
        try{keyRing::manage(req);assert(false);}catch(const desk::Prompt& p){desk::accepted=p.text;}
        auto result=keyRing::manage(req);
        assert(desk::accepted.empty());desk::busy=false;
        return result;
    };
    auto add=[&](string name,int target,int op,bool propose){
        return manage({{"op","add"},{"name",name},{"explore",true},{"propose",propose},
            {"grants",{{id(target),J::array({id(op)})}}}});
    };
    auto connect=[](api::Session& c,const J& result){
        string raw=result.at("issued");
        assert(SetEnvironmentVariableW(keyRing::variable,wide(raw).c_str()));
        c.actionHash=keyRing::fromEnvironment();
        assert(!GetEnvironmentVariableW(keyRing::variable,nullptr,0));
        J init={{"id",1},{"jsonrpc","2.0"},{"method","initialize"},{"params",{{"protocolVersion","2025-11-25"}}}};
        assert(c.respond(init).at("result").at("serverInfo").at("name")=="airkeep-actions");
        c.respond({{"jsonrpc","2.0"},{"method","notifications/initialized"}});
    };
    auto call=[](api::Session& c,const string& name,J args=J::object(),bool modern=false){
        J params={{"name",name},{"arguments",args}};
        if(modern)params["_meta"]={{"io.modelcontextprotocol/protocolVersion","2026-07-28"},
            {"io.modelcontextprotocol/clientCapabilities",J::object()},
            {"io.modelcontextprotocol/clientInfo",{{"name","Team"},{"version","1"}}}};
        return c.respond({{"id",2},{"jsonrpc","2.0"},{"method",name.empty()?"tools/list":"tools/call"},{"params",params}});
    };
    auto ok=[](const J& r){assert(!r.contains("error")&&!r.at("result").value("isError",false));return r.at("result").at("structuredContent");};
    auto blocked=[](const J& r){return r.contains("error")||r.at("result").value("isError",false);};
    const auto list="pulse_interaction_catalog",check="pulse_check_interaction",propose="pulse_propose_workflow";
    auto legacy=api::stamp();
    auto web=add("Team",1,12,true);
    auto app=add("Viewer",2,21,false);
    auto webId=web.at("client");
    assert(denied([&]{keyRing::verifier(desk::letterbox::issue());}));
    assert(denied([&]{desk::letterbox::verifier(web.at("issued"));}));
    assert(!web.at("issued").get<string>().empty()&&keyRing::database().dump().find("aka_")==string::npos);
    assert(keyRing::info(keyRing::database()).dump().find("\"hash\"")==string::npos);
    assert(denied([&]{keyRing::manage({{"op","rotate"},{"before",web.at("revision")},{"id",webId}});}));
    for(int n:{13,14,15,16,21})assert(denied([&]{add("Bad",1,n,false);}));
    for(int n:{3,4})assert(denied([&]{add("Bad",n,12,false);}));
    assert(net::catalog(true).empty()&&api::stamp()!=legacy);
    assert(net::catalog().size()==12);
    api::Session team,viewer;
    connect(team,web);connect(viewer,app);
    auto a=ok(call(team,list)),b=ok(call(viewer,list,J::object(),true));
    assert(a.at("total")==1&&b.at("total")==1&&a.at("revision")!=b.at("revision"));
    auto& t=a.at("connections").front();
    assert(t.at("alias")=="orders"&&t.at("method")=="read"&&t.at("controls").size()==1&&t.at("controls")[0].at("tag")=="count");
    assert(b.at("connections")[0].at("alias")=="office"&&b.at("connections")[0].at("controls").size()==1);
    auto full=call(team,"").dump(),subset=call(viewer,"").dump();
    assert(full.find(propose)!=string::npos&&subset.find(propose)==string::npos&&full.find("pulse_summary")==string::npos);
    for(auto marker:{"Private","private","secret","selector","aka_","InternalEditor.exe","https://","\"path\""})
        assert(a.dump().find(marker)==string::npos&&b.dump().find(marker)==string::npos);
    for(auto name:{"pulse_summary","pulse_revise_workflow","pulse_request_action","pulse_check_optimization","pulse_inspect_workflow","pulse_propose_rule","pulse_inbox_list"})
        for(bool modern:{false,true})assert(blocked(call(team,name,J::object(),modern)));
    J test={{"revision",a.at("revision")},{"connection","orders"},{"actions",J::array({"count"})}};
    auto draft=ok(call(team,check,test)).at("draft");
    assert(blocked(call(viewer,check,test)));
    assert(blocked(call(viewer,propose,draft)));
    assert(!blocked(call(team,"pulse_check_workflow",draft)));
    assert(denied([&]{api::prepare(propose,draft);}));
    J other=test;other["revision"]=b.at("revision");assert(blocked(call(viewer,check,other)));
    other["connection"]="office";other["actions"]=J::array({"active"});
    auto viewDraft=ok(call(viewer,check,other)).at("draft");
    assert(!blocked(call(viewer,"pulse_check_workflow",viewDraft))&&blocked(call(viewer,propose,viewDraft)));
    for(auto name:{"filter","active"}){other=test;other["actions"]=J::array({name});assert(blocked(call(team,check,other)));}
    for(int n=0;n<6;++n){
        other=draft;
        switch(n){
        case 0:other["steps"][0]["actions"]=J::array({id(11)});break;
        case 1:other["index"]=0;break;
        case 2:other["trigger"]="login";break;
        case 3:other["steps"][0]["kind"]="script";break;
        case 4:other["steps"][0]["selector"]="#private";break;
        case 5:other["steps"][0]=viewDraft["steps"][0];break;
        }
        assert(blocked(call(team,propose,other)));
    }
    assert(pulse::stored(api::boxKey).empty());
    assert(ok(call(team,propose,draft)).at("queued")==true&&blocked(call(team,propose,draft)));
    auto token=desk::modes::token("d",dashboard::utf(pulse::stored(api::boxKey)));
    auto pending=api::pendingDraft({{"token",token}});
    assert(pending.at("author")=="Team"&&pending.at("value").at("on")==false);
    auto rights=manage({{"op","rights"},{"id",webId},{"grants",{{id(1),J::array({id(11)})}}},{"explore",false},{"propose",true}});
    assert(!rights.contains("issued")&&denied([&]{api::pendingDraft({{"token",token}});}));
    assert(blocked(call(team,check,test))&&ok(call(team,list)).at("connections")[0].at("controls")[0].at("id")==id(11));
    auto rotated=manage({{"op","rotate"},{"id",webId}});
    assert(blocked(call(team,list)));
    api::Session replacement;connect(replacement,rotated);
    assert(blocked(call(replacement,propose,draft)));
    assert(!blocked(call(replacement,list)));
    pulse::remember(api::accessKey,3);
    assert(!api::accessLevel()&&api::draftsEnabled()&&!blocked(call(replacement,list)));
    pulse::remember(api::accessKey,1);assert(blocked(call(viewer,list)));
    pulse::remember(api::accessKey,2);
    manage({{"op","revoke"},{"id",webId}});
    assert(blocked(call(replacement,list))&&!blocked(call(viewer,list)));
    {
        auto approved=net::records();
        auto& connection=approved.at(id(1));
        auto& controls=connection["controls"];
        J fields=J::array({
            J{{"key","beginDate"},{"type","date"},{"required",true}},
            J{{"key","endDate"},{"type","date"},{"required",true},{"after","beginDate"}},
            J{{"key","units"},{"type","integer"},{"min",1},{"max",999},{"required",false}},
            J{{"key","branch"},{"type","choice"},{"choices",J::array({"PRIVATE_LABEL_ONE","PRIVATE_LABEL_TWO"})},{"required",true}},
            J{{"key","region"},{"type","text"},{"required",true}}
        });
        J refs=J::array(),published=J::array();
        for(size_t i=0;i<fields.size();++i){
            auto code=id(int(301+i));
            refs.push_back(code);
            controls.push_back({{"id",code},{"op",i==3?"select":"fill"},{"label","Private report"},{"selector","#customer"},{"ask",fields.at(i)}});
            published.push_back(airinputs::schema(fields.at(i)));
        }
        auto orphan=connection;orphan["controls"][orphan["controls"].size()-4]["ask"]["after"]="foreignDate";
        assert(!net::validRecord(orphan));
        assert(net::validRecord(connection)&&desk::vault::put(net::dbKey,approved));
        auto editor=manage({{"op","add"},{"name","Planner"},{"explore",false},{"propose",true},{"grants",{{id(1),refs}}}});
        api::Session author;connect(author,editor);
        auto viewForEditor=ok(call(author,list));
        auto neighboring=ok(call(viewer,list));
        assert(viewForEditor.at("connections").at(0).at("controls").size()==5);
        assert(neighboring.dump().find("beginDate")==string::npos);
        J inspect={{"connection","orders"},{"revision",viewForEditor.at("revision")},{"actions",refs}};
        auto parsed=ok(call(author,check,inspect));
        assert(parsed.at("parameters")==published&&parsed.at("inputSource")=="local_at_run");
        auto narrow=published;
        narrow[2]["required"]=true;narrow[2]["max"]=20;
        inspect["parameters"]=narrow;
        auto limitedPlan=ok(call(author,check,inspect,true));
        auto proposal=limitedPlan.at("draft");
        assert(proposal.at("steps")[0].at("parameters")==narrow);
        auto validated=ok(call(author,"pulse_check_workflow",proposal));
        assert(validated.at("valid")==true&&!validated.at("queued").get<bool>());
        assert(blocked(call(viewer,check,inspect))&&blocked(call(viewer,"pulse_check_workflow",proposal)));
        for(int i=0;i<7;++i){
            auto incorrect=inspect;
            auto& args=incorrect.at("parameters");
            if(i==0)args[0]["default"]="SYNTHETIC_ANSWER_8f969";
            if(i==1)args[0]["selector"]="#other";
            if(i==2)args[1].erase("after");
            if(i==3)args[2]["max"]=1000;
            if(i==4)args[3]["choices"]=3;
            if(i==5)args[4]["type"]="date";
            if(i==6)args[0]["required"]=false;
            auto refused=call(author,check,incorrect);
            assert(blocked(refused)&&refused.dump().find("SYNTHETIC_ANSWER_8f969")==string::npos);
            auto counterfeit=proposal;counterfeit["steps"][0]["parameters"]=args;
            auto rejected=call(author,"pulse_check_workflow",counterfeit);
            assert(blocked(rejected)&&rejected.dump().find("SYNTHETIC_ANSWER_8f969")==string::npos);
        }
        auto badDraft=proposal;badDraft["steps"][0]["inputValues"]={{"region","SYNTHETIC_ANSWER_8f969"}};
        assert(blocked(call(author,propose,badDraft)));
        // Clear only the old rejected fixture draft in the process-local volatile hive.
        pulse::storeText(api::boxKey,L"");
        assert(ok(call(author,propose,proposal)).at("queued")==true);
        auto pendingInput=api::pendingDraft({{"token",desk::modes::token("d",dashboard::utf(pulse::stored(api::boxKey)))}});
        auto rule=pendingInput.at("value");
        assert(rule.at("on")==false&&rule.at("t")==7&&rule.at("graph")[0].at("parameters")==narrow);
        airinputs::Values ephemeral;
        assert(net::inputPlan(rule).bind({{"beginDate","2024-01-02"},{"endDate","2024-01-09"},{"units",12},
            {"branch",1},{"region","SYNTHETIC_ANSWER_8f969"}},ephemeral).empty());
        auto otherView=ok(call(viewer,list)),sameView=ok(call(author,list));
        for(auto& output:{viewForEditor,neighboring,parsed,limitedPlan,validated,rule,sameView,otherView,net::catalog(false)}){
            for(auto marker:{"SYNTHETIC_ANSWER_8f969","PRIVATE_LABEL_ONE","PRIVATE_LABEL_TWO","2024-01-02","2024-01-09"})
                assert(output.dump().find(marker)==string::npos);
        }
        assert(otherView.dump().find("beginDate")==string::npos);
        // Hiding a start field must not reveal its key through the date relation.
        manage({{"op","rights"},{"id",editor.at("client")},{"grants",{{id(1),J::array({id(302),id(303)})}}},{"explore",false},{"propose",true}});
        auto reduced=ok(call(author,list));
        assert(reduced.dump().find("beginDate")==string::npos&&reduced.dump().find("endDate")==string::npos);
        manage({{"op","revoke"},{"id",editor.at("client")}});
        assert(blocked(call(author,list)));
        std::cout<<"Owner-only answers, narrowed parameter schema, inert scoped draft and neighboring client isolation passed."<<std::endl;
    }
    manage({{"op","revoke"},{"id",app.at("client")}});
    assert(blocked(call(viewer,list))&&net::catalog(true).empty());
    std::cout<<"Action keys, two scopes, consent, redaction, legacy and modern RPC, stale grants and review passed\n";
    return 0;
}
