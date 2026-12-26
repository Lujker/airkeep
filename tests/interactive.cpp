// Real, private WebView2 with a loopback-only server. No installed Pulse state.
#define PULSE_WEB_FIXTURE
#include "../src/interactive.cpp"
#include <cassert>
#include <iostream>
#include <future>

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
    if(argc==2&&std::string(argv[1])=="--restart-fixture"){
        assert(run(L"/retire",{{"read","#ready"}},22000).value==43);
        assert(testClaimed==1&&testRetired==1);
        assert(testBrowser.process&&WaitForSingleObject(testBrowser.process,15000)==WAIT_OBJECT_0);return 0;
    }
    auto r=run(L"/dynamic",{{"open"},{"wait","#dynamic"},{"read","#dynamic"}},25000);
    assert(r.ok&&r.value==41);
    r=run(L"/form",{{"fill","#search","fixture"},{"click","#searchNow"},{"wait","#complete"},{"rows","#result"}},10000,true);
    assert(r.ok&&r.value==2);
    assert(!run(L"/form",{{"click","#searchNow"}}).ok);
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
