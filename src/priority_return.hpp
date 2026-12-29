#pragma once
// A temporary priority change must also be reversible if the UI process dies.
// This mode opens no process by PID. Four inherited handles are its entire scope.
// No elevated host, durable file, service, registry value, loop or scheduled task.
#include <windows.h>
#include <shlobj.h>
#include <array>
#include <vector>
#include <string>
#include <cstdio>
#include <utility>
namespace airtrial {
struct Ref {
    HANDLE value{};
    Ref()=default;
    Ref(const Ref&)=delete;
    Ref& operator=(const Ref&)=delete;
    ~Ref(){reset();}
    void reset(){if(value)CloseHandle(std::exchange(value,nullptr));}
    bool copy(HANDLE source,DWORD access){
        return DuplicateHandle(GetCurrentProcess(),source,GetCurrentProcess(),&value,access,TRUE,0)!=FALSE;
    }
};
constexpr const wchar_t* verb=L"--air-priority-return ";
inline bool permitted(DWORD prior,DWORD after){
    const auto valid=[](DWORD q){
        return q==IDLE_PRIORITY_CLASS||q==BELOW_NORMAL_PRIORITY_CLASS||
               q==NORMAL_PRIORITY_CLASS||q==ABOVE_NORMAL_PRIORITY_CLASS;
    };
    return prior!=after&&(valid(prior)||prior==HIGH_PRIORITY_CLASS)&&valid(after);
}
inline int watch(const wchar_t* args){
    if(IsUserAnAdmin())return 2;
    unsigned long long h[4]{},until{};
    DWORD was{},applied{};
    wchar_t extra{};
    if(swscanf_s(args,L"%llu %llu %llu %llu %lu %lu %llu%c",&h[0],&h[1],&h[2],&h[3],
                  &was,&applied,&until,&extra,1u)!=7||!permitted(was,applied))return 3;
    HANDLE waits[4]{};
    for(size_t i=0;i<4;i++){
        waits[i]=reinterpret_cast<HANDLE>(h[i]);
        DWORD flags{};
        if(!h[i]||!GetHandleInformation(waits[i],&flags)||!(flags&HANDLE_FLAG_INHERIT))return 4;
        for(size_t n=0;n<i;++n)if(waits[i]==waits[n])return 4;
    }
    const auto now=GetTickCount64();
    if(until<=now||until-now>3610000ull)return 5;
    const auto owner=GetProcessId(waits[1]),target=GetProcessId(waits[2]);
    DWORD mine{},a{},b{};
    if(!owner||target<=4||owner==target||owner==GetCurrentProcessId()||target==GetCurrentProcessId()||
       !ProcessIdToSessionId(GetCurrentProcessId(),&mine)||!ProcessIdToSessionId(owner,&a)||!ProcessIdToSessionId(target,&b)||
       a!=mine||b!=mine||GetPriorityClass(waits[2])!=was)return 6;
    if(!SetEvent(waits[3]))return 7;
    // Keep / normal completion takes precedence over simultaneous host exit.
    auto result=WaitForMultipleObjects(3,waits,FALSE,DWORD(until-now));
    if(result==WAIT_OBJECT_0||result==WAIT_OBJECT_0+2)return 0;
    if(result!=WAIT_OBJECT_0+1&&result!=WAIT_TIMEOUT)return 8;
    if(WaitForSingleObject(waits[0],0)!=WAIT_TIMEOUT||WaitForSingleObject(waits[2],0)!=WAIT_TIMEOUT)return 0;
    if(GetPriorityClass(waits[2])!=applied)return 0; // A later edit belongs to its author.
    return SetPriorityClass(waits[2],was)?0:9;
}
struct Guard {
    Ref stop,child;
    bool running()const{return child.value&&WaitForSingleObject(child.value,0)==WAIT_TIMEOUT;}
    bool disarm(){
        if(!stop.value)return !running();
        if(!SetEvent(stop.value))return false;
        stop.reset();child.reset();return true;
    }
    bool arm(HANDLE target,DWORD before,DWORD after,ULONGLONG until){
        if(!target||IsUserAnAdmin()||!permitted(before,after)||running())return false;
        stop.reset();child.reset();
        auto now=GetTickCount64();
        if(until<=now||until-now>3600000ull)return false;
        wchar_t exe[4096]{};
        auto n=GetModuleFileNameW(nullptr,exe,DWORD(std::size(exe)));
        if(!n||n>=std::size(exe))return false;
        Ref ready;
        ready.value=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        stop.value=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        if(!ready.value||!stop.value)return false;
        PROCESS_INFORMATION pi{};
        {
            // Only the reduced child copies are inheritable, and only for CreateProcess.
            Ref release,parent,instance,signal;
            if(!release.copy(stop.value,SYNCHRONIZE)||
               !parent.copy(GetCurrentProcess(),SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION)||
               !instance.copy(target,SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_SET_INFORMATION)||
               !signal.copy(ready.value,EVENT_MODIFY_STATE))return false;
            HANDLE inherited[]={release.value,parent.value,instance.value,signal.value};
            std::wstring cmd=L"\""+std::wstring(exe)+L"\" "+verb;
            for(auto h:inherited)cmd+=std::to_wstring(reinterpret_cast<UINT_PTR>(h))+L" ";
            cmd+=std::to_wstring(before)+L" "+std::to_wstring(after)+L" "+std::to_wstring(until+4000);
            STARTUPINFOEXW launch{};launch.StartupInfo.cb=sizeof(launch);
            SIZE_T size{};
            InitializeProcThreadAttributeList(nullptr,1,0,&size);
            if(!size)return false;
            std::vector<unsigned char> data(size);
            launch.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(data.data());
            if(!InitializeProcThreadAttributeList(launch.lpAttributeList,1,0,&size))return false;
            struct Cleanup{
                LPPROC_THREAD_ATTRIBUTE_LIST list;
                ~Cleanup(){DeleteProcThreadAttributeList(list);}
            } cleanup{launch.lpAttributeList};
            if(!UpdateProcThreadAttribute(launch.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,inherited,
                sizeof(inherited),nullptr,nullptr))return false;
            if(!CreateProcessW(exe,cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|EXTENDED_STARTUPINFO_PRESENT,
                nullptr,nullptr,&launch.StartupInfo,&pi))return false;
        }
        CloseHandle(pi.hThread);
        child.value=pi.hProcess;
        const HANDLE started[]={ready.value,child.value};
        if(WaitForMultipleObjects(2,started,FALSE,1800)!=WAIT_OBJECT_0||!running()||
           GetPriorityClass(target)!=before||GetTickCount64()>=until){disarm();return false;}
        return true;
    }
};
} // namespace airtrial
