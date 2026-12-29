// Compiled into widget.exe only. No desktop overlay, hotkey, Shell modification
// or enumeration of personal windows. Exercise the real render path in a DIB.
// Separate native groups for the offline sample. A few rendered pieces cover
// every order, language, size and inbox count without a full PNG per state.
// No window lookup or user data. The four messages include one agent question.
dashboard::J demoBarParts(){
    dashboard::J parts=dashboard::J::array();
    const std::vector<islands::App> appsPreview={{nullptr,0,0,L'F'},{nullptr,0,0,L'T'},{nullptr,0,0,L'M'}};
    for(bool dark:{false,true})for(bool ru:{false,true})for(int size=0;size<=2;++size){
        appearance.choice=dark?Appearance::Dark:Appearance::Light;
        russian=ru;
        dashboard::J art={{"dark",dark},{"ru",ru},{"size",size}};
        auto part=[&](int group,int windowCount,const islands::View& v){
            // Select a layout with this group at x=0 and clip the other two.
            auto f=airrow::frame(size,group==airrow::Apps?0:group==airrow::Activity?4:2,windowCount);
            assert(f.left[group]==0);
            Capsules crop(144,f.width[group],false,f.h);
            assert(crop.bits);
            islands::draw(crop,f,v,appsPreview,airrow::None,airrow::None);
            auto png=dashboard::encodePng(crop.w,crop.h,static_cast<BYTE*>(crop.bits),262144);
            assert(png.starts_with("iVBOR"));
            return png;
        };
        auto modelValue=islands::values();
        art["apps"]=part(airrow::Apps,3,modelValue);
        art["home"]=part(airrow::Apps,0,modelValue);
        art["stats"]=part(airrow::Resources,0,modelValue);
        for(int unread=0;unread<=4;++unread){
            for(int stateCode=0;stateCode<3;++stateCode){
                bell::unread=unread;
                bell::waiting=stateCode==1;
                auto status=islands::values();
                if(stateCode==2){
                    status.task=tr(L"In progress",L"В работе");
                    status.percentDone=73;
                }
                assert(status.guests==1&&status.unread==unread&&status.waiting==(stateCode==1));
                art["mail"+std::to_string(unread)+"-"+std::to_string(stateCode)]=part(airrow::Activity,0,status);
            }
        }
        parts.push_back(std::move(art));
    }
    bell::unread=3;bell::waiting=1;
    return parts;
}

