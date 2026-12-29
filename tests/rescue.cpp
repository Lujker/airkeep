// Called only inside isolatedMigration after HKCU has been redirected and the
// synthetic, manually held guest has a fake registration with a stable id.
void rescueTests(const std::wstring& name,const std::wstring& suffix){
    using dashboard::J;
    namespace r=desk::rescue;
    namespace v=desk::vault;
    namespace dm=desk::modes;
    auto oldStartup=desk::startup,oldMode=dm::data;
    auto oldRaw=dm::rawState;
    desk::startup=J::array();dm::rawState.clear();dm::data=dm::defaults();
    auto refused=[](auto fn){try{fn();}catch(...){return true;}return false;};
    const auto host=dashboard::utf(name);
    auto before=r::capture();r::validate(before);
    assert(before.at("plans").at(host).at("policy")==dashboard::utf(runtimes.at(name).config.encode()));
    J uiConfig={{"lang",1},{"interval",5},{"pins",{"private.exe"}},{"tree",true},
        {"navOrder",{0,2,1,6,5,3,7,9,4}},{"compactUI",true},{"mail",{{"text","private"}}},
        {"workspacePlace",{{"host",host}}},{"endpoints",{"https://example.invalid"}},
        {"overview",{{"order",{"dist","events","private","dist"}},{"wide",{"events"}}}}};
    uiConfig["theme"]="dark";uiConfig["glass"]=false;uiConfig["animate"]=true;
    auto safe=r::portable(uiConfig);
    assert(safe.at("prefs").at("theme")=="dark"&&safe.at("prefs").at("glass")==false&&safe.at("prefs").at("animate")==true);
    assert(r::portable({{"theme","future"},{"animate","on"},{"glass",1}}).at("prefs").empty());
    assert(safe.dump().find("private")==std::string::npos&&safe.dump().find("https")==std::string::npos&&
        safe.dump().find(host)==std::string::npos&&safe.at("prefs").at("overview").at("order").size()==2);
    auto injected=safe;injected["prefs"]["rules"]=J::array();
    assert(refused([&]{r::appearance(injected,before);}));
    auto next=r::appearance(safe,before);
    next["board"]["nodes"].push_back({{"id","synthetic-ui"}});
    next["profiles"]["active"]=1;
    next["profiles"]["profiles"][1]["name"]="Focus";
    next["queue"].push_back(desk::flow::migration("note","Private fixture notice","",""));
    auto policy=runtimes.at(name).config;
    policy.delay=48;policy.services.pop_back();assert(policy.valid());
    next["plans"][host]["policy"]=dashboard::utf(policy.encode());
    auto originalUI=stored(r::uiKey);
    interruptionDrill(suffix,before,next);
    assert(r::capture()==before);
    auto wrong=next;wrong["plans"][host]["id"]="new-install";
    r::Stage session;
    assert(refused([&]{session.review(wrong,true);}));
    assert(v::put(desk::mail::feedKey,{{"message","private_message_never_export"}}));
    assert(v::put(L"TestSecrets.v1",{{"token","private_token_never_export"}}));
    assert(r::capture()==before&&before.dump().find("never_export")==std::string::npos);
    auto file=std::filesystem::temp_directory_path()/(L"pulse-restore-"+dashboard::wide(desk::connections::newId())+L".pulse");
    assert(!std::filesystem::exists(file));
    r::writeFile(file,next);
    assert(refused([&]{r::writeFile(file,before);}));
    assert(r::readFile(file)==next&&!r::fileLocation(L"\\\\server\\share\\demo.pulse"));
    {
        std::fstream f(file,std::ios::binary|std::ios::in|std::ios::out);
        std::string cipher((std::istreambuf_iterator<char>(f)),{});
        assert(cipher.size()>128&&cipher.find("Private fixture notice")==std::string::npos);
        f.clear();f.seekp(0);f.put(char(cipher.front()^0x40));f.flush();assert(f.good());
    }
    assert(refused([&]{r::readFile(file);}));
    assert(DeleteFileW(file.c_str()));file.replace_extension(L".json");
    r::writeFile(file,safe,true);assert(r::readFile(file,true)==safe&&refused([&]{r::readFile(file);}));
    assert(DeleteFileW(file.c_str()));
    auto info=session.review(next,true);
    assert(info.at("boardChanged")==true&&info.at("profilesChanged")==true&&info.at("startupChanged")==true);
    assert(info.dump().find(host)==std::string::npos);
    auto apply=[&](){session.apply({{"token",session.id}});};
    assert(originalUI==stored(r::uiKey));
    storeText(r::uiKey,L"{}");
    assert(refused(apply));storeText(r::uiKey,originalUI);
    r::failAfter=3;
    assert(refused([&]{r::write(before,next);}));
    auto restored=r::capture();
    for(auto& [keyName,value]:before.items())if(restored.at(keyName)!=value)std::cerr<<"Recovery mismatch in "<<keyName<<std::endl;
    if(!v::get(r::pendingKey).empty())std::cerr<<"Recovery pending, code "<<r::recovered<<std::endl;
    assert(restored==before&&v::get(r::pendingKey).empty());r::failAfter=-1;
    auto interrupt=[&]{
        assert(v::put(r::pendingKey,{{"before",before},{"after",next}}));
        storeText(r::uiKey,dashboard::dump(next.at("ui")));
        storeText(desk::flow::seqKey,dashboard::dump(next.at("queue")));
    };
    interrupt();r::recover();assert(r::recovered==1&&r::capture()==before);
    interrupt();storeText(r::uiKey,L"{\"newer\":true}");r::recover();
    assert(r::recovered==-1&&stored(r::uiKey)==L"{\"newer\":true}");
    storeText(r::uiKey,originalUI);r::recover();assert(r::recovered==1&&r::capture()==before);
    assert(desk::busy);
    // A separate editor changed an unrelated value. Return the queue to the
    // previous state but require confirmation before dismissing the conflict.
    interrupt();storeText(r::uiKey,L"{\"laterChange\":true}");
    desk::flow::steps=next.at("queue");
    r::recover();
    assert(r::recovered==-1&&r::state().at("canKeep")==true&&r::conflicts.size()==1&&r::conflicts.contains("ui"));
    assert(desk::flow::steps==before.at("queue")&&stored(desk::flow::seqKey)==dashboard::dump(before.at("queue")));
    assert(stored(r::uiKey)==L"{\"laterChange\":true}");
    assert(refused([&]{r::write(before,next);}));
    bool kept=false;
    try{r::keepCurrent();}catch(const desk::Prompt& q){desk::accepted=q.text;kept=true;}
    assert(kept);
    const auto originalTransaction=v::get(r::pendingKey);
    auto changedTransaction=originalTransaction;
    changedTransaction["extra"]=true;
    assert(v::put(r::pendingKey,changedTransaction));
    assert(refused([&]{r::keepCurrent();})&&v::get(r::pendingKey)==changedTransaction);
    assert(v::put(r::pendingKey,originalTransaction));
    try{r::keepCurrent();assert(false);}catch(const desk::Prompt& q){desk::accepted=q.text;}
    r::keepCurrent();
    assert(r::recovered==2&&v::get(r::pendingKey).empty()&&v::get(r::stash)==before);
    assert(stored(r::uiKey)==L"{\"laterChange\":true}"&&stored(L"Hold/"+name)==L"manual");
    assert(refused([&]{r::keepCurrent();}));
    storeText(r::uiKey,originalUI);
    // Restoring the layout must not consume the first scheduled tick.
    auto originallyFirst=desk::initial;
    auto oldTick=desk::nextRule;
    desk::initial=true;desk::nextRule=911;
    auto justUI=r::appearance(safe,before);
    r::write(before,justUI);assert(r::capture()==justUI);
    r::write(justUI,before);assert(r::capture()==before);
    assert(desk::initial&&desk::nextRule==911);
    desk::initial=originallyFirst;desk::nextRule=oldTick;
    storeText(r::uiKey,originalUI);
    auto confirm=[&](){
        bool wasAsked=false;
        try{apply();}catch(const desk::Prompt& q){desk::accepted=q.text;wasAsked=true;}
        assert(wasAsked);apply();assert(session.id.empty());
    };
    confirm();
    auto live=r::capture();
    assert(live.at("profiles").at("active")==1&&live.at("queue")==next.at("queue")&&
        live.at("plans")==next.at("plans")&&stored(L"Hold/"+name)==L"manual"&&!runtimes.at(name).armed);
    assert(v::get(r::stash)==before);
    session.review(v::get(r::stash),true);confirm();
    auto reverted=r::capture();
    assert(reverted.at("queue")==before.at("queue")&&reverted.at("profiles").at("active")==0&&
        reverted.at("plans")==before.at("plans")&&stored(L"Hold/"+name)==L"manual");
    assert(v::get(L"TestSecrets.v1").at("token")=="private_token_never_export"&&
        v::get(desk::mail::feedKey).at("message")=="private_message_never_export");
    r::write(reverted,before);storeText(r::uiKey,originalUI);
    assert(r::capture()==before);
    for(auto field:{r::pendingKey,r::stash,desk::mail::feedKey,L"TestSecrets.v1",static_cast<const wchar_t*>(dm::storage)})
        assert(!RegDeleteKeyValueW(HKEY_CURRENT_USER,pulse::key,field));
    desk::startup=oldStartup;dm::rawState=oldRaw;dm::data=oldMode;r::recovered=0;
    std::cout<<"Private backup, portable allowlist, rollback on failure/restart, changed host and manual-stop protection passed"<<std::endl;
}
