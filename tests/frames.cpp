// Compare the previous inline metrics path with a packet prepared by the
// sampling worker. Include only work on the UI thread in the submit columns.
// No live processes or WebView profile are inspected. The test form is hidden.
{
    using Clock=std::chrono::steady_clock;
    auto elapsed=[](auto t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();};
    assert(evaluate(LR"((()=>{
        document.querySelector('[data-a="page:1"]').click()
        window.measuredFrame=0
        chrome.webview.addEventListener('message',e=>{
            if(e.data.metrics)window.measuredFrame++
        })
        return true
    })())")==true);
    surface.view=1;
    auto fixture=[](int n){
        J data={{"total",16},{"cpu",5},{"memory",9},{"up",0},{"down",0},{"gpu",0},{"disk",1},
                {"icons",J::object()},{"rows",J::array()},{"iconKeys",J::array({4,55,89})}};
        for(int i=0;i<n;++i){
            auto name="Worker"+std::to_string(i%100);
            std::string exe=name+".exe";
            data.at("rows").push_back({
               {"id","p"+std::to_string(80+i)+"-102344440022"},{"pid",80+i},
               {"name",name},{"exe",exe},{"path","C:\\Demo\\"+name+"\\"+exe},
               {"cpu",double(i%4)},{"mem",double(10+i%110)},{"threads",4},{"vm",false}
            });
        }
        return data;
    };
    int sent=0;
    for(int count:{400,2400}){
        if(benchMode!=-3&&count>400)continue;
        J trace={{"rows",count},{"prepared",J::array()},{"inline",J::array()}};
        auto body=fixture(count);
        for(int i=0;i<(benchMode==-3?42:1);++i){
            const bool prepared=(i%4==0||i%4==3);
            J input=body;
            input.at("rows")[0]["mem"]=i+1;
            double submit=0,encodeMs=0;
            auto generation=surface.frameGeneration;
            if(prepared){
                auto pendingFrame=std::async(std::launch::async,[data=std::move(input),generation,elapsed]()mutable{
                    auto t=Clock::now();
                    auto packet=desk::DashboardFrame::encode(std::move(data),1,generation,true);
                    return std::pair(std::move(packet),elapsed(t));
                });
                auto [packet,cost]=pendingFrame.get();
                encodeMs=cost;
                assert(packet.page==1&&packet.ids&&packet.ids->size()==size_t(count));
                assert(packet.point.valid(graphs::now()));
                assert(packet.message.find(L"iconKeys")==std::wstring::npos);
                auto t=Clock::now();
                assert(surface.deliver(std::move(packet)));
                submit=elapsed(t);
                assert(surface.knownIcons.size()==3);
            }else{
                input["view"]=1;
                auto t=Clock::now();
                {
                    auto keys=input.value("iconKeys",dashboard::Sampler::IconKeys{});
                    input.erase("iconKeys");
                    J packet;packet["metrics"]=std::move(input);
                    assert(surface.postFrame(packet));surface.knownIcons=std::move(keys);
                }
                submit=elapsed(t);
            }
            ++sent;
            auto deadline=Clock::now();
            assert(pump([&]{return evaluate(L"document.body.offsetHeight>0 && window.measuredFrame")==sent;}));
            if(i>=2)trace.at(prepared?"prepared":"inline").push_back({{"submit",submit},{"encode",encodeMs},{"ack",elapsed(deadline)}});
        }
        assert(evaluate(L"!!document.querySelector('[data-row]')&&qaErrors.length===0")==true);
        if(benchMode==-3)std::cout<<"BRIDGE "<<trace.dump()<<std::endl;
    }
    const auto stale=surface.frameGeneration;
    surface.invalidateFrames();
    assert(!surface.deliver(desk::DashboardFrame::encode(fixture(1),1,stale,true)));
    assert(surface.knownIcons.empty());
    assert(evaluate(L"window.measuredFrame")==sent);
    std::cout<<"Worker-prepared metrics and discarded generations passed."<<std::endl;
    if(benchMode==-3){
        surface.controller->Close();surface.web.Reset();surface.controller.Reset();
        DestroyWindow(surface.window);surface.window=nullptr;
        return 0;
    }
}
