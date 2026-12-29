// Included only by the loopback fixture. Runtime and UI PIDs are sampled
// directly from that browser's environment. Never inspect a personal profile.
#include <psapi.h>
#include <map>
#include <chrono>
#pragma comment(lib,"psapi.lib")
namespace {
using namespace pulse::interactive;
struct CostReading {
    ULONGLONG kernel{},user{},working{},own{};
    bool take(DWORD pid){
        auto process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,pid);
        if(!process)return false;
        PROCESS_MEMORY_COUNTERS_EX mem{};FILETIME born{},ended{},k{},u{};
        bool ok=GetProcessMemoryInfo(process,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem),sizeof(mem))&&
            GetProcessTimes(process,&born,&ended,&k,&u);
        CloseHandle(process);
        if(ok){
            kernel=(ULONGLONG(k.dwHighDateTime)<<32)|k.dwLowDateTime;
            user=(ULONGLONG(u.dwHighDateTime)<<32)|u.dwLowDateTime;
            working=mem.WorkingSetSize;own=mem.PrivateUsage;
        }
        return ok;
    }
};
static std::map<DWORD,CostReading> sampleSession(const Web& session){
    std::map<DWORD,CostReading> stats;
    auto read=[&](DWORD id){CostReading part;if(part.take(id))stats.emplace(id,part);};
    read(GetCurrentProcessId());
    if(!session)return stats;
    ComPtr<ICoreWebView2_2> browser;ComPtr<ICoreWebView2Environment> env;
    ComPtr<ICoreWebView2Environment8> provider;ComPtr<ICoreWebView2ProcessInfoCollection> list;
    UINT count=0;
    assert(SUCCEEDED(session->view.As(&browser))&&SUCCEEDED(browser->get_Environment(&env))&&env&&
           SUCCEEDED(env.As(&provider))&&SUCCEEDED(provider->GetProcessInfos(&list))&&list&&
           SUCCEEDED(list->get_Count(&count))&&count>0&&count<257);
    for(UINT i=0;i<count;++i){
        ComPtr<ICoreWebView2ProcessInfo> item;INT32 id{};
        if(SUCCEEDED(list->GetValueAtIndex(i,&item))&&item&&SUCCEEDED(item->get_ProcessId(&id))&&id>0)read(DWORD(id));
    }
    return stats;
}
static int sessionCost(const std::wstring& base,int count){
    using Clock=std::chrono::steady_clock;
    auto millis=[](auto from){return std::chrono::duration<double,std::milli>(Clock::now()-from).count();};
    J result={{"sessions",count}};
    std::weak_ptr<WebSession> witness;
    auto snapshot=[&](int n){
        if(n){
            auto ended=Clock::now();
            assert(testBrowser.process);
            DWORD waited=WAIT_TIMEOUT;
            while(waited==WAIT_TIMEOUT&&millis(ended)<80000){
                MSG msg;
                while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
                waited=WaitForSingleObject(testBrowser.process,50);
            }
            assert(waited==WAIT_OBJECT_0);
            result["drain"+std::to_string(n)]=millis(ended);
            Sleep(750);
        }
        auto host=sampleSession(nullptr).at(GetCurrentProcessId());
        DWORD handles{};assert(GetProcessHandleCount(GetCurrentProcess(),&handles));
        result[std::to_string(n)]={{"claimed",testClaimed},{"retired",testRetired},{"handles",handles},
            {"privateMiB",host.own/1048576.},{"workingMiB",host.working/1048576.},
            {"gdi",GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)},{"user",GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS)}};
    };
    snapshot(0);
    for(int n=1;n<=count;++n){
        const auto start=Clock::now();
        bool revoke=false,expired=false;int visits=0;
        auto limit=GetTickCount64()+45000;
        auto alive=[&]{return !revoke&&!expired&&GetTickCount64()<limit;};
        promptFixture=[&](const std::string& verb,const Web& session){
            assert(verb=="assist");witness=session;
            if(n!=1)return true;
            const auto prior=sampleSession(session);
            unsigned checksAtRest=0;
            const auto began=Clock::now();
            assert(session->rest([&]{++checksAtRest;return alive();},1150));
            result["checksAtRest"]=checksAtRest;
            const auto after=sampleSession(session);
            auto viewBudget=std::async(std::launch::async,[]{return pulse::webcost::Registration::snapshot();}).get();
            assert(viewBudget.complete&&viewBudget.sessions==1&&viewBudget.ids.contains(testBrowser.pid));
            for(auto& row:after)if(row.first!=GetCurrentProcessId())assert(viewBudget.ids.contains(row.first));
            const auto duration=millis(began)*10000.*GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
            for(auto web:{false,true}){
                CostReading sum{};int processes=0,partial=0;double spent=0.;
                for(auto& [id,data]:after)if((id!=GetCurrentProcessId())==web){
                    sum.own+=data.own;sum.working+=data.working;++processes;
                    if(auto it=prior.find(id);it!=prior.end())
                        spent+=double((data.kernel+data.user)-(it->second.kernel+it->second.user));
                    else ++partial;
                }
                assert(processes>0);
                result[web?"web":"host"]={{"processes",processes},{"cpu",spent*100./duration},{"partial",partial},
                    {"privateMiB",sum.own/1048576.},{"workingMiB",sum.working/1048576.}};
            }
            return true;
        };
        // One private profile per request. No real sign-in, downloads or input.
        Request req{base+L"/retire",{{"assist"},{"read","#ready"}},true};
        auto branch=n%10;
        if(branch==3)req.actions[1]={"read","#missing"};
        if(branch==4)req.actions[1]={"read","#duplicate"};
        int checks=0;
        auto answer=browser(req,[&]{
            if(visits==2&&branch==3&&++checks>=10)expired=true;
            return alive();
        },[&](int i,const std::string&){
            ++visits;
            if(i==1&&n==1)result["firstMs"]=millis(start);
            if(i==2&&branch==2)revoke=true;
        });
        auto unmounted=pulse::webcost::Registration::snapshot();
        assert(!unmounted.sessions&&unmounted.ids.empty());
        if(visits!=2||!witness.expired()||testRetired!=unsigned(n)||testClaimed!=testRetired)
            std::cerr<<"at "<<n<<" code "<<answer.code<<" visits "<<visits<<" claimed "<<testClaimed<<" retired "<<testRetired<<std::endl;
        assert(visits==2&&witness.expired()&&testRetired==unsigned(n)&&testClaimed==testRetired);
        if(branch==2)assert(!answer.ok&&answer.code=="cancelled"&&revoke);
        else if(branch==3)assert(!answer.ok&&answer.code=="timeout"&&expired);
        else if(branch==4)assert(!answer.ok&&answer.code=="ambiguous");
        else assert(answer.ok&&answer.value==43);
        // Ten successive requests, then allow the browser to flush. This
        // models independent runs, not an unbounded controller churn loop.
        if(n==1||n%10==0){
            snapshot(n);std::cout<<"AIR_CHECKPOINT "<<n<<" "<<result.at(std::to_string(n)).dump()<<std::endl;
        }
    }
    promptFixture={};
    std::cout<<"AIR_MEASURE "<<result.dump()<<std::endl;
    return 0;
}
}
