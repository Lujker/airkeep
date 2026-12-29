// Real, private WebView2 with a loopback-only server. No installed Pulse state.
#define PULSE_WEB_FIXTURE
#include "../src/interactive.cpp"
#include <cassert>
#include <iostream>
#include <future>
#include "air-session-cost.cpp"

namespace {
using namespace pulse::interactive;
static void exerciseGuide(const std::wstring& base){
    auto owner=CreateWindowExW(0,L"STATIC",L"Guide test host",WS_POPUP|WS_CLIPCHILDREN,
        0,0,1240,880,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(owner);
    for(auto count:{0,1,2,3}){
        Request req;
        req.target=base+(count==3?L"/study":count==2?L"/elsewhere":L"/design");
        req.write=count==0;req.ru=count!=0;
        req.host=std::make_shared<BrowserHost>();
        auto state=std::make_shared<WebGuide>();
        state->slot={20,160,675,786};state->light=count==0;
        const auto deadline=GetTickCount64()+17000;
        auto work=std::async(std::launch::async,[&]{return guideBrowser(req,state,[&]{return GetTickCount64()<deadline;});});
        const auto tick=[&]{
            MSG msg;
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
            assert(GetTickCount64()<deadline+3000);
            if(req.host->requested)req.host->parent=owner;
            Sleep(8);
            return work.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready;
        };
        auto event=[&](const char* name){
            while(tick()){
                std::lock_guard lock(state->guard);
                if(state->updates.empty())continue;
                auto result=state->updates.front();state->updates.erase(state->updates.begin());
                std::cout<<"Expected "<<name<<", got "<<result.code<<std::endl;
                assert(result.code==name);
                return result;
            }
            std::cerr<<"Early end "<<work.get().code<<std::endl;
            assert(false);return Update{};
        };
        if(count==2){
            while(tick()){}
            assert(work.get().code=="origin");continue;
        }
        event("picking");
        auto dock=FindWindowExW(owner,nullptr,L"PulseScopedBrowser",nullptr);
        assert(dock&&GetParent(dock)==owner);
        auto cover=FindWindowExW(dock,nullptr,L"AirkeepPageSelector",nullptr);
        assert(cover&&GetParent(cover)==dock);
        auto shown=[&]{return (GetWindowLongW(cover,GWL_STYLE)&WS_VISIBLE)!=0;};
        assert(shown()&&(GetWindowLongW(cover,GWL_EXSTYLE)&WS_EX_LAYERED));
        auto mark=[&](int row,const char* want="picked"){
            RECT rc{};assert(GetClientRect(cover,&rc));
            int x=rc.right/4,y=(row*12+6)*rc.bottom/100;
            POINT hit{x,y};MapWindowPoints(cover,dock,&hit,1);
            assert(ChildWindowFromPointEx(dock,hit,CWP_SKIPINVISIBLE|CWP_SKIPTRANSPARENT)==cover);
            PostMessageW(cover,WM_MOUSEMOVE,0,MAKELPARAM(x,y));
            PostMessageW(cover,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
            PostMessageW(cover,WM_LBUTTONUP,0,MAKELPARAM(x,y));
            return event(want).target;
        };
        auto survey=[&]{
            {std::lock_guard lock(state->guard);state->next=Checklist{772,{},GuideQuery::Survey};}
            return event("survey");
        };
        auto inventory=survey();
        assert(inventory.status=="ok"&&inventory.revision==772&&inventory.pageEpoch==state->epoch&&!inventory.survey.empty());
        if(count==3){
            assert(inventory.survey.size()==1&&inventory.survey.front().beyond&&inventory.startRoute=="/study");
            state->journey=true;
            auto nextSection=[&](Update& snapshot,std::string route,std::string caption){
                auto c=snapshot.survey.front();
                assert(c.kind=="link"&&c.route==route&&c.hint==caption);
                const auto prior=snapshot.pageEpoch;
                auto move=[&](unsigned epoch,std::string label){
                    Action action{"navigate",c.selector,"",0,0,c.route,label};
                    {std::lock_guard lock(state->guard);state->next=Checklist{778,{action},GuideQuery::Visit,epoch,[]{return true;}};}
                    return event("visited");
                };
                assert(move(prior-1,caption).status=="blocked"&&state->epoch==prior);
                assert(move(prior,"Other").status=="blocked"&&state->epoch==prior);
                snapshot=move(prior,caption);
                assert(snapshot.status=="ok"&&snapshot.pageEpoch!=prior&&snapshot.pageEpoch==state->epoch);
                assert(move(prior,caption).status=="blocked");
            };
            nextSection(inventory,"/orders","Orders");
            assert(inventory.survey.size()==4);
            nextSection(inventory,"/history","History");
            assert(inventory.survey.size()==1&&inventory.survey.front().hint=="Total");
            state->finish=true;while(tick()){}
            assert(work.get().ok);continue;
        }
        const auto btn=mark(0);
        bool hasButton=false;
        for(auto& c:inventory.survey){
            assert(c.selector.find("password")==std::string::npos&&c.kind!="file");
            if(c.kind=="button"&&c.selector==btn.selector)hasButton=true;
        }
        assert(hasButton);
        assert(btn.kind=="button"&&btn.stability=="stable"&&btn.hint=="download-view"&&btn.selector.find("data-testid")!=std::string::npos);
        const auto field=mark(1);
        assert(field.kind=="input"&&field.selector.find("omit")==std::string::npos);
        mark(2,"protected");mark(3,"protected");
        auto toggle=mark(4);assert(toggle.kind=="check");
        auto number=mark(5);assert(number.kind=="number"&&number.selector.find("2149")==std::string::npos);
        auto cell=mark(6);assert(cell.kind=="cell"&&!cell.column.empty()&&!cell.table.empty());
        auto picker=mark(7);assert(picker.kind=="select");
        auto check=[&](unsigned n, std::vector<Action> a,std::vector<std::string> expected){
            {std::lock_guard lock(state->guard);state->next=Checklist{n,std::move(a)};}
            auto update=event("checked");
            assert(update.revision==n);
            if(update.results!=expected)std::cerr<<"Statuses "<<J(update.results)<<std::endl;
            assert(update.results==expected);
        };
        check(1,{{"click",btn.selector},{"fill",field.selector,"do-not-enter"},{"check",toggle.selector},
            {"select",picker.selector,"Two"},{"read",number.selector},{"sum",cell.column},{"rows",cell.table},
            {"wait","#absent"},{"wait",".many"},{"fill","#password","x"},{"assist"},{"click","#occluded"}},
            {"ready","ready","ready","ready","ready","ready","ready","missing","ambiguous","protected","manual","covered"});
        auto requestHelp=[&](GuideQuery mode,const std::string& selector,const std::string& status){
            const auto cmd=mode==GuideQuery::Options?"options":"located";
            {std::lock_guard lock(state->guard);state->next=Checklist{13,{{"wait",selector}},mode};}
            auto update=event(cmd);
            assert(update.revision==13&&update.status==status);
            return update.options;
        };
        requestHelp(GuideQuery::Locate,btn.selector,"ready");
        requestHelp(GuideQuery::Locate,".many","ambiguous");
        requestHelp(GuideQuery::Locate,"#password","protected");
        requestHelp(GuideQuery::Locate,"#occluded","covered");
        auto labels=requestHelp(GuideQuery::Options,picker.selector,req.write?"ready":"blocked");
        if(req.write)assert((labels==std::vector<std::string>{"One","Two"}));
        else assert(labels.empty());
        check(2,{{"wait","#unchanged"},{"wait","#effect"},{"wait","#mouseEvent"}},{"ready","missing","missing"});
        {std::lock_guard lock(state->guard);state->slot={0,65,338,622};}
        for(;;){
            assert(tick());
            RECT rc{};GetClientRect(cover,&rc);
            if(rc.right==338)break;
        }
        assert(mark(0).selector==btn.selector);
        if(!req.write){
            PostMessageW(dock,WM_COMMAND,1,0);
            for(int i=0;i<5;i++)assert(tick());
            assert(shown());
            req.host->cancelled=true;
        }else{
            PostMessageW(dock,WM_COMMAND,1,0);event("manual");assert(!shown());
            assert(state->epoch!=inventory.pageEpoch&&survey().status=="blocked");
            PostMessageW(dock,WM_COMMAND,1,0);event("picking");assert(shown());
            PostMessageW(dock,WM_COMMAND,2,0);
        }
        while(tick()){}
        auto result=work.get();
        assert(result.code==(req.write?"finished":"cancelled"));
        assert(!FindWindowExW(owner,nullptr,L"PulseScopedBrowser",nullptr));
    }
    DestroyWindow(owner);
    std::cout<<"Guide: picker, protected fields, probes without effects, private host, narrow resize, manual gate and discard passed."<<std::endl;
}
}

int main(int argc,char** argv){
    using namespace pulse::interactive;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    wchar_t buffer[8]{};
    auto size=GetEnvironmentVariableW(L"PULSE_VIEW_PORT",buffer,8);
    assert(size>0&&size<8);
    auto port=_wtoi(buffer);assert(port>1024&&port<65536);
    auto base=L"http://127.0.0.1:"+std::to_wstring(port);
    Request request;
    int sessions=0;bool cancel=false,refuse=false,chooseFile=false;
    promptFixture=[&](const std::string& op,const Web& session){
        if(refuse)return false;
        if(op=="snapshot"||(op=="file"&&!chooseFile))return true;
        if(op=="file"){
            auto deadline=GetTickCount64()+3000;
            auto reply=script(session,{"click","#mockFile"},[&]{return GetTickCount64()<deadline;});
            return reply&&reply->is_array()&&reply->at(0)==1;
        }
        assert(op=="assist");++sessions;
        // Simulate a human pressing the local demo sign-in button while the
        // step is paused. The next page is reachable only in the same session.
        auto until=GetTickCount64()+3000;
        auto reply=script(session,{"click","#signIn"},[&]{return GetTickCount64()<until;});
        return reply&&reply->is_array()&&reply->at(0)==1;
    };
    auto run=[&](const std::wstring& path,std::vector<Action> actions,int limit=10000,bool write=false){
        request.target=base+path;request.actions=actions;request.write=write;
        auto start=GetTickCount64();
        auto response=browser(request,[&]{return !cancel&&GetTickCount64()-start<ULONGLONG(limit);},
            [&](int i,const std::string& op){if(path==L"/cancel")cancel=true;std::cout<<" "<<i<<"."<<op<<std::flush;});
        std::cout<<" -> "<<response.code<<" "<<response.value<<" ("<<GetTickCount64()-start<<"ms)"<<std::endl;
        return response;
    };
    if(argc==2&&std::string(argv[1])=="--retire-grace"){
        assert(run(L"/retire",{{"read","#ready","",0,26}},45000).value==43);
        assert(testClaimed==1&&testRetired==1);
        assert(testBrowser.process&&WaitForSingleObject(testBrowser.process,45000)==WAIT_OBJECT_0);return 0;
    }
    if(argc==2&&std::string(argv[1])=="--restart-fixture"){
        assert(run(L"/retire",{{"read","#ready"}},22000).value==43);
        assert(testClaimed==1&&testRetired==1);
        assert(testBrowser.process&&WaitForSingleObject(testBrowser.process,15000)==WAIT_OBJECT_0);return 0;
    }
    if(argc==2&&std::string(argv[1])=="--sessions")return sessionCost(base,100);
    if(argc==2&&std::string(argv[1])=="--active-cost")return sessionCost(base,1);
    exerciseGuide(base);
    if(argc==2&&std::string(argv[1])=="--guide"){
        assert(testClaimed==4&&testClaimed==testRetired);return 0;
    }
    Action orders{"navigate","#orders","",0,0,"/orders","Orders"},history{"navigate","#history","",0,0,"/history","History"};
    assert(run(L"/study",{orders,history,{"read","#total"}},12000,true).value==87);
    assert(!run(L"/study",{orders}).ok);
    orders.route="/forbidden";
    assert(!run(L"/study",{orders},9000,true).ok);
    assert(!run(L"/study-block",{{"navigate","a","",0,0,"/redirect","History"}},9000,true).ok);
    {
        Request test{base+L"/repair"};
        auto audit=[&](std::string verb,std::string selector,std::string caption){
            Action c{verb,selector};c.match=caption;test.actions.push_back(c);
        };
        audit("read","#oldTotal","Open Orders");
        audit("read","#unrelated","Unrelated");
        audit("read","#renamedTotal","Open orders");
        audit("checked","#previous","Send");
        audit("fill","#oldEntry","Search");
        auto limit=GetTickCount64()+15000;
        auto time=[&]{return GetTickCount64()<limit;};
        auto plan=auditSite(test,time);
        assert(plan.code=="ok"&&plan.steps.size()==5&&plan.steps[0].status=="suggest"&&plan.steps[0].caption=="Open orders");
        assert(plan.steps[1].status=="missing"&&plan.steps[2].status=="ready"&&plan.steps[3].status=="suggest"&&plan.steps[4].status=="suggest");
        auto old=test.actions[0];old.selector=plan.steps[0].selector;old.match=plan.steps[0].caption;old.repaired=true;
        assert(run(L"/repair",{old}).value==16);
        old.match="Total";
        assert(!run(L"/repair",{old}).ok);
        for(auto pair:{std::pair{"Refresh","suggest"},{"Update","ambiguous"},{"Missing","missing"},{"Send","missing"},{"Fetch","protected"}}){
            test.actions.clear();
            audit("click",std::string(pair.first)=="Fetch"?"#stale":"#unused",pair.first);
            auto checked=auditSite(test,time);
            assert(checked.code=="ok"&&checked.steps[0].status==pair.second);
        }
        test.actions.clear();audit("read","#renamedTotal","");
        test.actions.back().repairHint="My custom label";
        audit("read","#old","");
        test.actions.back().repairHint="Open orders";
        auto legacyReport=auditSite(test,time);
        assert(legacyReport.code=="ok"&&legacyReport.steps[0].status=="ready"&&legacyReport.steps[1].status=="suggest");
        test.actions.clear();audit("fill","#unused","Protected");
        assert(auditSite(test,time).steps[0].status=="missing");
        assert(auditSite(test,[]{return false;}).code!="ok");
        test.target=base+L"/study";test.actions={{"navigate","#orders","",0,0,"/orders","Orders"}};
        audit("read","#old","Total");
        assert(auditSite(test,time).steps[1].status=="suggest");
        std::cout<<"Rebinding audit: missing, ambiguous, protected, role change, label guard, same-site path and cancellation passed"<<std::endl;
    }
    {
        auto observeStep=[](std::string verb,std::string selector,std::string condition,unsigned seconds=2){
            Action next{verb,selector};next.condition=condition;next.waitSeconds=seconds;return next;
        };
        Action press{"click","#refresh"},changed=observeStep("read","#result","changed");
        auto other=changed;other.selector="#missing";
        assert(run(L"/wait-instant",{press,changed},6000,true).value==12);
        assert(run(L"/wait-later",{press,observeStep("checked","#agree","on"),observeStep("read","#result","positive")},7000,true).value==42);
        assert(run(L"/wait-parts",{observeStep("checked","#mixed","on"),observeStep("sum",".price","positive")}).value==10);
        assert(run(L"/wait-group",{observeStep("read","#amount","positive")}).value==12);
        std::cout<<"Waited for a settled checkbox, column data and the end of a busy region"<<std::endl;
        assert(run(L"/wait-stuck",{press,changed},6000,true).code=="waitChange");
        assert(run(L"/wait-absent",{press,other},6000,true).code=="waitBaseline");
        assert(run(L"/wait-move",{press,changed},6000,true).code=="waitTarget");
        assert(run(L"/wait-stop",{press,observeStep("read","#result","positive",10)},1300,true).code=="cancelled");
        assert(run(L"/dynamic",{observeStep("wait","#dynamic","ready"),observeStep("read","#dynamic","positive")}).value==41);
        assert(run(L"/choices",{observeStep("checked","#agree","off")}).ok);
        assert(run(L"/choices",{observeStep("checked","#agree","on",1)}).code=="waitChecked");
        assert(run(L"/choices",{observeStep("read","#flips","positive",1)}).code=="waitPositive");
        assert(run(L"/choices",{observeStep("wait","#none","ready",1)}).code=="waitReady");
        assert(!run(L"/wait-absent",{press,observeStep("click","#refresh","changed")},4000,true).ok);
        press.match="Changed target";
        assert(!run(L"/wait-absent",{press},4000,true).ok);
        std::cout<<"Observation before a command, delayed DOM, changed source, no repeats, timeout reasons and cancellation passed"<<std::endl;
    }
    auto r=run(L"/dynamic",{{"open"},{"wait","#dynamic"},{"read","#dynamic"}},25000);
    assert(r.ok&&r.value==41);
    r=run(L"/form",{{"fill","#search","fixture"},{"click","#searchNow"},{"wait","#complete"},{"rows","#result"}},10000,true);
    assert(r.ok&&r.value==2);
    assert(!run(L"/form",{{"click","#searchNow"}}).ok);
    assert(run(L"/choices",{{"check","#agree"},{"check","#agree"},{"read","#flips"}},10000,true).value==1);
    assert(run(L"/choices",{{"check","#agree"},{"checked","#agree"}},10000,true).value==1);
    assert(run(L"/choices",{{"check","#agree"},{"uncheck","#agree"},{"uncheck","#agree"},{"read","#flips"}},10000,true).value==2);
    assert(run(L"/choices",{{"checked","#agree"}}).ok);
    assert(!run(L"/choices",{{"check","#agree"}}).ok);
    const auto timedStart=GetTickCount64();
    assert(run(L"/choices",{{"select","#sort","Последние"},{"read","#report","",0,1}},10000,true).value==1);
    assert(GetTickCount64()-timedStart>=1000);
    assert(!run(L"/choices",{{"read","#report","",0,61}}).ok);
    assert(!run(L"/choices",{{"read","#report","",0,60}},2100).ok);
    assert(run(L"/choices",{{"select","#sort","Same"}},10000,true).code=="ambiguous");
    assert(run(L"/covered",{{"click","#submit"}},1900,true).code=="timeout");
    assert(run(L"/temporarily-covered",{{"click","#apply"},{"read","#count"}},10000,true).value==1);
    const char* counts="#report tbody td:nth-child(2)";
    assert(run(L"/table",{{"rows","#report"}}).value==3);
    assert(run(L"/table",{{"sum",counts}}).value==22);
    assert(run(L"/table",{{"minimum",counts}}).value==-4);
    assert(run(L"/table",{{"maximum",counts}}).value==16);
    assert(run(L"/table",{{"sum","#report tbody td"}}).code=="ambiguous");
    assert(run(L"/table",{{"sum","#overflow td"}}).code=="protected");
    assert(run(L"/table",{{"maximum","#private td"}}).code=="protected");
    assert(!run(L"/form",{{"fill","#protected","x"}},10000,true).ok);
    assert(!run(L"/form",{{"read","#protected"}}).ok);
    assert(run(L"/form",{{"click","button"}},10000,true).code=="ambiguous");
    assert(run(L"/form",{{"wait","#missing"}},2300).code=="timeout");
    assert(run(L"/cancel",{{"wait","#missing"}}).code=="cancelled");cancel=false;
    assert(run(L"/elsewhere",{{"wait","#ok"}}).code=="origin");
    assert(run(L"/same",{{"read","#dynamic"}}).value==41);
    assert(run(L"/reads",{{"read","#denied"}}).value==44);
    assert(run(L"/assets",{{"read","#denied"}}).value==45);
    assert(run(L"/write",{{"click","#send"},{"read","#stored"}},10000,true).value==46);
    assert(run(L"/dynamic",{{"wait","#dynamic"},{"snapshot"}}).ok);
    assert(run(L"/form",{{"snapshot"}}).code=="protected");
    assert(run(L"/form",{{"file","#search"}},10000,true).code=="protected");
    assert(run(L"/choose",{{"file","#selected"}},10000,true).code=="file");
    chooseFile=true;
    assert(run(L"/choose",{{"file","#selected"},{"read","#count"}},10000,true).value==1);
    refuse=true;assert(run(L"/login",{{"assist"}},10000,true).code=="cancelled");refuse=false;
    assert(run(L"/login",{{"assist"},{"wait","#ready"},{"read","#ready"}},10000,true).value==42&&sessions==1);
    // Previous session set a cookie and local storage. Neither may be visible.
    assert(run(L"/check",{{"read","#ready"}}).value==43);
    // Real cross-thread hosting. The parent stays hidden on the test PC.
    promptFixture={};
    auto parent=CreateWindowExW(0,L"STATIC",L"Private test host",WS_POPUP|WS_CLIPCHILDREN,
        0,0,500,940,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(parent);
    for(int test=0;test<2;test++){
        testLayoutWidth=0;
        request.host=std::make_shared<BrowserHost>();request.ru=test==0;
        auto work=std::async(std::launch::async,[&]{return run(L"/login",{{"assist"}},15000,true);});
        auto started=GetTickCount64();
        const int split=MulDiv(690,int(GetDpiForWindow(parent)),96);
        const std::array widths={492,1732,split-1,split,split+1,492,split,517,890,492,1732};
        size_t checked=0;bool responded=false;
        while(work.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready){
            MSG m;
            while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
            assert(GetTickCount64()-started<18000);
            if(request.host->requested)request.host->parent=parent;
            auto dock=FindWindowExW(parent,nullptr,L"PulseScopedBrowser",nullptr);
            if(dock&&!responded&&(GetWindowLongW(dock,GWL_STYLE)&WS_VISIBLE)){
                assert(GetParent(dock)==parent&&(GetWindowLongW(dock,GWL_STYLE)&WS_CHILD));
                // The worker owns the dialog. Window size alone can be new
                // before its WM_SIZE handler has placed the child controls.
                if(testLayoutWidth.load()!=widths.at(checked)){Sleep(5);continue;}
                RECT rect{},primary{},secondary{},label{},dockArea{};
                auto site=FindWindowExW(dock,nullptr,L"STATIC",nullptr);
                auto text=FindWindowExW(dock,site,L"STATIC",nullptr);
                assert(text&&GetClientRect(dock,&rect)&&GetWindowRect(text,&label)&&
                    GetWindowRect(GetDlgItem(dock,1),&primary)&&GetWindowRect(GetDlgItem(dock,2),&secondary));
                assert(GetWindowRect(dock,&dockArea)&&rect.right==widths.at(checked));
                assert(secondary.right<=primary.left&&primary.right<=dockArea.right&&
                    label.left>=dockArea.left&&secondary.left>=dockArea.left&&label.right>label.left+200);
                if(rect.right<split)assert(label.bottom<=primary.top&&label.bottom<=secondary.top);
                else assert(label.right<=secondary.left);
                if(++checked<widths.size()){
                    assert(SetWindowPos(parent,nullptr,0,0,widths.at(checked)+8,980,SWP_NOZORDER|SWP_NOACTIVATE));
                }else{
                    responded=true;
                    PostMessageW(dock,test?WM_CLOSE:WM_COMMAND,1,0);
                }
            }
            Sleep(8);
        }
        auto response=work.get();
        assert(checked==widths.size()&&responded&&!FindWindowExW(parent,nullptr,L"PulseScopedBrowser",nullptr));
        std::cout<<"Validated "<<checked<<" prompt widths on the owning STA"<<std::endl;
        assert(test?response.code=="cancelled":response.ok);
        SetWindowPos(parent,nullptr,0,0,500,940,SWP_NOZORDER|SWP_NOACTIVATE);
    }
    DestroyWindow(parent);
    assert(testClaimed>=20&&testRetired==testClaimed);
    assert(testBrowser.process&&WaitForSingleObject(testBrowser.process,15000)==WAIT_OBJECT_0);
    std::cout<<"Web automation fixture passed. Retired "<<testRetired<<" profiles."<<std::endl;
}