// Exercise the real read-only MCP projection, not a reconstruction of its
// on-disk input. In particular there is no top-level "at" on a projected row.
void testBarActivity(){
    using dashboard::J;
    auto now=graphs::now();
    J db={{"profiles",{{"a",{{"name","Example"},{"mask",11}}}}},{"rows",J::array()}};
    auto add=[&](int n,int value,long long stamp,long long later,long long expiry){
        db.at("rows").push_back({
            {"owner","a"},{"project","lab"},{"thread","task"},{"id",4900000000000LL+n},
            {"first",now-10000},{"at",stamp},{"cursor",n},{"expires",expiry},
            {"text","fixture"},{"title","Build "+std::to_string(n)},{"read",false},
            {"question",false},{"urgent",false},{"later",later},{"pin",false},{"progress",value}});
    };
    add(1,19,now-3000,0,now+60000);
    add(2,70,now-2000,0,now+35000);
    add(3,81,now-1000,now+20000,now+40000);
    add(4,100,now,0,now+100000);
    auto messages=desk::letterbox::projection(db,now);
    assert(messages.size()==4&&!messages[0].contains("at"));
    islands::ActivityIndex focusIndex;
    assert(focusIndex.refresh(messages,10,now)&&focusIndex.index==1);
    for(int i=1;i<=10000;++i)assert(!focusIndex.refresh(messages,10,now+i));
    assert(focusIndex.refresh(messages,10,now+20000)&&focusIndex.index==2);
    assert(focusIndex.refresh(messages,10,now+40000)&&focusIndex.index==0);
    assert(focusIndex.refresh(messages,10,now+60000)&&focusIndex.index==islands::ActivityIndex::none);
    assert(focusIndex.refresh(messages,10,now)&&focusIndex.index==1);
    auto broken=messages;
    broken[1].erase("e");
    assert(focusIndex.refresh(broken,11,now)&&focusIndex.index==0);
    auto& feed=desk::mail::feed;
    auto originalPrefs=feed.prefs;
    auto savedWaiting=bell::waiting;
    auto old=std::move(desk::letterbox::cached);
    feed.prefs.privateText=false;feed.prefs.routes[desk::mail::agents]=desk::mail::Feed;
    bell::waiting=0;
    desk::letterbox::cached=messages;++feed.revision;
    auto live=islands::values(),safe=islands::values(true);
    assert(live.task==L"Build 2"&&live.percentDone==70);
    assert(safe.task.find(L"Build")==wstring::npos&&safe.percentDone==70);
    feed.prefs.privateText=true;
    assert(islands::values().percentDone==-1&&islands::values().task.find(L"Build")==wstring::npos);
    feed.prefs.privateText=false;bell::waiting=2;
    assert(islands::values().percentDone==-1);
    bell::waiting=0;desk::letterbox::cached[0]["urgent"]=true;++feed.revision;
    assert(islands::values().important&&islands::values().percentDone==-1);
    desk::letterbox::cached[0]["read"]=true;desk::letterbox::cached[1]["progress"]=100;++feed.revision;
    assert(!islands::values().important&&islands::values().percentDone==19);
    feed.prefs.routes[desk::mail::agents]=desk::mail::Off;
    assert(islands::values().percentDone==-1);
    bell::waiting=savedWaiting;feed.prefs=originalPrefs;
    desk::letterbox::cached=std::move(old);++feed.revision;
    std::cerr<<"MCP projection: expiry, snooze, backwards clock, privacy, priority, progress, 10000 cache hits passed."<<std::endl;
}
int testIslands(){
    using namespace airrow;
    GraphicsSession graphics;Apartment apartment;
    testBarActivity();
    // Time and interruption are deterministic and never bind to Windows.
    airrow::Hover effect;
    effect.select(Mail,100,true);
    assert(effect.running&&effect.value[Mail]==0);
    effect.advance(135);auto partial=effect.value[Mail];
    assert(partial>0&&partial<1);
    effect.select(CPU,135,true);
    assert(effect.value[Mail]==partial&&effect.value[CPU]==0);
    effect.advance(180);
    assert(effect.value[Mail]<partial&&effect.value[CPU]>0&&effect.running);
    effect.advance(500);
    assert(effect.value[CPU]==1&&!effect.running);
    effect.select(None,501,false);
    assert(!effect.running&&effect.value[CPU]==0);
    for(int i=502;i<10502;++i){
        effect.select(i%9,i,true);
        float sum=0;
        for(auto v:effect.value){assert(v>=0.f&&v<=1.f);sum+=v;}
        assert(sum<=1.0001f);
    }
    effect.advance(20000);
    assert(!effect.running);
    int cases=0;
    for(int dp:{96,120,144,168,192})for(int size=0;size<=2;++size)
    for(int order=0;order<6;++order)for(int apps=0;apps<4;++apps)
    for(auto area:{RECT{0,0,1920,1040},RECT{-1536,-120,-72,720},RECT{110,-900,940,-50},RECT{50,20,670,500}}){
        auto f=fit(size,order,apps,MulDiv(area.right-area.left,96,dp)-17);
        if(!f.w)continue;
        assert(f.count<=apps&&f.size<=size);
        for(int group=0;group<3;++group){
            assert(f.hit(f.left[group],0)==None);
            assert(f.hit(f.left[group]+f.width[group]-1,f.h-1)==None);
        }
        for(int zone:{Home,Mail,CPU}){
            const int adjacent=f.groupStep(zone,1);
            assert(adjacent!=zone&&f.groupStep(adjacent,-1)==zone);
            assert(f.groupStep(f.groupStep(adjacent,1),1)==zone);
        }
        assert(f.hit(-1,15)==None&&f.hit(0,-1)==None&&f.hit(f.w,0)==None);
        auto cur=f.next(None,1),start=cur;
        std::set<int> hits;
        do{
            assert(cur>=0&&cur<8&&f.len[cur]>0&&hits.insert(cur).second);
            assert(f.hit(f.x[cur]+f.len[cur]/2,15)==cur);
            auto another=f.next(cur,1);assert(f.next(another,-1)==cur);
            cur=another;
        }while(cur!=start);
        assert(hits.size()==size_t(f.count)+5&&hits.count(Mail)&&hits.count(Guests));
        for(bool top:{false,true}){
            RECT r=placement(area,f,dp,top),tmp{};
            assert(IntersectRect(&tmp,&area,&r)&&EqualRect(&r,&tmp));
            for(bool preview:{true,false}){
                RECT pane=placeMail(r,area,dp,preview);
                assert(!IntersectRect(&tmp,&r,&pane)&&IntersectRect(&tmp,&area,&pane)&&EqualRect(&tmp,&pane));
                assert(top?pane.top>r.bottom:pane.bottom<r.top);
            }
            ++cases;
        }
    }
    assert(!fit(2,0,3,200).w);
    for(int i=0;i<6;++i)for(int a=0;a<3;++a)for(int b=0;b<3;++b)
        assert(orders[move(i,a,b)][b]==orders[i][a]&&move(move(i,a,b),b,a)==i);
    auto label=CreateWindowExW(0,L"STATIC",L"Test",WS_POPUP,-32000,-32000,100,60,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(label);
    islands::App item{};
    assert(!islands::identify(label,item,true));
    ShowWindow(label,SW_SHOWNOACTIVATE);
    assert(islands::identify(label,item,true)&&item.pid==GetCurrentProcessId()&&item.born);
    assert(!islands::identify(label,item)); // normal list omits own windows
    DestroyWindow(label);assert(!islands::activate(item));
    inventory={true,{{L"Ubuntu-24.04",true},{L"Debian",false},{L"docker-desktop",false}}};
    sample.cpu=31;sample.memory=66;bell::unread=3;bell::waiting=1;
    dashboard::J samples=dashboard::J::array();
    auto begin=GetTickCount64();
    for(bool dark:{false,true})for(bool ru:{false,true})for(bool showApps:{false,true})
    for(int size=0;size<3;++size)for(int i=0;i<6;++i){
        appearance.choice=dark?Appearance::Dark:Appearance::Light;
        islands::density=size;islands::order=i;
        russian=ru;islands::apps=showApps;
        auto piece=islands::preview();
        assert(piece.at("image").get<std::string>().starts_with("iVBOR"));
        assert(piece.at("apps")==showApps&&piece.at("targets").size()==5);
        assert(islands::preview(true).is_null());
        auto f=frame(size,i,showApps?3:0);
        assert(piece.at("height")==f.h&&piece.at("groups").size()==3);
        for(unsigned j=0;j<3;j++){
            auto g=f.order[j];
            assert(piece.at("groups").at(j)==dashboard::J::array({f.left[g],f.width[g]}));
        }
        int right=0;
        for(auto& hit:piece.at("targets")){
            auto left=hit[1].get<int>(),w=hit[2].get<int>();
            assert(left>=right&&w>0&&left+w<=f.w);
            const int expected=hit[0]=="home"?Home:hit[0]=="inbox"?Mail:hit[0]=="guests"?Guests:hit[0]=="cpu"?CPU:RAM;
            assert(left==f.x[expected]&&w==f.len[expected]);
            right=left+w;
        }
        piece["ru"]=ru;piece["dark"]=dark;
        samples.push_back(std::move(piece));
    }
    // Stable values cause no drawing. Each real edge renders exactly once.
    assert(islands::preview(true).is_null());
    for(int i=0;i<1000;++i)assert(islands::preview(true).is_null());
    sample.cpu=80;
    assert(!islands::preview(true).is_null()&&islands::preview(true).is_null());
    appearance.glass=!appearance.glass;
    assert(!islands::preview(true).is_null()&&islands::preview(true).is_null());
    appearance.glass=!appearance.glass;
    sample.cpu=31;
    sample.total=16ull<<30;sample.available=5500ull<<20;sample.vm=3ull<<30;
    sample.network=Traffic{420000,17600};
    prefs=Preferences{};prefs.mask=63;compact=false;widget=true;checked=true;
    islands::density=1;islands::order=0;islands::apps=true;
    dashboard::J tiles=dashboard::J::array();
    for(bool dark:{false,true}){
        appearance.choice=dark?Appearance::Dark:Appearance::Light;
        russian=dark;
        auto images=desk::tileImages(0);
        assert(images.at("segments").size()==6&&images.contains("bar"));
        tiles.push_back(std::move(images));
    }
    // The Windows strip and Airkeep bar share one settings page, but refresh
    // independently. The larger hover card belongs only on the Tiles page.
    auto mainSheet=[](bool diff=true){return desk::tileImages(0,desk::TileSheet::Taskbar,diff);};
    auto both=mainSheet(false);
    assert(both.contains("strip")&&both.contains("bar")&&!both.contains("card")&&!both.contains("patch"));
    assert(mainSheet().is_null());
    for(int i=0;i<200;++i)assert(mainSheet().is_null());
    auto initialRate=sample.network;
    sample.network=Traffic{9900000,332323};
    auto stripUpdate=mainSheet();
    assert(stripUpdate.value("patch",false)&&stripUpdate.contains("strip")&&!stripUpdate.contains("bar"));
    islands::order=1;
    auto floating=mainSheet();
    assert(floating.value("patch",false)&&floating.contains("bar")&&!floating.contains("strip"));
    assert(mainSheet().is_null());
    auto tilesOnly=desk::tileImages(0,desk::TileSheet::Tiles);
    assert(tilesOnly.contains("strip")&&!tilesOnly.contains("bar"));
    sample.network=initialRate;islands::order=0;
    auto parts=demoBarParts();
    auto base=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int i=0;i<100;++i){
        auto f=airrow::frame(i%3,i%6,3);
        Capsules art(96,f.w,false,f.h);
        islands::draw(art,f,islands::values(),{},i%8,i%8);
    }
    auto count=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    assert(count<=base+1);
    assert(!islands::window&&!islands::enabled&&!islands::registered);
    std::cout<<dashboard::J{{"cases",cases},{"pieces",std::move(parts)},{"samples",std::move(samples)},{"tiles",std::move(tiles)},{"elapsed",GetTickCount64()-begin},
         {"objects",base},{"after",count}}.dump()<<std::endl;
    return 0;
}

