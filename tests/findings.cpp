void findingTests(){
    using namespace desk::diagnosis;
    using dashboard::J;
    J totals;
    dashboard::guestMemory(totals,{L"MemTotal: 1048576 kB",L"MemAvailable: 524288 kB",L"Cached: 32768 kB",L"SwapFree: -10 kB",L"Buffers: -20 kB"});
    assert(totals["guestMemory"]["Cached"]==32&&!totals["guestMemory"].contains("SwapFree"));
    assert(bootField(L"<Data Name='UserLogonWaitDuration'>812</Data>",L"UserLogonWaitDuration")==812);
    assert(bootField(L"<Data Name=\"BootTime\">1034</Data>",L"BootTime")==1034);
    assert(bootField(L"<Data Name='BootTime'>bad</Data>",L"BootTime")==-1);
    assert(rebootAfterUpdate(L"<Data Name='BootIsRebootAfterInstall'>false</Data>")==0);
    assert(rebootAfterUpdate(L"<Data Name='BootIsRebootAfterInstall'>TRUE</Data>")==1);
    assert(rebootAfterUpdate(L"<Data Name='BootTime'>100</Data>")==-1);
    std::deque<Point> h;
    auto read=[&]{return Trend::measure(h,[](auto& p){return p.ram;},85,5);};
    assert(read().at("state")=="missing");
    auto fill=[&](auto next){
        h.clear();
        for(int i=0;i<101;i++)h.push_back(Point{3000ull*(i+1),next(i)});
    };
    fill([](int){return 52;});
    auto ordinary=read();
    assert(ordinary.at("state")=="normal"&&ordinary["baseline"]["median"]==52);
    fill([](int i){return i==80?91:52;});assert(read().at("state")=="spike");
    fill([](int i){return i%30==0?91:52;});assert(read().at("state")=="repeated");
    fill([](int i){return 50+i/6;});
    assert(read().at("state")=="growth"&&read().at("delta")>=5);
    h.back().t+=60000;assert(read().at("state")!="growth");
    h.erase(h.begin()+6,h.end());assert(read().at("state")=="short");
    auto saved=Trend::measure(h,[](auto& p){return p.ram;},85,5,std::vector<int>(40,30));
    assert(saved.at("state")=="above"&&saved.at("personal")==true);
    h.back().ram=-1;assert(read().at("state")=="missing");
    std::cout<<"Reference ranges, ordinary load, transient and repeated peaks, sustained growth and missing coverage passed."<<std::endl;
}
