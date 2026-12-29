// Plan switching exercises synthetic identities only. Calling the native
// setter or reading a personal Windows plan is unnecessary in this fixture.
void powerPlanChecks(){
    using namespace desk::airpower;
    using dashboard::J;
    auto guid=[](DWORD n){GUID g{};g.Data1=n;return g;};
    desk::airpower::Catalog mock{{{guid(1),L"Example","custom"},{guid(2),L"Balanced","balanced"},{guid(3),L"Save","save"}},0};
    desk::airpower::Session simulation;
    unsigned changes{},prompts{};
    auto apply=[&](std::string op,int choice,bool yes=true,bool allowed=true,int external=-1){
        J j={{"op",op},{"index",choice},{"revision",simulation.revision}};
        return simulation.act(j,[&]{return mock;},[&](GUID g){
            if(!allowed)return false;
            for(size_t n=0;n<mock.rows.size();n++)if(IsEqualGUID(g,mock.rows[n].id)){
                ++changes;mock.selected=int(n);return true;
            }
            return false;
        },[&](auto& from,auto& to){
            assert(from!=to);++prompts;
            if(external>=0)mock.selected=external;
            return yes;
        });
    };
    assert(apply("read",0).at("selected")==0&&changes==0&&prompts==0);
    assert(apply("choose",0).at("code")=="changed"&&changes==0&&prompts==0);
    assert(apply("choose",1,false).at("code")=="cancelled"&&changes==0);
    assert(apply("choose",1,true,false).at("code")=="denied"&&!simulation.undoable());
    assert(apply("choose",1,true,true,2).at("code")=="changed"&&changes==0);
    auto ok=apply("choose",1);assert(ok.at("restore")=="Save"&&changes==1);
    assert(apply("choose",0).at("restore")=="Save"&&changes==2);
    auto back=apply("restore",0);assert(back.at("code")=="restored"&&changes==3&&mock.selected==2);
    assert(apply("restore",1).at("code")=="changed"&&changes==3);
    assert(apply("choose",0).at("restore")=="Save"&&changes==4);
    mock.selected=1;
    assert(apply("restore",0).at("code")=="changed"&&changes==4&&!simulation.undoable());
    mock.rows[0].name=L"Changed";
    assert(apply("choose",0).at("code")=="changed"&&changes==4);
    assert(apply("choose",5).at("code")=="changed"&&changes==4);
    mock={};
    assert(apply("read",0).at("rows").empty()&&changes==4);
    std::cout<<"Power plans: opt-in, expiry, external changes, denial and explicit restore passed."<<std::endl;
}