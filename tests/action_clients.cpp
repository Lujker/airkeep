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
    manage({{"op","revoke"},{"id",app.at("client")}});
    assert(blocked(call(viewer,list))&&net::catalog(true).empty());
    std::cout<<"Action keys, two scopes, consent, redaction, legacy and modern RPC, stale grants and review passed\n";
    return 0;
}
