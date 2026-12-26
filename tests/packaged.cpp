// Included from the widget fixture. The installed monitor never runs here.
// Drive Surface::attach on a hidden, inert parent whose message procedure
// cannot dispatch a command. Compare embedded resources to the shipping EXE.
int packagedDashboard(){
    using namespace Microsoft::WRL;
    using dashboard::J;
    Apartment apartment;
    auto module=LoadLibraryExW(L"build\\WslPulse.exe",nullptr,LOAD_LIBRARY_AS_IMAGE_RESOURCE|LOAD_LIBRARY_AS_DATAFILE);
    assert(module);
    auto resource=[](HMODULE object,int id){
        auto handle=FindResourceW(object,MAKEINTRESOURCEW(id),RT_RCDATA);
        assert(handle);
        auto size=SizeofResource(object,handle);
        auto data=LockResource(LoadResource(object,handle));
        assert(size&&data);
        return std::string(static_cast<const char*>(data),size);
    };
    for(int id=101;id<=111;id++)assert(resource(module,id)==resource(GetModuleHandleW(nullptr),id));
    FreeLibrary(module);
    std::cout<<"The monitor and test host have identical resources."<<std::endl;

    auto pump=[](auto ready){
        const auto until=GetTickCount64()+20000;
        while(!ready()){
            MSG m;
            while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
                TranslateMessage(&m);DispatchMessageW(&m);
            }
            if(GetTickCount64()>until)return false;
            MsgWaitForMultipleObjectsEx(0,nullptr,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
        return true;
    };
    desk::Surface surface;
    surface.persistView=false;
    surface.window=CreateWindowExW(WS_EX_NOACTIVATE,L"STATIC",L"Embedded UI fixture",WS_POPUP|WS_CLIPCHILDREN,
        0,0,2080,1600,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(surface.window&&!IsWindowVisible(surface.window));
    auto testPath=std::filesystem::absolute(L"build/fixtures/PackagedWeb").wstring();
    auto attached=Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
        [&](HRESULT hr,ICoreWebView2Controller* ctrl)->HRESULT{
            assert(SUCCEEDED(hr)&&ctrl&&SUCCEEDED(surface.attach(surface.window,ctrl)));return S_OK;
        });
    auto opened=Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [&](HRESULT hr,ICoreWebView2Environment* env)->HRESULT{
            assert(SUCCEEDED(hr)&&env);
            return env->CreateCoreWebView2Controller(surface.window,attached.Get());
        });
    assert(SUCCEEDED(CreateCoreWebView2EnvironmentWithOptions(nullptr,testPath.c_str(),nullptr,opened.Get())));
    auto command=[&](std::string keyName){
        J message;
        assert(pump([&]{
            while(!surface.inbox.empty()){
                auto item=std::move(surface.inbox.front());surface.inbox.pop_front();
                if(item.at("cmd")==keyName){message=std::move(item);return true;}
            }
            return false;
        }));
        return message;
    };
    auto evaluate=[&](LPCWSTR code){
        J value;bool returned=false;
        auto handler=Callback<ICoreWebView2ExecuteScriptCompletedHandler>([&](HRESULT hr,LPCWSTR json)->HRESULT{
            assert(SUCCEEDED(hr)&&json);
            value=J::parse(dashboard::utf(json),nullptr,false);returned=true;return S_OK;
        });
        assert(SUCCEEDED(surface.web->ExecuteScript(code,handler.Get())));
        assert(pump([&]{return returned;}));return value;
    };
    command("ready");
    assert(evaluate(LR"((()=>{window.qaErrors=[];addEventListener('error',e=>qaErrors.push(String(e.message)+' '+e.lineno));return true})())")==true);
    surface.ready=true;
    auto config=J::parse(R"({"known":true,"lang":0,"pulse":true,"widget":true,"login":"On",
        "machines":[{"name":"Demo","managed":true,"running":false,"start":true,"keep":true,"revision":"fixture","delay":15,"plan":[]}],
        "history":[],"held":[],"selected":"Demo","rules":[],"flow":{"steps":[],"runs":[]}})");
    surface.send({{"init",J::object()},{"page",-1},{"config",config}});
    assert(evaluate(LR"(typeof createPulseStudio==='function'&&typeof Terminal==='function')")==true);
    assert(evaluate(LR"((()=>{document.querySelector('[data-a="page:3"]').click();return true})())")==true);
    command("studioLoad");
    surface.send({{"studio",J::object()}});
    auto stage=LR"((()=>!!document.querySelector('#studioMount > div')?.shadowRoot?.querySelector('[data-node="1"]'))())";
    bool mounted=false;
    for(int i=0;i<60&&!mounted;i++){
        mounted=evaluate(stage)==true;
        if(!mounted)Sleep(25);
    }
    if(!mounted){
        std::cerr<<evaluate(LR"([document.readyState,!!document.querySelector('#studioMount'),typeof studio,typeof studioState,document.querySelector('#studioMount')?.children.length])").dump()<<std::endl;
        return 2;
    }
    auto observation=evaluate(LR"((()=>{try{
        const root=document.querySelector('#studioMount > div').shadowRoot;
        root.querySelector('[data-a=routes]').click();
        const ready=root.querySelectorAll('.routes [data-visit]').length>=2;
        root.querySelector('[data-a=routes]').click();
        const library=root.querySelector('[data-a=add]');
        if(root.querySelector('[data-find]'))library.click();
        if(root.querySelector('[data-find]'))return 'library did not close';
        library.click();
        return [ready,root.querySelector('.libtop small')?.textContent.trim(),root.querySelectorAll('.items [data-type]').length]
    }catch(error){return String(error.message)}})())");
    std::cout<<"Event map and library "<<observation.dump()<<std::endl;
    const auto errors=evaluate(L"window.qaErrors");
    if(!errors.empty())std::cerr<<"Script errors "<<errors.dump()<<std::endl;
    assert(errors.empty()&&observation==J::array({true,"48",6}));
    // A real save can exceed the old 320k bridge budget. Only the board
    // envelope qualifies. This parent never executes any application command.
    assert(evaluate(LR"((()=>{
        const text='a'.repeat(356000);
        chrome.webview.postMessage({cmd:'oversized',text});
        chrome.webview.postMessage({cmd:'studio',text});
        return true
    })())")==true);
    assert(pump([&]{return std::any_of(surface.inbox.begin(),surface.inbox.end(),[](auto& item){return item.at("cmd")=="studio";});}));
    for(auto& item:surface.inbox)assert(item.at("cmd")!="oversized");
    assert(command("studio").at("text").get<std::string>().size()==356000);
    assert(!IsWindowVisible(surface.window));
    surface.controller->Close();surface.web.Reset();surface.controller.Reset();
    DestroyWindow(surface.window);surface.window=nullptr;
    std::cout<<"Packaged WebView2 navigation, Studio, 48 library entries and bridge budgets passed."<<std::endl;
    return 0;
}