// Only draw our own layered window entirely outside the virtual desktop.
// A second process observes it across a normal and abrupt fixture exit.
int barLifecycle(){
    GraphicsSession graphics;Apartment apartment;
    using namespace airrow;
    std::string action;
    auto state=[]{
        RECT work{};assert(SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0));
        auto bar=FindWindowW(L"Shell_TrayWnd",nullptr);
        return dashboard::J{{"area",{work.left,work.top,work.right,work.bottom}},{"tray",uintptr_t(bar)},{"visible",bool(IsWindowVisible(bar))}};
    };
    auto start=state();
    while(std::getline(std::cin,action)){
        auto j=dashboard::J::parse(action);auto cmd=j.at("op").get<std::string>();
        if(cmd=="interrupt")ExitProcess(52);
        if(cmd=="show"){
            RECT fake{-29400,-29100,-27200,-28000};
            assert(!MonitorFromRect(&fake,MONITOR_DEFAULTTONULL));
            islands::apps=false;islands::enabled=true;
            if(!islands::window)assert(islands::create());
            islands::windows={{nullptr,0,0,L'A'},{nullptr,0,0,L'B'}};
            auto h=islands::window;
            for(int i=0;i<20;++i){
                dpi=96+24*(i%5);islands::upper=(i%2)==0;islands::density=i%3;
                islands::order=i%6;
                islands::displayRow(fake,true);
                assert(IsWindowVisible(h)&&!MonitorFromWindow(h,MONITOR_DEFAULTTONULL)&&GetForegroundWindow()!=h);
                auto& f=islands::geometry;
                SendMessageW(h,WM_MOUSEMOVE,0,MAKELPARAM(MulDiv(f.x[airrow::Mail]+8,dpi,96),MulDiv(10,dpi,96)));
                assert(islands::hover==airrow::Mail);
                SendMessageW(h,WM_MOUSELEAVE,0,0);
                assert(islands::hover==airrow::None);
                SendMessageW(h,WM_KEYDOWN,VK_RIGHT,0);
                assert(islands::cursor!=airrow::None);
                SendMessageW(h,WM_KEYDOWN,VK_HOME,0);
                assert(islands::cursor==f.next(None,1));
                SendMessageW(h,WM_KEYDOWN,VK_END,0);
                assert(islands::cursor==f.next(None,-1));
                SendMessageW(h,WM_KEYDOWN,VK_ESCAPE,0);
                assert(!islands::usingKeys);
                const auto point=MAKELPARAM(MulDiv(f.x[CPU]+12,dpi,96),MulDiv(f.h/2,dpi,96));
                auto& renderer=islands::paint;
                auto basePixels=renderer.base->bits;
                appearance.motion=true;
                SendMessageW(h,WM_MOUSEMOVE,0,point);
                assert(islands::hover==CPU&&renderer.scheduled);
                renderer.paint(renderer.glow.since+49);
                assert(renderer.glow.value[CPU]>0&&renderer.glow.value[CPU]<1);
                renderer.paint(renderer.glow.since+airrow::Hover::duration+1);
                assert(!renderer.scheduled&&renderer.base->bits==basePixels);
                appearance.motion=false;
                SendMessageW(h,WM_MOUSELEAVE,0,0);
                assert(!renderer.scheduled&&renderer.glow.value[CPU]==0);
                SendMessageW(h,WM_MOUSEMOVE,0,point);
                assert(!renderer.scheduled&&renderer.glow.value[CPU]==1);
                appearance.motion=true;
                SendMessageW(h,WM_MOUSELEAVE,0,0);
                assert(renderer.scheduled);
                if(i==5){
                    islands::displayRow({-29200,-29000,-29100,-28900},true);
                    assert(!IsWindowVisible(h)&&islands::stale&&!renderer.scheduled&&!renderer.base&&!renderer.overlay);
                }
            }
            assert(start==state());
        }
        if(cmd=="close")islands::shutdown();
        auto reply=state();
        reply["id"]=uintptr_t(islands::window);
        reply["live"]=IsWindow(reinterpret_cast<HWND>(j.value("check",uintptr_t{})))!=FALSE;
        reply["shown"]=!!IsWindowVisible(islands::window);
        std::cout<<reply.dump()<<std::endl;
    }
    islands::shutdown();return 0;
}

