void chronicleTests(){
    using namespace desk::chronicle;
    using dashboard::J;
    auto now=graphs::now();
    Book test;
    test.append({now,OS,Started,"","",1});
    assert(test.rows.empty());
    test.enabled=true;test.retention=0;
    for(int i=0;i<500;i++)test.append({now-600000+i*1000,Guest,Started,"Fixture","Fixture"});
    assert(test.rows.size()==300);
    test.append({now,Engine,Stopped,"docker-desktop","docker-desktop"});
    test.append({now,Engine,Stopped,"docker-desktop","docker-desktop"});
    auto payload=test.payload();
    assert(payload.size()==300&&payload.back()[1]==Engine);
    payload.push_back(payload.back());payload.push_back("personal message");
    payload.push_back(J::array({now+300,3,2,"unit","",1}));
    payload.push_back(J::array({now,88,22,"private","",1}));
    Book next;next.read(payload,now);
    assert(next.payload()==test.payload());
    next.prune(now-60000);
    assert(next.rows.back().at<=now-60000);
    next.prune(now+31*day);
    assert(next.rows.empty());
    test.retention=2;
    for(int i=0;i<2500;i++)test.append({now+i*1000,Service,Failed,std::string(180,'a'),std::string(180,'b')});
    assert(test.rows.size()==2200&&test.encode().size()<=300000);
    test.clear();assert(test.payload().empty());
    book.enabled=true;
    J units=J::array({{{"id","worker.service"},{"state","active"},{"description","secret body"}}});
    observeServices("Guest",units);assert(book.rows.empty());
    units[0]["state"]="failed";observeServices("Guest",units);observeServices("Guest",units);
    units[0]["state"]="active";observeServices("Guest",units);
    assert(book.rows.size()==2&&book.rows.front().state==Failed&&book.rows.back().state==Recovered);
    assert(book.payload().dump().find("secret")==std::string::npos);
    J input=J::array({{{"id","p90-1200"},{"path","Secret"}}});
    {
        const J metricFrame={{"total",16},{"cpu",33},{"memory",7},{"gpu",2},{"rows",input}};
        auto off=desk::DashboardFrame::encode(metricFrame);
        assert(off.page==-1&&off.message.empty()&&!off.ids&&off.icons.empty()&&off.point.valid(graphs::now()));
        auto noHistory=desk::DashboardFrame::encode(metricFrame,1,7,false);
        assert(!noHistory.ids&&noHistory.generation==7);
        auto failed=metricFrame;failed["processScanFailed"]=true;
        assert(!desk::DashboardFrame::encode(std::move(failed),1,7,true).ids);
        auto sampleRows=metricFrame;sampleRows.at("rows").push_back({{"id","p18-0"}});
        auto packet=desk::DashboardFrame::encode(std::move(sampleRows),1,8,true);
        assert(packet.ids&&*packet.ids==desk::DashboardFrame::Ids{"p90-1200"});
        assert(packet.message.find(L"p18-0")!=std::wstring::npos);
    }
    {
        // The shipping Sampler seeds an empty array even before it knows
        // whether enumeration succeeded. Do not send it twice or drop rows.
        dashboard::ProcessRows stream(true);
        dashboard::ProcessTable actual(2,&stream);
        J seedData={{"rows",J::array()},{"cpu",5},{"total",8},{"memory",2},{"icons",J::object()}};
        const auto exeSlot=actual.program("Test.exe","Test","C:\\Demo.exe");
        actual.add("p89-180573799663701437",89,exeSlot,41,0.5);
        actual.add("p90-0",90,exeSlot,0,0);
        actual.finish(seedData);
        assert(!seedData.contains("rows"));
        auto wire=desk::DashboardFrame::encode(std::move(seedData),1,0,true,&stream);
        auto parsed=J::parse(wire.message).at("metrics");
        assert(parsed.at("view")==1&&parsed.at("processFormat")==1&&parsed.at("rows").size()==2);
        assert(parsed.at("rows").at(0).at(0)=="p89-180573799663701437");
        assert(wire.ids&&wire.ids->size()==1&&wire.ids->contains("p89-180573799663701437"));
        dashboard::ProcessRows interrupted(true);
        auto unavailable=desk::DashboardFrame::encode(J{{"processScanFailed",true},{"rows",J::array()}},1,1,true,&interrupted);
        assert(!unavailable.ids&&J::parse(unavailable.message)["metrics"]["processScanFailed"]==true);
    }
    {
        dashboard::ProcessTable table(4);
        const auto n=table.program("Example.exe","Example","D:\\Apps\\Example.exe");
        assert(table.program("Example.exe","Example","D:\\Apps\\Example.exe")==n);
        const auto alt=table.program("Example.exe","Example","D:\\Other\\Example.exe");
        assert(n!=alt);
        table.add("p90-138702957890012345",90,n,9.25,0,-1.,12.5,26,5);
        table.add("p91-0",91,alt,11,-1.,0);
        table.add("p92-88",92,table.program("vmmemWSL","",""),722,13,-1,-1,0,3,true);
        table.add("p93-0",93,n,122,5);
        J data=J::object();table.finish(data);
        assert(data["rows"][3]==J::array({"p93-0",93,n,122,5}));
        assert(data["rows"][3][3].is_number_unsigned()&&data["rows"][3][4].is_number_unsigned());
        const auto& wireSample=data.at("rows");
        assert(data.at("processFormat")==1&&data.at("programs").size()==3);
        assert(wireSample.at(0)==J::array({"p90-138702957890012345",90,n,9.25,0,nullptr,12.5,26,5}));
        assert(wireSample.at(1)==J::array({"p91-0",91,alt,11,nullptr,0,nullptr}));
        assert(wireSample.at(2).at(9)==true);
        auto packet=desk::DashboardFrame::encode(std::move(data),1,0,true);
        assert(packet.ids&&packet.ids->size()==2&&packet.ids->contains("p90-138702957890012345")&&!packet.ids->contains("p91-0"));
    }
    auto track=[&](long long at){
        auto packet=desk::DashboardFrame::encode(J{{"rows",input}},1,0,true);
        assert(packet.ids&&packet.ids->size()==1);
        observeProcesses(std::move(*packet.ids),at);
    };
    track(now);input[0]["id"]="p90-1202";track(now+2000);
    assert(book.rows.size()==4&&book.rows.back().state==Stopped);
    input[0]["id"]="p90-1204";track(now+700000);
    assert(book.rows.size()==4&&book.payload().dump().find("Secret")==std::string::npos);
    configure(false);book.clear();book.dirty=false;
    emit(Service,Started,"new");assert(book.rows.empty()&&!book.dirty);
    std::cout<<"Event retention, clock reversal, restart, source transitions and sleep gaps passed."<<std::endl;
}
