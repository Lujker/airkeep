#pragma once
// The registered Windows GPU Engine counter, queried without initializing
// the full PDH catalog. A missing or different provider takes the PDH path.
#include <windows.h>
#include <perflib.h>
#include <winperf.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>
#include <utility>

namespace pulse::engine_time {
struct Reading { ULONGLONG time; DWORD instance; };
struct Frame {
    LONGLONG stamp{};
    ULONGLONG tick{};
    std::unordered_map<std::wstring,Reading> cells;
};

template<class T> inline bool header(std::span<const BYTE> bytes,T& value){
    if(bytes.size()<sizeof(T))return false;
    std::memcpy(&value,bytes.data(),sizeof(T));
    return true;
}

// A query contains one multi-instance counter. Bound each nested record
// before inspecting its name, payload or alignment padding.
inline bool decode(std::span<const BYTE> b,Frame& out){
    PERF_DATA_HEADER batch{};
    if(!header(b,batch)||batch.dwTotalSize!=b.size()||batch.dwNumCounters!=1||batch.PerfTime100NSec<=0)return false;
    b=b.subspan(sizeof(batch));
    PERF_COUNTER_HEADER field{};
    if(!header(b,field)||field.dwStatus||field.dwSize!=b.size())return false;
    DWORD type{};
    static_assert(sizeof(type)==sizeof(field.dwType));
    std::memcpy(&type,&field.dwType,sizeof(type));
    if(type!=PERF_MULTIPLE_INSTANCES)return false;
    b=b.subspan(sizeof(field));
    PERF_MULTI_INSTANCES list{};
    if(!header(b,list)||list.dwTotalSize!=b.size()||!list.dwInstances||list.dwInstances>65536)return false;
    b=b.subspan(sizeof(list));
    constexpr size_t minimum=sizeof(PERF_INSTANCE_HEADER)+8+sizeof(PERF_COUNTER_DATA)+sizeof(ULONGLONG);
    if(list.dwInstances>b.size()/minimum)return false;
    Frame fresh;
    fresh.stamp=batch.PerfTime100NSec;
    fresh.cells.reserve(list.dwInstances);
    for(DWORD i=0;i<list.dwInstances;++i){
        PERF_INSTANCE_HEADER entry{};
        if(!header(b,entry)||entry.Size<=sizeof(entry)||entry.Size%8||entry.Size>b.size()||entry.Size>4096)return false;
        std::wstring name((entry.Size-sizeof(entry))/sizeof(wchar_t),L'\0');
        std::memcpy(name.data(),b.data()+sizeof(entry),entry.Size-sizeof(entry));
        const auto end=name.find(L'\0');
        if(end==std::wstring::npos)return false;
        name.resize(end);
        if(!name.starts_with(L"pid_")||name.find(L"_luid")==std::wstring::npos)return false;
        b=b.subspan(entry.Size);
        PERF_COUNTER_DATA value{};
        ULONGLONG time{};
        if(!header(b,value)||value.dwDataSize!=sizeof(time)||value.dwSize!=sizeof(value)+sizeof(time)||
            value.dwSize>b.size()||!header(b.subspan(sizeof(value)),time))return false;
        if(!fresh.cells.emplace(std::move(name),Reading{time,entry.InstanceId}).second)return false;
        b=b.subspan(value.dwSize);
    }
    if(!b.empty())return false;
    out=std::move(fresh);
    return true;
}

template<class Emit> inline void compare(const Frame& previous,const Frame& current,Emit emit){
    if(previous.stamp<=0||current.stamp<=previous.stamp||current.tick<=previous.tick)return;
    // A refresh in the same UI turn is not a usable sample interval.
    if(current.tick-previous.tick<50||previous.cells.empty()||current.cells.empty())return;
    auto elapsed=double(current.stamp-previous.stamp);
    double monotonic=double(current.tick-previous.tick)*10000.;
    // The provider clock is UTC. Rebase after clock corrections.
    if(std::abs(elapsed-monotonic)>std::max(1000000.,monotonic*0.10))return;
    for(auto& [name,value]:current.cells){
        auto pri=previous.cells.find(name);
        if(pri==previous.cells.end()||pri->second.instance!=value.instance||pri->second.time>value.time)continue;
        double percent=100.*double(value.time-pri->second.time)/elapsed;
        emit(name,std::min(100.,percent));
    }
}

struct Probe {
    // Resolve the Win10 1607+ entry points in the system module already
    // imported by both the app and service. Older Windows can still use PDH.
    template<class T> static T api(const char* name){
        auto module=GetModuleHandleW(L"advapi32.dll");
        auto address=module?GetProcAddress(module,name):nullptr;
        T fn{};
        static_assert(sizeof(fn)==sizeof(address));
        std::memcpy(&fn,&address,sizeof(fn));
        return fn;
    }
    decltype(&PerfCloseQueryHandle) close=api<decltype(close)>("PerfCloseQueryHandle");
    decltype(&PerfQueryCounterData) fetch=api<decltype(fetch)>("PerfQueryCounterData");
    HANDLE handle{};
    // PERF_DATA_HEADER and subsequent records require 8-byte alignment.
    std::vector<ULONGLONG> buffer;
    Frame previous;
    Probe()=default;
    Probe(const Probe&)=delete;
    Probe& operator=(const Probe&)=delete;
    ~Probe(){reset();}
    void reset(){
        if(handle)close(handle);
        handle=nullptr;
        std::vector<ULONGLONG>().swap(buffer);
        previous=Frame{};
    }
    bool start(){
        auto reg=api<decltype(&PerfQueryCounterSetRegistrationInfo)>("PerfQueryCounterSetRegistrationInfo");
        auto open=api<decltype(&PerfOpenQueryHandle)>("PerfOpenQueryHandle");
        auto add=api<decltype(&PerfAddCounters)>("PerfAddCounters");
        if(!reg||!open||!add||!close||!fetch||handle)return false;
        constexpr GUID video{0x978C167D,0x4764,0x4D9C,{0x98,0x24,0x14,0x74,0x73,0x51,0xDC,0x81}};
        PERF_COUNTER_REG_INFO spec{};
        DWORD size{};
        if(reg(nullptr,&video,PERF_REG_COUNTER_STRUCT,2,reinterpret_cast<BYTE*>(&spec),sizeof(spec),&size)||
           size!=sizeof(spec)||spec.Type!=PERF_100NSEC_TIMER||spec.CounterId!=2)return false;
        struct alignas(8) Selection {PERF_COUNTER_IDENTIFIER id; wchar_t name[4];};
        Selection all{{video,0,sizeof(Selection),2,PERF_WILDCARD_COUNTER,0,0},L"*"};
        HANDLE opened{};
        if(open(nullptr,&opened)||!opened)return false;
        handle=opened;
        if(add(handle,&all.id,sizeof(all))||all.id.Status||!sample(previous)){reset();return false;}
        return true;
    }
    bool sample(Frame& target){
        if(!handle)return false;
        constexpr DWORD limit=16*1024*1024;
        if(buffer.empty())buffer.resize(16384);
        for(int retry=0;retry<3;++retry){
            DWORD bytes=DWORD(buffer.size()*sizeof(ULONGLONG)),got{};
            auto data=reinterpret_cast<PERF_DATA_HEADER*>(buffer.data());
            auto result=fetch(handle,data,bytes,&got);
            if(result==ERROR_NOT_ENOUGH_MEMORY&&got>bytes&&got<=limit){
                buffer.resize((got+7)/8);continue;
            }
            if(result||got>bytes||!decode({reinterpret_cast<const BYTE*>(data),got},target))return false;
            target.tick=GetTickCount64();
            return true;
        }
        return false;
    }
    template<class Emit> bool read(Emit emit){
        Frame frame;
        if(!sample(frame)){reset();return false;}
        compare(previous,frame,emit);
        previous=std::move(frame);
        return true;
    }
};
}
