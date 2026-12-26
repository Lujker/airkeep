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
    std::cout<<"Connection transport fixtures passed"<<std::endl;
}