// Paint only synthetic values offscreen. Return encoded artwork for visual QA.
// No system inventory, notification data or user's windows enter the fixture.
int testBarGallery(){
    GraphicsSession graphics;Apartment apartment;
    dashboard::J art=dashboard::J::object();
    inventory={true,{{L"Demo-A",true},{L"Demo-B",false},{L"Demo-C",true}}};
    sample.cpu=31;sample.memory=66;checked=true;
    auto encode=[](Capsules& item,bool solid){
        auto pixels=static_cast<BYTE*>(item.bits);assert(pixels);
        GdiFlush();
        if(solid)for(int j=3;j<item.w*item.h*4;j+=4)pixels[j]=255;
        const auto png=dashboard::encodePng(item.w,item.h,pixels,262144);
        assert(png.starts_with("iVBOR"));
        return png;
    };
    const std::vector<islands::App> icons={{nullptr,0,0,L'A'},{nullptr,0,0,L'B'},{nullptr,0,0,L'C'}};
    for(bool dark:{false,true})for(bool ru:{false,true}){
        appearance.choice=dark?Appearance::Dark:Appearance::Light;
        russian=ru;
        const std::string prefix=std::string(ru?"ru":"en")+(dark?"-dark":"-light");
        for(int mode=0;mode<3;++mode){
            auto f=airrow::frame(mode,0,3);
            islands::View v{};
            v.cpu=100;v.ram=100;v.guests=12;v.waiting=5;v.unread=101;
            v.task=ru?L"Вопросы · 5":L"Questions · 5";v.activeZone=2;
            for(int stage=0;stage<3;++stage){
                if(stage==1){
                    v.waiting=0;v.percentDone=79;v.guests=-1;v.cpu=-1;v.ram=87;v.unread=0;
                    v.task=ru?L"Тестирование интерфейса":L"Checking the interface";
                }
                if(stage==2){v.guests=0;v.percentDone=-1;v.cpu=4;v.ram=19;v.task=ru?L"Всё спокойно":L"All clear";}
                Capsules buffer(144,f.w,false,f.h,false);
                islands::draw(buffer,f,v,icons,airrow::None,stage==2?airrow::Mail:airrow::None);
                art[prefix+"-"+std::to_string(mode)+"-"+std::to_string(stage)]=encode(buffer,false);
            }
        }
        for(int scale:{96,120,144,168,192}){
            const int boxWidth=scale==96?350:540,boxHeight=214;
            Capsules buffer(scale,boxWidth,false,boxHeight,false);assert(buffer.bits);
            RECT rect{0,0,buffer.w,buffer.h};
            SetDCBrushColor(buffer.dc,appearance.base());
            FillRect(buffer.dc,&rect,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            desk::drawOpening({buffer.dc,scale},buffer.w,buffer.h,ru,scale!=96);
            art[prefix+"-opening-"+std::to_string(scale)]=encode(buffer,true);
        }
    }
    std::cout<<art.dump()<<std::endl;
    return 0;
}
