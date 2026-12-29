// No external processes are looked up. All changes target an inherited handle
// to this test's own worker. All children have a bounded lifetime.
#include "../src/priority_return.hpp"
#include <cassert>
#include <cstdlib>
using namespace airtrial;
std::wstring self(){
    wchar_t exe[4096]{};auto n=GetModuleFileNameW(nullptr,exe,DWORD(std::size(exe)));
    assert(n&&n<std::size(exe));return exe;
}
void start(Ref& output,const std::wstring& arguments,bool inherit){
    auto path=self(),line=L"\""+path+L"\" "+arguments;
    STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
    assert(CreateProcessW(path.c_str(),line.data(),nullptr,nullptr,inherit,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi));
    output.value=pi.hProcess;CloseHandle(pi.hThread);
}
void simulate(HANDLE target,const std::wstring& operation){
    wchar_t path[4096]{};DWORD len=DWORD(std::size(path));
    assert(QueryFullProcessImageNameW(target,0,path,&len)&&self()==path);
    Guard rollback;
    assert(!rollback.arm(target,NORMAL_PRIORITY_CLASS,HIGH_PRIORITY_CLASS,GetTickCount64()+4000));
    assert(rollback.arm(target,NORMAL_PRIORITY_CLASS,BELOW_NORMAL_PRIORITY_CLASS,GetTickCount64()+8000));
    assert(SetPriorityClass(target,BELOW_NORMAL_PRIORITY_CLASS));
    if(operation==L"edit")assert(SetPriorityClass(target,IDLE_PRIORITY_CLASS));
    if(operation==L"keep")assert(rollback.disarm());
    if(operation==L"end"){assert(SetPriorityClass(target,NORMAL_PRIORITY_CLASS));assert(rollback.disarm());}
    ExitProcess(0); // Simulate loss of the owner without C++ destructors.
}
int wmain(int argc,wchar_t** argv){
    if(argc==9&&std::wstring(argv[1])==L"--air-priority-return"){
        std::wstring options;
        for(int i=2;i<argc;++i){if(i>2)options+=L" ";options+=argv[i];}
        return watch(options.c_str());
    }
    if(argc==3&&std::wstring(argv[1])==L"--target"){
        WaitForSingleObject(reinterpret_cast<HANDLE>(_wcstoui64(argv[2],nullptr,10)),22000);
        return 0;
    }
    if(argc==4&&std::wstring(argv[1])==L"--test-owner"){
        simulate(reinterpret_cast<HANDLE>(_wcstoui64(argv[2],nullptr,10)),argv[3]);return 1;
    }
    if(argc!=1)return 1;
    if(IsUserAnAdmin()){
        std::puts("Elevated test environment. Priority trials are unavailable.");return 0;
    }
    assert(watch(L"1 0 0")==3&&watch(L"0 1 2 3 32 16384 2000")==4);
    Ref stop,target,inherited,notify;
    stop.value=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    assert(notify.copy(stop.value,SYNCHRONIZE));
    start(target,L"--target "+std::to_wstring(reinterpret_cast<UINT_PTR>(notify.value)),true);
    notify.reset();
    assert(inherited.copy(target.value,SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_SET_INFORMATION));
    for(std::wstring op:{L"crash",L"edit",L"keep",L"end"}){
        assert(SetPriorityClass(target.value,NORMAL_PRIORITY_CLASS));
        Ref owner;
        start(owner,L"--test-owner "+std::to_wstring(reinterpret_cast<UINT_PTR>(inherited.value))+L" "+op,true);
        assert(WaitForSingleObject(owner.value,5000)==WAIT_OBJECT_0);
        DWORD code{};
        assert(GetExitCodeProcess(owner.value,&code)&&!code);
        DWORD want=op==L"edit"?IDLE_PRIORITY_CLASS:op==L"keep"?BELOW_NORMAL_PRIORITY_CLASS:NORMAL_PRIORITY_CLASS;
        auto until=GetTickCount64()+1500;
        while(GetTickCount64()<until&&GetPriorityClass(target.value)!=want)Sleep(10);
        Sleep(80);
        assert(GetPriorityClass(target.value)==want);
    }
    assert(SetEvent(stop.value)&&WaitForSingleObject(target.value,3000)==WAIT_OBJECT_0);
    std::puts("Isolated priority guard: owner exit, later user edit, keep and early end passed.");
    return 0;
}
