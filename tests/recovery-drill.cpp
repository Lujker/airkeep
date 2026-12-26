// Only this test executable ever receives the artificial branch. Another
// process exits during the real write(), so stack unwinding cannot roll back.
// Every reader is a fresh process. No WSL inventory, service, login or work
// is started, and every HKCU write is redirected into the parent test hive.
constexpr auto labInputKey=L"RecoveryFixture.v1";
int recoveryChild(const std::string& suffix,const std::string& nonce,const std::string& mode){
    namespace r=desk::rescue;
    namespace dm=desk::modes;
    using dashboard::J;using dashboard::load;
    assert(!IsUserAnAdmin()&&desk::connections::idOK(suffix)&&desk::connections::idOK(nonce));
    const auto branch=L"Software\\PulseIsolatedTest-"+dashboard::wide(suffix);
    HKEY root{};
    assert(!RegOpenKeyExW(HKEY_CURRENT_USER,branch.c_str(),0,KEY_READ|KEY_WRITE,&root));
    assert(!RegOverridePredefKey(HKEY_CURRENT_USER,root));
    const auto scenario=desk::vault::get(labInputKey);
    assert(scenario.is_object()&&scenario.at("nonce")==nonce);
    const auto& before=scenario.at("before");const auto& next=scenario.at("next");
    const std::wstring host=L"OfflineFixture";
    assert(before.at("plans").size()==1&&before.at("plans").contains(dashboard::utf(host)));
    assert(stored(L"Hold/"+host)==L"manual"&&guestBlocked(host));
    assert(setting(desk::admin::preference,0)==1&&setting(desk::admin::scopeKey,0)==13);
    if(mode.size()==1){
        assert(mode[0]>='0'&&mode[0]<='9');
        r::exitAfter=mode[0]-'0';
        r::write(before,next);
        return 23;
    }
    assert(mode=="recover"||mode=="steady"||mode=="committed");
    // Load the same global sections Pulse initializes before wWinMain.
    desk::rules=load(dashboard::ruleKey,J::array());
    desk::flow::steps=load(desk::flow::seqKey,J::array());
    desk::startup=load(dashboard::startupKey,J::array());
    dm::rawState=stored(dm::storage);dm::data=load(dm::storage,dm::defaults());
    assert(desk::initial);
    r::recover();
    assert(r::recovered==(mode=="recover"?1:0)&&desk::initial);
    assert(desk::vault::get(r::pendingKey).empty()&&desk::vault::get(r::stash)==before);
    const auto& expected=mode=="committed"?next:before;
    const auto& target=expected.at("plans").at(dashboard::utf(host));
    assert(stored(L"Runtime/"+host)==r::policyValue(target));
    for(size_t i=0;i<r::fields.size();++i)assert(setting(r::fields[i],r::fallbacks[i])==expected.at("flags").at(i));
    assert(guestBlocked(host)&&stored(L"Hold/"+host)==L"manual"&&stored(L"StopBarrier/"+host)==L"manual");
    assert(setting(desk::admin::preference,0)==1&&setting(desk::admin::scopeKey,0)==13);
    assert(expected.at("queue")==desk::flow::steps&&expected.at("rules")==desk::rules);
    assert(expected.at("apps")==desk::startup&&expected.at("profiles")==dm::data);
    assert(load(r::uiKey,J::object())==expected.at("ui")&&desk::studio::layout()==expected.at("board"));
    assert(!RegOverridePredefKey(HKEY_CURRENT_USER,nullptr));RegCloseKey(root);
    return 0;
}
void interruptionDrill(const std::wstring& suffix,const dashboard::J& before,dashboard::J next){
    namespace r=desk::rescue;
    namespace v=desk::vault;
    using dashboard::J;
    const auto layoutText=stored(r::uiKey);
    auto token=desk::connections::newId();
    next["flags"][0]=27;next["flags"][15]=1;next["flags"][16]=1;
    next["rules"]=J::array({{{"name","Watch"},{"machine","OfflineFixture"},{"t",2},{"c",3},{"a",1},{"next",-1},
        {"on",false},{"limit",88},{"script",0},{"unit","user/example.timer"}}});
    next["apps"]=J::array({{{"path","C:\\Sandbox\\not-present.exe"},{"on",false},{"delay",60}}});
    blockGuest(L"OfflineFixture",true);
    assert(v::put(labInputKey,{{"nonce",token},{"before",before},{"next",next}}));
    auto launch=[&](std::wstring mode,DWORD status){
        wchar_t exe[4096]{};
        DWORD len=GetModuleFileNameW(nullptr,exe,4096);assert(len&&len<4096);
        std::wstring args=L"widget.exe --recovery-child "+suffix+L" "+dashboard::wide(token)+L" "+mode;
        STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
        assert(CreateProcessW(exe,args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi));
        pulse::Handle child(pi.hProcess);CloseHandle(pi.hThread);
        DWORD rc{};assert(WaitForSingleObject(child.value,30000)==WAIT_OBJECT_0&&GetExitCodeProcess(child.value,&rc));
        if(rc!=status)std::wcerr<<L"Interrupted import fixture "<<mode<<L" returned "<<rc<<std::endl;
        assert(rc==status);
    };
    for(int point:{8,0,1,2,3,4,5,6,7,9}){
        launch(std::to_wstring(point),170+point);
        if(point==9){
            launch(L"committed",0);
            // A completed private restore must remain in place. Put back the
            // lab profile via the same production transaction, then reload.
            assert(v::get(r::pendingKey).empty());
            r::write(next,before);
            assert(desk::rescue::capture()==before&&J::parse(dashboard::utf(stored(r::uiKey)))==before.at("ui"));
            // A new, successful import may serialize an equivalent JSON
            // object in canonical order. Put back the outer fixture's bytes.
            storeText(r::uiKey,layoutText);
            assert(v::put(r::stash,before));
        }else launch(L"recover",0);
        launch(L"steady",0);
        assert(stored(r::uiKey)==layoutText);
        assert(stored(L"Hold/OfflineFixture")==L"manual"&&guestBlocked(L"OfflineFixture"));
    }
    assert(!RegDeleteKeyValueW(HKEY_CURRENT_USER,pulse::key,labInputKey));
    assert(!RegDeleteKeyValueW(HKEY_CURRENT_USER,pulse::key,L"StopBarrier/OfflineFixture"));
    std::cout<<"Recovery drill: 10 process exits, 20 fresh readers, settings, queue, sign-in, registration, manual hold and permission flags passed."<<std::endl;
}
