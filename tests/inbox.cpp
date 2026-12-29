void notificationGeometry(){
    auto previous=dpi;
    for(int scale:{96,120,144,168,192}){
        dpi=scale;
        for(auto area:{RECT{0,0,1920,1040},RECT{-1280,-120,0,720},RECT{110,-900,940,-50},RECT{50,20,670,500}}){
            for(bool top:{true,false})for(bool hoverOnly:{true,false}){
                LONG y=top?area.top:area.bottom;
                RECT edge{area.right-110,y,area.right-22,y};
                auto r=bell::placement(edge,area,scale,hoverOnly),intersection=RECT{};
                assert(!IsRectEmpty(&r)&&IntersectRect(&intersection,&area,&r)&&EqualRect(&r,&intersection));
                assert(top?r.top==area.top+6:r.bottom==area.bottom-6);
            }
        }
        for(int room:{31,53,54,121,362,588}){
            int pos=bell::reserve(room,120);assert(pos<0||pos+bell::width<=room);
            if(pos>=0){
                bell::start=pos;
                assert(bell::hit(MulDiv(pos,dpi,96))&&!bell::hit(MulDiv(pos+bell::width,dpi,96)));
            }
        }
        auto hidden=bell::placement({},{0,0,135,90},scale,false);
        assert(IsRectEmpty(&hidden));
    }
    bell::start=-1;dpi=previous;
    std::cout<<"Taskbar geometry, negative coordinates, both edges, tight work areas and 100-200% hit testing passed."<<std::endl;
}
void inboxTests(){
    notificationGeometry();
    using namespace desk::mail;
    using namespace desk::chronicle;
    using dashboard::J;
    auto now=graphs::now()-day;
    FeedBook recurring;
    assert(recurring.take({now,Service,Failed,"example","Lab"}));
    assert(!recurring.take({now+1000,Service,Recovered,"example","Lab"}));
    assert(recurring.take({now+7200000,Service,Failed,"example","Lab"}));
    assert(recurring.rows.size()==2);
    assert(!recurring.take({now+7201000,Service,Recovered,"example","Lab"}));
    assert(recurring.rows.front().recovery==now+1000&&recurring.rows.back().recovery==now+7201000);
    assert(!recurring.take({now+7201500,Service,Recovered,"example","Lab"})&&recurring.rows.back().recovery==now+7201000);
    recurring.prefs.keep=1;
    auto msgId=recurring.rows.back().id;
    assert(!recurring.edit({{"op","later"},{"mins",1440},{"id",msgId}},now+7201600));
    assert(recurring.edit({{"op","later"},{"mins",60},{"id",msgId}},now+7201600));
    FeedBook f;
    assert(f.prefs.keepMessage(Service)&&!f.prefs.banner(Service,30));
    assert(!f.take({now,Service,Started,"a",""}));
    assert(!f.take({now,Guest,Stopped,"b","b"}));
    assert(!f.take({now,Flow,Completed,"queue",""}));
    assert(f.rows.empty());
    assert(f.take({now,Service,Failed,"a",""}));
    assert(!f.take({now,Service,Failed,"a",""}));
    assert(!f.take({now+1234,Service,Failed,"a",""}));
    assert(f.unread()==1&&f.rows.size()==1&&f.rows.back().event.count==2);
    auto id=f.rows.back().id;
    assert(f.edit({{"op","read"},{"id",id},{"on",true}},now+1500));
    assert(f.edit({{"op","pin"},{"id",id},{"on",true}},now+1500));
    assert(!f.take({now+2000,Service,Recovered,"a",""}));
    assert(f.rows.back().recovery==now+2000&&f.rows.back().event.at==now+1234);
    assert(!f.unread()&&f.rows.front().first==now);
    assert(f.take({now+2222,Service,Failed,"a",""}));
    assert(f.unread()==1&&f.rows.size()==1&&f.rows.back().event.count==3);
    assert(f.take({now+2222,Service,Failed,"a","Other"}));
    assert(f.edit({{"op","seen"},{"entries",{{std::to_string(id),now+1234}}}},now+2300)&&f.unread()==2);
    assert(f.edit({{"op","seen"},{"entries",{{std::to_string(id),now+2222}}}},now+2300)&&f.unread()==1);
    assert(!f.edit({{"op","later"},{"id",id},{"mins",31}},now+2300));
    for(auto mins:{30,120})assert(f.edit({{"op","later"},{"id",id},{"mins",mins}},now+2400));
    assert(f.edit({{"op","later"},{"id",id},{"mins",15}},now+2500));
    assert(f.unread()==1&&f.rows.size()==2);
    assert(f.edit({{"op","seen"}},now+3000)&&!f.unread());
    assert(!f.edit({{"op","pin"},{"id",-1},{"on",true}},now+3000));
    auto configMail=f.prefs.pack();
    configMail["routes"][Service]=Both;configMail["scheduled"]=true;
    assert(f.edit({{"op","settings"},{"prefs",configMail}},now+3100));
    configMail["end"]=configMail["start"];
    assert(!f.edit({{"op","settings"},{"prefs",configMail}},now+3150));
    assert(f.prefs.banner(Service,420)&&!f.prefs.banner(Service,419)&&!f.prefs.banner(Service,1320));
    assert(!f.prefs.banner(Service,0)&&f.prefs.banner(Service,1319));
    FeedBook next;
    auto saved=f.pack();saved["rows"].push_back(nullptr);saved["rows"].push_back(f.rows[0].pack());
    next.restore(saved,now+60000);
    assert(f.pack()==next.pack());
    next.trim(now+16*60000);assert(next.unread()==1&&next.pins()==1);
    auto when=now+3600000;
    for(int i=0;i<280;i++)next.take({when+i,Service,Failed,"Demo"+std::to_string(i),""});
    assert(next.rows.size()==maximumRows&&next.pins()==1&&next.pack().dump().size()<350000);
    next.trim(now+8*day);assert(next.rows.empty());
    assert(next.take({now,Update,Ready,"v-test",""}));
    assert(!next.take({now+3600000,Update,Ready,"v-test",""}));
    assert(next.edit({{"op","clear"}},now+3600000)&&!next.unread());
    assert(next.prefs.scheduled&&next.prefs.keep==7);
    configure(false);auto prev=sink;
    sink=ingest;
    J data=J::array({{{"id","WindowsDemo"},{"state",SERVICE_RUNNING},{"exit",0}}});
    observeServices("",data);data[0]["state"]=SERVICE_STOPPED;
    observeServices("",data);assert(feed.rows.empty());
    data[0]["exit"]=1067;observeServices("",data);
    assert(feed.unread()==1&&book.rows.empty());
    data[0]["state"]=SERVICE_RUNNING;observeServices("",data);
    assert(feed.rows.front().recovery>0&&feed.rows.front().event.target=="WindowsDemo");
    assert(!payload(false).contains("rows")&&payload(true).at("rows").size()==1);
    feed={};sink=prev;resetBaseline();
    std::cout<<"Inbox deduplication, quiet hours, retention, recovery, local clear and restart passed."<<std::endl;
}
