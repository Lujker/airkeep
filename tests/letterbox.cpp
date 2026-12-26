// The only shared location is a brand new volatile hive owned by this fixture.
int mailFixture(const std::string& suffix,bool hub){
    using dashboard::J;
    assert(desk::connections::idOK(suffix));
    auto branch=L"Software\\PulseMailTest-"+dashboard::wide(suffix);
    HKEY root{};DWORD created{};
    if(hub){
        assert(!RegCreateKeyExW(HKEY_CURRENT_USER,branch.c_str(),0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&root,&created));
        assert(created==REG_CREATED_NEW_KEY);
        HKEY sub{};
        assert(!RegCreateKeyExW(root,pulse::key,0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&sub,nullptr));
        RegCloseKey(sub);
    }else if(RegOpenKeyExW(HKEY_CURRENT_USER,branch.c_str(),0,KEY_ALL_ACCESS,&root))return 5;
    assert(!RegOverridePredefKey(HKEY_CURRENT_USER,root));
    int rc=0;
    if(hub){
        std::string line;
        while(std::getline(std::cin,line)){
            J request=J::parse(line),answer;
            try{
                if(request.at("op")=="snapshot"){
                    auto db=desk::letterbox::database();answer=desk::letterbox::projection(db,graphs::now());
                }else if(request.at("op")=="expire"){
                    auto db=desk::letterbox::database();
                    for(auto& row:db.at("rows"))if(row.at("id")==request.at("id"))row["expires"]=graphs::now()-10;
                    desk::letterbox::save(db);answer=true;
                }else if(request.at("op")=="monitor"){
                    desk::mail::init();desk::letterbox::refresh(true,false);answer=desk::mail::payload(true);
                }else if(request.at("op")=="user"){
                    answer=desk::letterbox::edit(request.at("action"));
                }else answer=desk::letterbox::manage(request);
            }catch(...){answer={{"error",true}};}
            std::cout<<answer.dump()<<std::endl;
        }
    }else rc=desk::agent::run(true);
    assert(!RegOverridePredefKey(HKEY_CURRENT_USER,nullptr));RegCloseKey(root);
    if(hub)assert(!RegDeleteTreeW(HKEY_CURRENT_USER,branch.c_str()));
    return rc;
}
