// Called from both hidden packaged adapters. Route only the test control to
// the temporary key. Use a separate registry branch so the subsequent legacy
// fixture can also verify its original permissions.
{
    namespace api=desk::agent;
    const auto tempBranch=L"Software\\PulseStudyFixture-"+dashboard::wide(net::newId());
    HKEY tempRoot{};DWORD tempCreated{};
    assert(!RegCreateKeyExW(HKEY_CURRENT_USER,tempBranch.c_str(),0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&tempRoot,&tempCreated));
    assert(tempCreated==REG_CREATED_NEW_KEY&&!RegOverridePredefKey(HKEY_CURRENT_USER,tempRoot));
    HKEY tempPrefs{};
    assert(!RegCreateKeyExW(tempRoot,pulse::key,0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&tempPrefs,nullptr));
    RegCloseKey(tempPrefs);
    auto previousBusy=desk::busy;desk::busy=true;
    pulse::remember(api::accessKey,3);
    J user={{"before",""},{"op","add"},{"name","Lab"},{"explore",true},{"propose",true},{"grants",J::object()}};
#ifndef AIR_APP_GUIDE_TEST
    if(tourTest)user["navigate"]=true;
#endif
    try{api::clients::manage(user);assert(false);}catch(const desk::Prompt& q){desk::accepted=q.text;}
    auto issued=api::clients::manage(user);
    api::Session client;
    client.actionHash=api::clients::verifier(issued.at("issued"));
    J hello={{"id",1},{"jsonrpc","2.0"},{"method","initialize"},{"params",{{"protocolVersion","2025-11-25"}}}};
    assert(client.respond(hello).contains("result"));
    client.respond({{"jsonrpc","2.0"},{"method","notifications/initialized"}});
    auto tool=[&](const char* name,J params=J::object())->J{
        auto result=client.respond({{"id",2},{"jsonrpc","2.0"},{"method","tools/call"},{"params",{{"name",name},{"arguments",std::move(params)}}}});
        assert(result.contains("result"));
        return result.at("result").at("structuredContent");
    };
    assert(evaluate(L"guideButton('study').click();true")==true);
    auto scan=request("study");
    session.studyTicket=scan.at("revision");session.studyWrites=scan.at("write");
#ifdef AIR_APP_GUIDE_TEST
    assert(session.windows.at(scan.at("app").get<std::string>()).window==child);
    session.halt=std::make_shared<std::atomic<bool>>(false);
    session.beginDesktop(scan,"study");
    assert(pump([&]{session.poll();return !session.working();}));
#else
    session.webQuery(scan);
    assert(waitUpdate("survey"));
#endif
    assert(!session.learning.offered.empty()&&session.currentTarget());
#ifndef AIR_APP_GUIDE_TEST
    if(tourTest){
#include "journey-roundtrip.cpp"
    }else
#endif
    {
    assert(evaluate(LR"((()=>{
        const rows=[...guideRoot().querySelectorAll('[data-study-item]')]
        const input=rows.find(x=>/quantity|^104$/.test(x.parentElement.querySelector('small').title))
        if(!input||!rows.length)return false
        input.click()
        const text=input.closest('.studyChoice').querySelector('input[type=text]')
        text.value='Total';text.dispatchEvent(new Event('input',{bubbles:true}))
        guideButton('studyShare').click()
        return true
    })())")==true);
    auto shareRequest=request("shareStudy");
    auto& learning=session.learning;
    assert(shareRequest.at("elements").size()==1&&shareRequest.at("client")==issued.at("client"));
    try{learning.prepare(shareRequest);assert(false);}catch(const desk::Prompt& q){
        assert(q.text.find(L"Total")!=std::wstring::npos&&!learning.active());desk::accepted=q.text;
    }
    net::setup::reply(session.token,learning.prepare(shareRequest));
    auto inventorySample=tool("airkeep_inspect_interface");
    assert(inventorySample.at("elements").size()==1&&inventorySample.at("elements")[0].at("label")=="Total");
    assert(inventorySample.dump().find("127.0.0.1")==std::string::npos&&inventorySample.dump().find("quantity")==std::string::npos);
    J studyPlan={{"session",inventorySample.at("session")},{"steps",J::array({{{"element",inventorySample.at("elements")[0].at("id")},{"action","read"}}})}};
    auto sentPlan=tool("airkeep_propose_actions",studyPlan);
    assert(sentPlan.at("submitted")==true&&sentPlan.at("executed")==false);
    assert(net::records().empty()&&pulse::stored(api::boxKey).empty());
    auto notice=learning.poll();
    assert(notice.at("code")=="proposal");
    net::setup::reply(session.token,notice);
    if(!pump([&]{return evaluate(L"!!guideButton('studyAdd')||qaErrors.length>0")==true;}))
        std::cerr<<"Approval state: "<<evaluate(L"guideRoot().querySelector('[data-study]').textContent.slice(0,200)").dump()<<std::endl;
    if(evaluate(L"qaErrors.length")!=0)std::cerr<<"Approval error: "<<evaluate(L"qaErrors").dump()<<std::endl;
    assert(evaluate(L"guideButton('studyAdd').click();true")==true);
    auto acceptStudy=request("takeStudy");
    assert(session.currentTarget());
    net::setup::reply(session.token,learning.take(acceptStudy));
    assert(evaluate(L"guideRoot().querySelectorAll('li[data-index]').length")==1);
    assert(evaluate(L"guideRoot().querySelector('[data-field=op]').value")=="read");
    assert(tool("airkeep_inspect_interface").at("valid")==false&&net::records().empty());
    assert(evaluate(L"guideButton('clear').click();guideButton('discard').click();guideRoot().querySelectorAll('li[data-index]').length")==0);
    std::cout<<"Owner preview, dedicated key, single-element native survey and MCP draft import passed"<<std::endl;
    }
    assert(!RegOverridePredefKey(HKEY_CURRENT_USER,nullptr));
    RegCloseKey(tempRoot);assert(!RegDeleteTreeW(HKEY_CURRENT_USER,tempBranch.c_str()));
    desk::busy=previousBusy;
}
