void sceneTests(){
    using namespace dashboard;
    namespace s=scene;
    namespace m=desk::modes;
    m::holdManual(100,15);
    assert(m::manual(110)&&m::manual(900099)&&!m::manual(900100));
    assert(m::adaptiveChoice(true,false,false,1,2,true)==-1);
    assert(m::adaptiveChoice(false,true,false,1,2,true)==-1);
    assert(m::adaptiveChoice(false,false,true,1,2,true)==-1);
    assert(m::adaptiveChoice(false,false,false,1,2,true)==1);
    assert(m::adaptiveChoice(false,false,false,-1,2,true)==2);
    assert(m::adaptiveChoice(false,false,false,-1,-1,true)==4);
    m::holdManual(200,0);assert(!m::manual(200));
    auto sanitized=desk::flow::graphOps::visibleVars(J{{"x",22},{"apiToken",8321},{"name","secret-value"}});
    assert(sanitized.at("x")==22&&sanitized.dump().find("8321")==std::string::npos&&sanitized.dump().find("secret-value")==std::string::npos);
    scene::Edge e;
    assert(!e.transition("cpu",1,1000)&&!e.transition("cpu",1,4000));
    assert(!e.transition("cpu",0,7000)&&e.transition("cpu",1,10000));
    assert(!e.transition("cpu",1,10000)&&!e.transition("cpu",0,8000));
    assert(!e.transition("cpu",std::nullopt,13000)&&!e.transition("cpu",1,16000));
    assert(!e.transition("cpu",0,19000)&&!e.transition("cpu",1,50000));
    for(auto k:{"game","foreground","exit","file","ac","batteryPower","cpu","free","battery","removable","fullscreen","online"}){
        std::string kind=k;
        std::string subject=kind=="file"?"C:\\Fixtures\\marker.bin":kind=="game"||kind=="foreground"||kind=="exit"?"player.exe":"";
        auto number=kind=="free"||kind=="cpu"||kind=="battery"?50:0;
        J desc={{"kind",kind},{"subject",subject},{"value",number}};
        assert(s::valid(desc));
        Event state;
        std::map<std::string,J> requests;
        desk::signals::Batch snapshot;
        auto sendReading=[&](ULONGLONG stamp,ULONGLONG v){
            snapshot.at=stamp;snapshot.values[desc.dump()]=v;
            return desk::signals::fired(state,stamp+3000,desc,snapshot,requests);
        };
        bool exitApp=kind=="exit";
        assert(!sendReading(1000,exitApp)&&sendReading(4000,!exitApp));
        assert(!sendReading(7000,exitApp)&&!sendReading(10000,!exitApp));
        assert(requests.size()==1);
    }
    assert(!s::valid({{"kind","file"},{"subject","\\\\server\\app.exe"},{"value",0}}));
    assert(!s::valid({{"kind","file"},{"subject","C:\\a\\..\\secret"},{"value",0}}));
    assert(!s::valid({{"kind","game"},{"subject","anything.ps1"},{"value",0}}));
    assert(!s::valid({{"kind","cpu"},{"subject",""},{"value",101}}));
    pulse::Sample fixture;fixture.memory=80;fixture.available=1023*1048576;fixture.cpu=87;
    assert(desk::signals::observe({{"kind","free"},{"subject",""},{"value",1024}},fixture)==1);
    assert(desk::signals::observe({{"kind","cpu"},{"subject",""},{"value",90}},fixture)==0);
    scene::Edge changes;
    assert(!changes.transition("file",0,1000)&&changes.transition("file",15,4000));
    assert(changes.transition("file",16,7000)&&!changes.transition("file",0,10000));
    desk::center::Scratch root;auto path=root.dir/L"headers";
    assert(s::fileStamp(path.wstring())==0);
    std::ofstream(path)<<"test";assert(s::fileStamp(path.wstring()).value()>0);
    std::cout<<"Event edges, files, missing samples, cooldown and shared measurements passed.\n";
}
