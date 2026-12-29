// Only in the new reader, AFTER redirection of HKEY_CURRENT_USER. Test a
// settings copy from a previous version without starting the monitor or WSL.
void privateCopy(){
    namespace fs=std::filesystem;
    namespace copy=desk::rescue::installation;
    if(!lab.request.contains("copyId"))return;
    const char* step="preparation";
    try{
        std::string id=lab.request.at("copyId");
        assert(id.size()==32&&id.find_first_not_of("0123456789abcdef")==std::string::npos);
        auto dir=fs::absolute(fs::path("build")/"upgrade"/("roundtrip-"+id));
        assert(fs::is_directory(dir)&&!fs::is_symlink(dir));
        const auto path=(dir/L"Setup.pulse").wstring();
        auto pick=[&]{return path;};
        const auto original=snapshot();
        step="checking empty";
        assert(copy::registeredPlans().empty()); // Fresh host with no WSL.
        step="registration";
        const std::array<const wchar_t*,2> hosts={guest,L"OtherLab"};
        for(const auto* host:hosts){
            auto sub=std::wstring(L"Software\\Microsoft\\Windows\\CurrentVersion\\Lxss\\guid-")+host;
            DWORD created{};HKEY fixtureKey{};
            assert(!RegCreateKeyExW(HKEY_CURRENT_USER,sub.c_str(),0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&fixtureKey,&created));
            assert(created==REG_CREATED_NEW_KEY);
            assert(!RegSetValueExW(fixtureKey,L"DistributionName",0,REG_SZ,reinterpret_cast<const BYTE*>(host),DWORD((wcslen(host)+1)*sizeof(wchar_t))));
            auto root=dir.wstring();
            assert(!RegSetValueExW(fixtureKey,L"BasePath",0,REG_SZ,reinterpret_cast<const BYTE*>(root.c_str()),DWORD((root.size()+1)*sizeof(wchar_t))));
            RegCloseKey(fixtureKey);
        }
        step="snapshot";
        auto expected=copy::snapshot();
        std::vector<airfiles::File> folderLocks;
        wchar_t temporary[MAX_PATH]{};
        auto count=GetTempPathW(MAX_PATH,temporary);
        assert(count&&count<MAX_PATH);
        assert(!copy::destination(std::wstring(temporary)+L"NeverWritten.pulse",folderLocks)&&folderLocks.empty());
        assert(!copy::destination(path+L".txt",folderLocks)&&folderLocks.empty());
        assert(!copy::destination((dir/L".."/L"NotHere.pulse").wstring(),folderLocks));
        assert(expected.at("plans").size()==2);
        assert(expected.at("plans").at("FictionalLab").at("id")=="guid-FictionalLab");
        assert(expected.at("plans").at("FictionalLab").at("policy")==original.at("Runtime/FictionalLab"));
        assert(expected.at("rules").size()==1&&expected.at("queue").size()==2);
        assert(expected.at("board")==desk::studio::layout()&&expected.at("profiles")==desk::modes::data);
        if(lab.request.value("writeCopy",false)){
            assert(!fs::exists(path));
            step="cancel";
            assert(copy::save([]{return std::wstring{};})==copy::Cancelled);
            assert(!fs::exists(path));
            step="source change";
            assert(copy::save([&]{
                pulse::remember(L"Compact",0);return path;
            })==copy::Invalid);
            pulse::remember(L"Compact",1);
            assert(!fs::exists(path));
            step="recovery";
            assert(desk::vault::put(desk::rescue::pendingKey,J{{"test",true}}));
            assert(copy::save(pick)==copy::Incomplete&&!fs::exists(path));
            assert(desk::vault::put(desk::rescue::pendingKey,J::object()));
            step="policy";
            auto saved=pulse::stored(L"Runtime/FictionalLab");
            pulse::storeText(L"Runtime/FictionalLab",L"malformed");
            assert(copy::save(pick)==copy::Invalid&&!fs::exists(path));
            pulse::storeText(L"Runtime/FictionalLab",saved+std::wstring(1,0)+L"extra");
            assert(copy::save(pick)==copy::Invalid&&!fs::exists(path));
            pulse::storeText(L"Runtime/FictionalLab",saved);
            step="write";
            assert(copy::save(pick)==copy::Copied);
            assert(fs::is_regular_file(path));
        }
        // A second launch in a fresh volatile hive must be able to decode exactly
        // the same file. It must never overwrite a previously saved document.
        step="existing";
        assert(copy::save(pick)==copy::CannotSave);
        step="readback";
        auto result=desk::rescue::readFile(path);
        assert(result==expected);
        for(const auto* host:hosts)runtimes[host].config=pulse::Policy::read(host);
        step="check plans";
        assert(desk::rescue::capture()==result);
        step="review";
        desk::rescue::Stage review;
        auto preview=review.review(result,true);
        assert(preview.at("local")==true&&preview.at("plans")==2&&preview.at("profiles")==6);
        assert(!preview.at("boardChanged").get<bool>()&&!preview.at("startupChanged").get<bool>());
        assert(snapshot()==original&&pulse::guestBlocked(guest));
        runtimes.clear();
    }catch(const std::exception& e){
        std::cerr<<"Copy fixture: "<<step<<" failed ("<<e.what()<<")"<<std::endl;
        std::exit(12);
    }
}
