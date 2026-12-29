// The only shared location is a brand new volatile hive owned by this fixture.
int mailFixture(const std::string& suffix,bool hub,bool studyFixture=false){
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
    if(studyFixture&&hub){
        namespace api=desk::agent;
        namespace net=desk::connections;
        net::study::Review editor;
        pulse::remember(api::accessKey,3);
        desk::busy=true;
        std::string line;
        while(std::getline(std::cin,line)){
            J request=J::parse(line),answer;
            auto review=[&](auto act){
                try{act();assert(false);}catch(const desk::Prompt& q){desk::accepted=q.text;}
                return act();
            };
            try{
                if(request.at("op")=="skillSeed"){
                    assert(!editor.active()&&net::records().empty());seedInteractions(true);answer=true;
                }else if(request.at("op")=="scan"){
                    auto desktop=request.at("desktop").get<bool>();
                    editor.start(desktop,request.at("write"));
                    auto fillTarget=desktop?J{{"ref",net::newId()},{"type",50004}}:
                                            J{{"selector","#private"},{"kind","input"},{"stability","stable"}};
                    editor.append("input","secret code",fillTarget,"internal-only");
                    editor.append("button","Refresh",desktop?J{{"ref",net::newId()},{"type",50000}}:
                        J{{"selector","#privateRun"},{"kind","button"},{"stability","stable"}},"local-only");
                    editor.append("number","Total",desktop?J{{"ref",net::newId()},{"type",50020}}:
                        J{{"selector","#privateOutput"},{"kind","number"},{"stability","stable"}},"local-only");
                    editor.append("file","Document",{},"not supported");
                    if(request.value("journey",false)){
                        editor.boundary=L"Test only";
                        editor.append(desktop?"tab":"link","Orders",
                            desktop?J{{"ref",net::newId()},{"type",50019}}:J{{"selector","#orders"},{"route","/orders"}},"local-only");
                    }
                    answer=editor.preview(false);
                }else if(request.at("op")=="share")answer=review([&]{return editor.prepare(request);});
                else if(request.at("op")=="poll")answer=editor.poll();
                else if(request.at("op")=="arrive"){
                    editor.advance();
                    editor.append("number","Amount",{{"selector","#sum"}},"private");
                    auto index=std::to_string(editor.trail.size());
                    const bool travel=request.value("many",false);
                    const std::string label=travel?"Sales "+index:"Sales";
                    if(editor.kind=="desktop")editor.append("tab",label,{{"ref",net::newId()},{"type",50019}},"sales"+index);
                    else editor.append("link",label,{{"selector","#sales"},{"route","/sales"+index}},"local");
                    if(travel){
                        if(editor.kind=="desktop")editor.append("tab","Repeat",{{"ref",net::newId()},{"type",50019}},"local-only");
                        else editor.append("link","Repeat",{{"selector","#again"},{"route","/orders"}},"again");
                        for(int i=1;i<=38;++i)editor.append("input","Field "+std::to_string(i),{{"selector","#"+std::to_string(i)}},"local");
                    }
                    answer=editor.publishScreen(travel);
                }
                else if(request.at("op")=="take")answer=editor.take(request);
                else if(request.at("op")=="cancel"){editor.clear();answer=true;}
                else if(request.at("op")=="expire"&&editor.active()){editor.link.data->until=GetTickCount64();answer=true;}
                else if(request.at("op")=="stall"&&editor.active()){InterlockedExchange64(&editor.link.data->heartbeat,GetTickCount64()-6000);answer=true;}
                else{
                    request["before"]=api::clients::database().at("revision");
                    answer=review([&]{return api::clients::manage(request);});
                }
            }catch(...){answer={{"error",true}};desk::accepted.clear();}
            std::cout<<answer.dump()<<std::endl;
        }
    }else if(hub){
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
                }else if(request.at("op")=="masked"){
                    desk::mail::init();desk::letterbox::refresh(true,false);answer=desk::fly::snapshot(true);
                }else if(request.at("op")=="monitor"){
                    desk::mail::init();desk::letterbox::refresh(true,false);answer=desk::mail::payload(true);
                }else if(request.at("op")=="user"){
                    answer=desk::letterbox::edit(request.at("action"));
                }else answer=desk::letterbox::manage(request);
            }catch(...){answer={{"error",true}};}
            std::cout<<answer.dump()<<std::endl;
        }
    }else rc=desk::agent::run(!studyFixture,studyFixture);
    assert(!RegOverridePredefKey(HKEY_CURRENT_USER,nullptr));RegCloseKey(root);
    if(hub)assert(!RegDeleteTreeW(HKEY_CURRENT_USER,branch.c_str()));
    return rc;
}
