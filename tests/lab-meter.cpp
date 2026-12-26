// Standalone QA collector for the disposable Edge instance started by the benchmark.
// The caller supplies its browser-scoped list. Never emit names, paths or identities.
#include <windows.h>
#include <pdh.h>
#include <psapi.h>
#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#pragma comment(lib,"pdh.lib")
#pragma comment(lib,"psapi.lib")

static double peak(PDH_HQUERY query,PDH_HCOUNTER counter,const std::set<DWORD>& allowed){
    if(!query||!counter||PdhCollectQueryData(query))return -1;
    DWORD length{},count{};
    PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&length,&count,nullptr);
    if(!length||length>16*1024*1024)return -1;
    std::vector<BYTE> buffer(length);
    auto values=reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buffer.data());
    if(PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&length,&count,values))return -1;
    std::map<std::wstring,double> engines;
    for(DWORD i=0;i<count;++i){
        auto& item=values[i];
        if(!item.szName||item.FmtValue.CStatus>1)continue;
        const std::wstring name=item.szName;
        if(!name.starts_with(L"pid_"))continue;
        wchar_t* end=nullptr;
        DWORD pid=wcstoul(name.c_str()+4,&end,10);
        if(!pid||!allowed.contains(pid)||!end||wcsncmp(end,L"_luid",5))continue;
        auto at=name.find(L"_luid"),until=name.find(L"_engtype_",at);
        double value=item.FmtValue.doubleValue;
        if(value>=0&&value<=100)engines[name.substr(at,until-at)]+=value;
    }
    double v=-1;
    for(auto& [key,value]:engines)v=std::max(v,value);
    return std::min(v,100.);
}
int main(){
    PDH_HQUERY query{};
    PDH_HCOUNTER gpu{};
    if(!PdhOpenQueryW(nullptr,0,&query)){
        PdhAddEnglishCounterW(query,L"\\GPU Engine(*)\\Utilization Percentage",0,&gpu);
        PdhCollectQueryData(query);
    }
    std::string line;
    while(std::getline(std::cin,line)){
        std::istringstream input(line);
        std::set<DWORD> seen;
        size_t committed{},working{};
        DWORD pid{};
        while(input>>pid&&seen.size()<64){
            if(!pid||seen.contains(pid))continue;
            HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
            if(!h)continue;
            wchar_t path[32768];
            DWORD len=DWORD(std::size(path));
            PROCESS_MEMORY_COUNTERS_EX c{};c.cb=sizeof(c);
            const wchar_t* name=QueryFullProcessImageNameW(h,0,path,&len)?wcsrchr(path,L'\\'):nullptr;
            if(name&&(!_wcsicmp(name+1,L"msedge.exe")||!_wcsicmp(name+1,L"identity_helper.exe"))&&
                GetProcessMemoryInfo(h,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c),sizeof(c))){
                seen.insert(pid);committed+=c.PrivateUsage;working+=c.WorkingSetSize;
            }
            CloseHandle(h);
        }
        std::cout<<seen.size()<<' '<<committed<<' '<<working<<' '<<peak(query,gpu,seen)<<std::endl;
    }
    if(query)PdhCloseQuery(query);
}
