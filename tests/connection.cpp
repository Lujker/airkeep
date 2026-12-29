// Called only after redirecting HKCU to a temporary volatile branch.
void connectionTests(){
    using dashboard::J;
    namespace net=desk::connections;
    namespace api=desk::agent;
    wchar_t buffer[8]{};
    assert(GetEnvironmentVariableW(L"PULSE_HTTP_PORT",buffer,8)<8);
    auto port=_wtoi(buffer);assert(port>1024&&port<65536);
    auto base="http://127.0.0.1:"+std::to_string(port);
    pulse::http::Endpoint ep;
    for(auto invalid:{L"http://example.invalid",L"file:///tmp",L"https://a@b",L"http://localhost\\@foo",
                      L"http://127.0.0.1:8080/#x",L"https://localhost/\r\ntest",L"http://127.0.0.1.evil/"})
        assert(!pulse::http::parse(invalid,ep));
    assert(pulse::http::parse(L"https://example.invalid/path?test=1",ep)&&ep.path==L"/path?test=1");
    auto id=net::newId(),second=net::newId();
    J record={{"kind","http"},{"method","GET"},{"label","Local test"},{"agent",true},{"enabled",true},{"fields","n, flag"},
        {"url",base+"/ok"},{"secret","fixture-only-token"},{"auth","bearer"},{"header","X-Demo"},{"headerValue","fixture-header"}};
    if(!IsUserAnAdmin()){
        desk::busy=true;
        J create={{"op","add"},{"target",record}};
        try{net::handle(create);assert(false);}catch(const desk::Prompt& prompt){
            assert(prompt.text.find(L"127.0.0.1")!=std::wstring::npos&&prompt.text.find(L"fixture")==std::wstring::npos);
            assert(net::records().empty()&&!desk::vault::present(net::dbKey));
            desk::accepted=prompt.text;
        }
        net::handle(create);
        assert(net::records().size()==1&&desk::accepted.empty());
        assert(pulse::stored(L"StartupHistory").find(L"fixture")==std::wstring::npos);
        bool duplicate=false;
        try{net::handle(create);}catch(const std::exception&){duplicate=true;}
        assert(duplicate&&net::records().size()==1);
        desk::busy=false;
    }
    J data={{id,record}};
    auto invalidHeader=record;invalidHeader["header"]="Host";assert(!net::validRecord(invalidHeader)); // no unrestricted headers
    for(auto reserved:{"X-HTTP-method-Override","X-Rewrite-Url","X-Method-Override"}){
        invalidHeader["header"]=reserved;assert(!net::validRecord(invalidHeader));
    }
    for(auto fields:{"n,n","n,","x y","_private","0value","status,,ok","key with space","n,\nflag"}){
        auto bad=record;bad["fields"]=fields;assert(!net::validRecord(bad));
    }
    auto save=[&]{assert(desk::vault::put(net::dbKey,data)&&net::records()==data);};
    save();
    auto sealed=[](){
        DWORD len{};
        assert(!RegGetValueW(HKEY_CURRENT_USER,pulse::key,net::dbKey,RRF_RT_REG_BINARY,nullptr,nullptr,&len));
        std::string bytes(len,'\0');
        assert(!RegGetValueW(HKEY_CURRENT_USER,pulse::key,net::dbKey,RRF_RT_REG_BINARY,nullptr,bytes.data(),&len));
        return bytes;
    };
    assert(sealed().find("fixture-only-token")==std::string::npos&&sealed().find("fixture-header")==std::string::npos);
    auto& rec=data[id];
    auto publicData=net::catalog(true).dump();
    assert(publicData.find(id)!=std::string::npos&&publicData.find("fixture")==std::string::npos&&publicData.find("127.0")==std::string::npos&&publicData.find("Local")==std::string::npos);
    assert(net::catalog().dump().find("fixture")==std::string::npos);
    assert(net::catalog(true).at(0).at("fields")==J::array({"flag","n"}));
    J request={{"revision",api::stamp()},{"name","Fetch"},{"requestId","request"},{"trigger","manual"},{"startAt",0},
       {"steps",J::array({J{{"name","Code"},{"kind","http"},{"method","GET"},{"connection",id},{"okTo",-1},{"out","code"}}})}};
    auto prepared=api::prepare("pulse_propose_workflow",request);
    assert(prepared.dump().find("fixture")==std::string::npos&&prepared.at("value").at("on")==false);
    auto predicted=api::Forecast{}.simulate(prepared.at("value"),J::object());
    assert(predicted.dump().find("fixture")==std::string::npos);
    auto denied=[&](J input){
        input["revision"]=api::stamp();
        try{api::prepare("pulse_propose_workflow",input);return false;}catch(...){return true;}
    };
    rec["agent"]=false;save();assert(denied(request)&&request.at("revision")!=api::stamp());
    rec["agent"]=true;rec["enabled"]=false;save();assert(denied(request));
    rec["enabled"]=true;save();
    auto unsafe=request;unsafe["steps"][0]["url"]=base;assert(denied(unsafe));
    auto row=prepared.at("value").at("graph")[0];
    row["timeout"]=1;
    auto run=[&](const std::string& path){
        rec["url"]=base+path;save();
        auto end=GetTickCount64()+5000;
        auto reply=net::execute(row,J{{"n",14},{"flag",true}},[&]{return GetTickCount64()<end;});
        std::cout<<path<<" "<<reply.code<<" "<<reply.value<<std::endl;
        return reply;
    };
    auto cancel=net::execute(row,J::object(),[]{return false;});assert(!cancel.ok);
    assert(run("/ok").value==200);
    row["pointer"]="/answer/count";assert(run("/ok").value==17);
    assert(run("/bad").code=="json");
    row.erase("pointer");assert(run("/redirect").code=="redirect");
    assert(!run("/too-big").ok);
    row["retries"]=2;assert(run("/retry").ok);
    assert(run("/limit").code=="429");
    row["expect"]=302;assert(!net::valid(row));
    row["expect"]=404;assert(run("/missing").ok);
    row["expect"]=0;row["retries"]=0;
    auto start=GetTickCount64();assert(!run("/timeout").ok&&GetTickCount64()-start<1800);
    rec["url"]=base+"/cancel";save();start=GetTickCount64();
    assert(!net::execute(row,J::object(),[&]{return GetTickCount64()-start<200;}).ok&&GetTickCount64()-start<800);
    assert(!run("/unavailable").ok);
    // A user can revoke the target of an outstanding test or workflow. Revoking
    // an unrelated ID must not abort the current step.
    {
        rec["url"]=base+"/revoke";save();
        auto other=net::Use::begin({second});
        auto usedTarget=net::Use::begin({id});
        auto pending=row;pending["timeout"]=5;
        std::atomic<bool> sent=false;
        net::test=std::async(std::launch::async,[&]{
            return net::execute(pending,J::object(),[&]{sent=true;return true;});
        });
        for(int i=0;i<100&&!sent;i++)Sleep(10);
        assert(sent);Sleep(250);assert(!desk::done(net::test));
        auto command=J{{"op","enabled"},{"id",id},{"on",false}};
        assert(net::revoking(command));
        start=GetTickCount64();
        net::handle(command);
        auto reply=net::test.get();
        assert(!reply.ok&&reply.code=="cancelled"&&GetTickCount64()-start<850);
        assert(net::records().at(id).at("enabled")==false&&usedTarget->revoked&&!other->revoked);
        assert(net::execute(pending,J::object(),[]{return true;}).code=="blocked");
        save();
    }
    row["method"]=rec["method"]="POST";
    row["payload"]=R"({"number":{n},"ok":{flag}})";
    row["retries"]=1;assert(!net::valid(row));row["retries"]=0;
    assert(!run("/post").ok);
    row["payload"]="{forbidden}";assert(run("/forbidden").code=="blocked");
    for(auto field:{"method","retries","expect","out"})row.erase(field);
    row["kind"]="channel";row["payload"]="Pulse {n}";row["severity"]="silent";
    rec["kind"]="webhook";
    request["steps"]=J::array({J{{"name","Send"},{"kind","channel"},{"payload","Pulse"},{"connection",id},{"okTo",-1}}});
    save();assert(!denied(request));
    auto templated=request;
    templated["steps"][0]["payload"]="Status {n}";
    assert(denied(templated)); // Allowed but never defined.
    templated["steps"].insert(templated["steps"].begin(),J{{"name","N"},{"kind","probe"},{"out","n"},{"sensor","number"},{"value",7},{"okTo",1}});
    assert(!denied(templated));
    templated["steps"][0]["out"]="private";templated["steps"][1]["payload"]="{private}";
    assert(denied(templated)); // Known in the graph, not granted to the channel.
    auto hidden=row;hidden["secret"]="denied";assert(!net::valid(hidden));
    assert(run("/message").ok&&run("/message").code=="duplicate");
    {
        auto slowRecord=rec;slowRecord["url"]=base+"/concurrent";
        auto once=[&]{return net::sendOne(row,slowRecord,second,J{{"n",14}},[]{return true;});};
        auto background=std::async(std::launch::async,once);
        auto result=once(),concurrent=background.get();
        assert((result.ok||concurrent.ok)&&(result.code=="200"||concurrent.code=="200")&&result.code!=concurrent.code);
        assert(once().code=="duplicate");
    }
    row["channels"]=J::array({second});assert(!run("/disabled").ok);
    data[second]=rec;data[second]["url"]=base+"/second";
    row["payload"]="Batch";assert(run("/first").ok);
    row["channels"]=J::array({id});bool invalid=false;
    try{net::targets(row);}catch(...){invalid=true;}
    assert(invalid);
    J tg={{"kind","telegram"},{"label","Telegram"},{"chat","-12345"},{"agent",false},{"enabled",true},{"secret","12345:dummy_fixture_token"}};
    assert(net::validRecord(tg));
    auto format=net::build(row,tg,J::object());
    assert(format.target.host==L"api.telegram.org"&&J::parse(format.body).at("disable_notification")==true);
    // Real channel tests must pass the same allow-list as a workflow.
    // The test server listens on localhost only. Provider requests stop at build().
    {
        assert(net::valid(net::testRow(tg,id)));
        assert(net::acknowledged("telegram",200,R"({"ok":true})")&&!net::acknowledged("telegram",200,R"({"ok":false})"));
        auto summary=net::inspectDelivery(tg,id).dump();
        assert(summary.find("-12345")==std::string::npos&&summary.find("dummy")==std::string::npos);
        auto hook=rec;hook["textKey"]="message";hook["levelKey"]="";
        hook["url"]=base+"/custom";
        auto inspect=net::inspectDelivery(hook,id);
        assert(inspect.at("fields")==J::array({"message"})&&inspect.at("confirmation")=="status");
        assert(inspect.dump().find("fixture")==std::string::npos&&inspect.dump().find("127.")==std::string::npos);
        data[id]=hook;save();
        auto testMessage=net::testRow(hook,id);
        assert(net::execute(testMessage,J::object(),[]{return true;}).ok);
        assert(net::execute(testMessage,J::object(),[]{return true;}).code=="duplicate");
        for(auto jsonKey:{"message","constructor","1level","__proto__","bad.path"}){
            auto malformed=hook;malformed["levelKey"]=jsonKey;assert(!net::validRecord(malformed));
        }
        const std::string url="https://discord.com/api/webhooks/123456789012345678/synthetic_TEST-credential_1234";
        J dc={{"kind","discord"},{"label","Private channel"},{"agent",true},{"enabled",true},{"url",url}};
        auto tx=net::testRow(dc,id);
        assert(net::validRecord(dc)&&net::valid(tx));
        auto local=net::inspectDelivery(dc,id);
        assert(local.at("confirmation")=="id"&&local.dump().find("credential")==std::string::npos);
        assert(local.dump().find("12345")==std::string::npos&&local.dump().find("Private")==std::string::npos);
        tx["payload"]="@everyone <@123> тест";tx["severity"]="silent";
        auto built=net::build(tx,dc,J::object());auto body=J::parse(built.body);
        assert(built.method==L"POST"&&built.target.host==L"discord.com"&&built.target.path.ends_with(L"?wait=true"));
        assert(body.at("content")==tx.at("payload")&&body.at("allowed_mentions").at("parse")==J::array());
        assert(body.at("flags")==4096&&built.headers.find(L"credential")==std::wstring::npos);
        for(auto suffix:{"?wait=false","#x","/extra","/"," ","\r\n"})
            assert(!net::discordURL(url+suffix));
        assert(!net::discordURL("http://"+url.substr(8))&&!net::discordURL("https://proxy.invalid/"+url));
        auto extra=dc;extra["header"]="X-Test";assert(!net::validRecord(extra));
        tx["payload"]=std::string(2001,'a');
        bool tooLong=false;try{net::build(tx,dc,J::object());}catch(...){tooLong=true;}assert(tooLong);
        auto ack=R"({"id":"123456789012345678","content":"private"})";
        assert(net::acknowledged("discord",200,ack)&&!net::acknowledged("discord",204,ack));
        for(auto reject:{"",R"({"ok":true})",R"({"id":"not an id"})",R"({"id":true})","bad"})
            assert(!net::acknowledged("discord",200,reject));
        data={{id,dc}};save();
        assert(net::catalog(true).dump().find("credential")==std::string::npos&&net::catalog().dump().find("12345")==std::string::npos);
        assert(!denied(request));data[id]["agent"]=false;save();assert(denied(request));
    }
    auto check=net::newId(),fill=net::newId(),pause=net::newId();
    J testPage={{"kind","browser"},{"label","Private page"},{"agent",true},{"enabled",true},{"url",base+"/test"},
        {"write",false},{"controls",J::array({
            J{{"id",check},{"label","Local selector"},{"op","wait"},{"selector","#preview-only"}},
            J{{"id",fill},{"label","Field"},{"op","fill"},{"selector","#local-input"},{"input","test-input-only"}},
            J{{"id",pause},{"label","Confirm"},{"op","assist"}}})}};
    for(auto op:{"sum","minimum","maximum"}){
        auto column=testPage;
        column["controls"]=J::array({J{{"id",check},{"label","Count"},{"op",op},{"selector","#report td:nth-child(2)"}}});
        assert(net::validRecord(column));
        column["controls"][0]["input"]="private";assert(!net::validRecord(column));
    }
    assert(!net::validRecord(testPage));testPage["write"]=true;assert(net::validRecord(testPage));
    data={{id,testPage}};save();
    auto webOutput=net::catalog(true).dump();
    assert(webOutput.find(check)!=std::string::npos&&webOutput.find(pause)==std::string::npos&&webOutput.find("preview-only")==std::string::npos);
    assert(net::catalog().dump().find("test-input-only")==std::string::npos);
    request["steps"]=J::array({J{{"name","Look up"},{"kind","browser"},{"connection",id},{"okTo",-1},{"actions",J::array({check,fill})}}});
    assert(!denied(request));request["steps"][0]["actions"].push_back(pause);assert(denied(request));
    request["steps"][0]["actions"]=J::array({"#anything"});assert(denied(request));
    request["steps"][0]["actions"]=J::array({check});request["steps"][0]["input"]="private";assert(denied(request));
    J app={{"kind","desktop"},{"path","C:\\Demo\\Private-demo.exe"},{"windowClass","PrivateClass"},
        {"agent",true},{"enabled",true},{"write",true},{"label","Private session"},{"controls",J::array({
            J{{"id",check},{"label","Private button"},{"op","click"},{"type",50000},{"selector","PrivateButton"}},
            J{{"id",fill},{"label","Private input"},{"op","fill"},{"type",50004},{"selector","PrivateEdit"},{"input","private-local-text"}}
        })}};
    auto bad=app;bad["controls"][0]["type"]=50004;assert(!net::validRecord(bad));
    assert(net::validRecord(app));data={{id,app}};save();
    assert(sealed().find("Private")==std::string::npos&&sealed().find("private-local-text")==std::string::npos);
    auto controls=net::catalog(true).dump();
    assert(controls.find(check)!=std::string::npos&&controls.find("Private")==std::string::npos&&controls.find("private-local-text")==std::string::npos);
    request["steps"]=J::array({J{{"name","Act"},{"kind","desktop"},{"connection",id},{"okTo",-1},{"actions",J::array({fill,check})}}});
    request["revision"]=api::stamp();
    auto winDraft=api::prepare("pulse_propose_workflow",request).at("value");
    auto forecast=api::Forecast{}.simulate(winDraft,J::object()).dump();
    for(const auto& output:{winDraft.dump(),forecast,controls}){
        for(auto marker:{"Private","private-local-text","Local selector","fixture-only-token","Private-demo"})assert(output.find(marker)==std::string::npos);
    }
    for(auto hiddenKey:{"path","selector","input","url","snapshot","image","windowClass","token"}){
        auto copy=request;copy["steps"][0][hiddenKey]="unapproved";assert(denied(copy));
    }
    request["steps"][0]["actions"]=J::array({pause});assert(denied(request));
    request["steps"][0]["actions"]=J::array({check});data[id]["agent"]=false;save();assert(denied(request));
    assert(net::catalog(true).empty()&&!net::catalog().empty());
    assert(desk::vault::put(net::dbKey,J::object()));
    {
        net::setup::Session wizard;
        // Reopening during cancellation must not inherit stale events or
        // block the GUI while COM/WebView components unwind.
        std::promise<net::setup::ResponseData> pendingScan;
        wizard.halt=std::make_shared<std::atomic<bool>>(false);
        wizard.op="scan";wizard.token=38;
        wizard.job=pendingScan.get_future();
        auto sessionAction=[&](const char* command,unsigned tag){wizard.handle({{"op",command},{"token",tag}},false);};
        sessionAction("reset",38);
        assert(!wizard.token&&*wizard.halt);
        sessionAction("init",39);
        sessionAction("reset",38);
        assert(wizard.reopen==39&&wizard.working());
        sessionAction("reset",39);
        assert(!wizard.reopen&&wizard.working());
        sessionAction("init",40);wizard.poll();
        assert(wizard.reopen==40&&!wizard.token);
        pendingScan.set_value(net::setup::ResponseData{"ok"});
        wizard.poll();assert(wizard.token==40&&!wizard.reopen&&!wizard.working()&&!wizard.halt);
        sessionAction("reset",40);assert(!wizard.token);
        wizard.token=42;
        wizard.window=net::newId();
        wizard.windows[wizard.window]={nullptr,7,L"C:\\Example\\Demo.exe",L"DemoClass"};
        auto makeItem=[&](int role,std::string selector){
            return wizard.element({{"",selector,"",role},"Button"}).at("ref").get<std::string>();
        };
        auto ref=makeItem(50002,"PrivateToggle");
        auto sameApp=wizard.windows.at(wizard.window),otherApp=sameApp;
        otherApp.window=reinterpret_cast<HWND>(INT_PTR(123));otherApp.pid=9;
        net::setup::ResponseData windowInventory{"ok"};windowInventory.apps={sameApp,otherApp};
        J reportedApps;wizard.op="apps";wizard.report(windowInventory,reportedApps);
        assert(wizard.selections.contains(ref)&&reportedApps.at("apps")[0].at("id")==wizard.window&&reportedApps.at("apps")[0].at("multiple")==true);
        assert(reportedApps.at("apps")[1].at("multiple")==true&&reportedApps.dump().find("DemoClass")==std::string::npos);
        windowInventory.apps={sameApp};wizard.report(windowInventory,reportedApps);
        assert(!reportedApps.at("apps")[0].contains("multiple")&&wizard.windows.size()==1);
        wizard.op.clear();
        assert(ref==makeItem(50002,"PrivateToggle"));
        auto action=J{{"op","check"},{"ref",ref},{"label","Local checkbox"},{"selector","spoof"}};
        assert(wizard.controlFor(action,wizard.window,true).at("selector")=="PrivateToggle");
        auto invalidItem=[&](J item,std::string appRef,bool write){
            try{wizard.controlFor(item,appRef,write);return false;}catch(...){return true;}
        };
        assert(invalidItem(action,wizard.window,false)&&invalidItem(action,net::newId(),true));
        auto wrong=action;wrong["op"]="click";assert(invalidItem(wrong,wizard.window,true));
        J target={{"kind","desktop"},{"agent",false},{"app",wizard.window},{"label","Test program"},{"write",true},
            {"controls",J::array({action})},{"alias","ignored"},{"path","Untrusted"}};
        J message={{"op","save"},{"target",target},{"token",42}};
        desk::busy=true;
        try{wizard.save(message);assert(false);}catch(const desk::Prompt& q){
            assert(q.text.find(L"Demo.exe")!=std::wstring::npos&&q.text.find(L"Untrusted")==std::wstring::npos);
            assert(net::records().empty());desk::accepted=q.text;
        }
        wizard.save(message);
        assert(desk::accepted.empty()&&!wizard.token&&wizard.windows.empty()&&wizard.selections.empty());
        auto store=net::records();
        assert(store.size()==1&&net::catalog(true).empty()&&store.dump().find("ignored")==std::string::npos);
        assert(store.begin()->at("path")=="C:\\Example\\Demo.exe");
        wizard.token=43;
        target={{"kind","browser"},{"label","Local page"},{"agent",true},{"write",true},{"url",base+"/test"},
            {"alias","orders"},{"controls",J::array({J{{"op","select"},{"label","Local list"},{"selector","#private"},{"input","local-only"}}})}};
        auto submit=J{{"op","save"},{"target",target},{"token",43}};
        auto probe=wizard.list({{"revision",9},{"controls",target.at("controls")}},"");
        assert(probe.actions.size()==1&&probe.revision==9&&probe.actions[0].op=="select");
        try{wizard.save(submit);assert(false);}catch(const desk::Prompt& q){
            assert(q.text.find(L"orders")!=std::wstring::npos&&q.text.find(L"local-only")==std::wstring::npos);
            assert(net::records()==store);desk::accepted=q.text;
        }
        wizard.save(submit);
        auto pub=net::catalog(true);
        assert(pub.size()==1&&pub.at(0).at("alias")=="orders"&&pub.dump().find("private")==std::string::npos);
        assert(pub.dump().find("Local")==std::string::npos&&sealed().find("local-only")==std::string::npos);
        // Scope edits keep local capabilities intact. Results of a hidden or
        // revoked action cannot be inspected or smuggled into a later draft.
        auto savedId=pub.at(0).at("id").get<std::string>();
        auto itemId=pub.at(0).at("controls").at(0).at("id");
        auto targetGrant=net::records().at(savedId);
#include "repair-roundtrip.cpp"
        auto version=desk::agent::stamp();
        J agentArgs={{"revision",version},{"connection","orders"},{"actions",J::array({itemId})}};
        remember(desk::agent::accessKey,2);
        auto candidate=desk::agent::invoke("pulse_check_interaction",agentArgs,2);
        assert(candidate.at("valid")==true&&!candidate.at("queued").get<bool>());
        const auto oldDraft=candidate.at("draft");
        wizard.token=44;
        target={{"agent",true},{"alias","report"},{"controls",J::array({J{{"id",itemId},{"tag","client"},
            {"op","click"},{"selector","#not-the-target"},{"input","unexpected"}}})}};
        auto edit=J{{"op","scope"},{"token",44},{"id",savedId},{"before",net::visibility(targetGrant)},{"target",target}};
        auto rejects=[&](J x){try{wizard.scope(x);return false;}catch(const desk::Prompt&){return false;}catch(...){return true;}};
        auto invalidGrant=edit;
        invalidGrant["target"]["controls"][0]["id"]=net::newId();assert(rejects(invalidGrant));
        invalidGrant=edit;invalidGrant["target"]["controls"][0]["tag"]="a b";assert(rejects(invalidGrant));
        invalidGrant=edit;invalidGrant["target"]["controls"][0]["agentHidden"]=true;assert(rejects(invalidGrant));
        invalidGrant=edit;invalidGrant["before"]["enabled"]=false;assert(rejects(invalidGrant));
        try{wizard.scope(edit);assert(false);}catch(const desk::Prompt& q){
            assert(q.text.find(L"report")!=std::wstring::npos&&q.text.find(L"client")!=std::wstring::npos);
            assert(q.text.find(L"local-only")==std::wstring::npos&&q.text.find(L"unexpected")==std::wstring::npos);
            assert(net::records().at(savedId)==targetGrant);
            desk::accepted=q.text;
        }
        wizard.scope(edit);assert(!wizard.token);
        auto latest=net::records().at(savedId);
        targetGrant["alias"]="report";targetGrant["controls"][0]["tag"]="client";
        assert(targetGrant==latest&&desk::agent::stamp()!=version);
        assert(desk::agent::invoke("pulse_check_interaction",agentArgs,2).at("code")=="revision_changed");
        try{desk::agent::prepare("pulse_propose_workflow",oldDraft);assert(false);}catch(...){}
        agentArgs["revision"]=desk::agent::stamp();agentArgs["connection"]="report";agentArgs["actions"]=J::array({"client"});
        candidate=desk::agent::invoke("pulse_check_interaction",agentArgs,2);
        assert(candidate.at("valid")==true);
        auto approvedFlow=desk::agent::prepare("pulse_propose_workflow",candidate.at("draft")).at("value");
        auto op=approvedFlow.at("graph").at(0);
        net::authorize(op,true);
        const auto previousList=pulse::stored(dashboard::ruleKey);
        storeText(dashboard::ruleKey,desk::dump(J::array({approvedFlow})));
        auto graphView=api::inspect({{"revision",api::stamp()},{"index",0}});
        assert(graphView.at("steps").at(0).at("actions")==op.at("actions"));
        assert(graphView.at("steps").at(0).at("connection")==savedId);
        assert(graphView.dump().find("local-only")==std::string::npos);
        edit["before"]=net::visibility(latest);
        edit["target"]["agent"]=false;wizard.token=45;wizard.scope(edit);
        assert(net::catalog(true).empty()&&net::catalog().size()==2&&desk::accepted.empty());
        net::authorize(op,false);
        auto deniedView=api::inspect({{"revision",api::stamp()},{"index",0}});
        assert(!deniedView.at("editable").get<bool>()&&!deniedView.at("steps").at(0).contains("actions"));
        assert(deniedView.dump().find(savedId)==std::string::npos);
        storeText(dashboard::ruleKey,previousList);
        try{net::authorize(op,true);assert(false);}catch(...){}
        try{desk::agent::prepare("pulse_propose_workflow",candidate.at("draft"));assert(false);}catch(...){}
        remember(desk::agent::accessKey,0);
        std::cout<<"Explicit action visibility, stale drafts, revocation and retained local IDs passed"<<std::endl;
        assert(desk::vault::put(net::dbKey,J::object()));
        desk::busy=false;
        std::cout<<"Action guide, scoped windows, confirmation and privacy passed"<<std::endl;
    }
    std::cout<<"Connection transport fixtures passed"<<std::endl;
}
