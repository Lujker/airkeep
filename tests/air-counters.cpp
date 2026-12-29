// Default: synthetic provider frames only. Explicit --probe and --compare modes check
// local read-only samplers in independent processes, without vendor DLLs.
#include "../src/metrics.hpp"
#include "../src/engine_time.hpp"
#include <pdh.h>
#include <winioctl.h>
#include <cassert>
#include <iostream>
#pragma warning(push)
#pragma warning(disable:4459)
#include <json.hpp>
#pragma warning(pop)
namespace sampler {
using namespace pulse;
using std::string;
using std::wstring;
using std::to_wstring;
using J=nlohmann::json;
string utf(const wstring& name){
    string text(WideCharToMultiByte(CP_UTF8,0,name.data(),int(name.size()),nullptr,0,nullptr,nullptr),0);
    WideCharToMultiByte(CP_UTF8,0,name.data(),int(name.size()),text.data(),int(text.size()),nullptr,nullptr);
    return text;
}
#include "../src/counters.hpp"
}

namespace {
using namespace pulse::engine_time;
using Block=std::vector<BYTE>;
template<class T> void put(Block& bytes,size_t pos,const T& value){
    assert(pos<=bytes.size()&&bytes.size()-pos>=sizeof(T));
    memcpy(bytes.data()+pos,&value,sizeof(T));
}
constexpr size_t col=sizeof(PERF_DATA_HEADER),items=col+sizeof(PERF_COUNTER_HEADER),first=items+sizeof(PERF_MULTI_INSTANCES);
constexpr wchar_t instanceName[]=L"pid_123_luid_0_1_phys_0_eng_1_engtype_Copy";
constexpr size_t inst=(sizeof(PERF_INSTANCE_HEADER)+sizeof(instanceName)+7)&~size_t(7);
constexpr size_t row=inst+sizeof(PERF_COUNTER_DATA)+sizeof(ULONGLONG);
Block sample(bool duplicate=false){
    const DWORD n=duplicate?2:1;
    Block bytes(first+row*n,0);
    DWORD total=DWORD(bytes.size());
    PERF_DATA_HEADER hdr{};hdr.dwTotalSize=total;hdr.dwNumCounters=1;hdr.PerfTime100NSec=10000000;
    put(bytes,0,hdr);
    put(bytes,col,PERF_COUNTER_HEADER{0,PERF_MULTIPLE_INSTANCES,DWORD(total-col),0});
    put(bytes,items,PERF_MULTI_INSTANCES{DWORD(total-items),n});
    for(DWORD i=0;i<n;++i){
        auto off=first+row*i;
        put(bytes,off,PERF_INSTANCE_HEADER{DWORD(inst),7});
        put(bytes,off+sizeof(PERF_INSTANCE_HEADER),instanceName);
        put(bytes,off+inst,PERF_COUNTER_DATA{8,16});
        put(bytes,off+inst+sizeof(PERF_COUNTER_DATA),1000000ULL);
    }
    return bytes;
}
int requests=0,closed=0;
ULONG WINAPI expand(HANDLE,PPERF_DATA_HEADER data,DWORD length,LPDWORD needed){
    ++requests;
    if(requests==1){*needed=length+8;return ERROR_NOT_ENOUGH_MEMORY;}
    auto input=sample();assert(length>=input.size());
    *needed=DWORD(input.size());memcpy(data,input.data(),*needed);
    return ERROR_SUCCESS;
}
ULONG WINAPI excessive(HANDLE,PPERF_DATA_HEADER,DWORD,LPDWORD needed){
    ++requests;
    *needed=MAXDWORD;return ERROR_NOT_ENOUGH_MEMORY;
}
ULONG WINAPI finished(HANDLE){++closed;return ERROR_SUCCESS;}
void fixtures(){
    Frame a,b;
    auto bytes=sample();
    assert(decode(bytes,a)&&a.cells.size()==1&&a.cells.at(instanceName).time==1000000);
    for(size_t n=0;n<bytes.size();n++)assert(!decode({bytes.data(),n},a));
    for(size_t offset:std::array<size_t,10>{0,4,col,col+4,col+8,items,items+4,first,first+inst,first+inst+4}){
        auto bad=bytes;
        put(bad,offset,MAXDWORD);
        assert(!decode(bad,a));
    }
    assert(!decode(sample(true),a));
    auto noEnd=bytes;
    memset(noEnd.data()+first+sizeof(PERF_INSTANCE_HEADER),'a',inst-sizeof(PERF_INSTANCE_HEADER));
    assert(!decode(noEnd,a));
    auto invalid=bytes;put(invalid,first+sizeof(PERF_INSTANCE_HEADER),L'S');
    assert(!decode(invalid,a));
    assert(a.cells.size()==1&&a.cells.at(instanceName).time==1000000);
    a.tick=15000;b=a;
    b.tick+=1000;b.stamp+=10000000;
    b.cells.at(instanceName).time+=2500000;
    b.cells[L"new instance"]={5000000,8};
    a.cells[L"exited instance"]={7000000,9};
    auto values=[&](){
        std::vector<double> results;
        compare(a,b,[&](auto& id,double v){assert(id==instanceName);results.push_back(v);});
        return results;
    };
    assert(values()==std::vector<double>{25.});
    b.cells.at(instanceName).instance++;
    assert(values().empty());
    b.cells.at(instanceName).instance--;
    b.cells.at(instanceName).time=10;assert(values().empty());
    b.cells.at(instanceName).time=a.cells.at(instanceName).time;assert(values()==std::vector<double>{0.});
    b.cells.at(instanceName).time+=10000002;assert(values()==std::vector<double>{100.});
    b.tick=a.tick+10;b.stamp=a.stamp+100000;assert(values().empty());
    b.tick=a.tick+2000;b.stamp=a.stamp+10000000;assert(values().empty());
    b.stamp=a.stamp-3;assert(values().empty());
    b.stamp=a.stamp;assert(values().empty());
    Probe meter;
    meter.close=finished;meter.fetch=expand;meter.handle=GetCurrentProcess();
    assert(meter.sample(meter.previous)&&requests==2&&meter.previous.cells.size()==1);
    meter.fetch=excessive;
    assert(!meter.read([](auto&,double){assert(false);})&&!meter.handle&&meter.buffer.empty());
    assert(closed==1&&requests==3);
    meter.reset();assert(closed==1);
    Probe absent;
    absent.fetch=nullptr;
    assert(!absent.start());
    std::cout<<"PASS GPU blocks, provider loss, growth, new and exited instances, reset, clock correction and peaks\n";
}
ULONGLONG committed(){
    PROCESS_MEMORY_COUNTERS_EX c{};c.cb=sizeof(c);
    assert(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c),sizeof(c)));
    return c.PrivateUsage;
}
// Compare back-to-back snapshots. The GPU workload can change between
// system calls. Report the differences instead of requiring exact equality.
struct Peak {
    std::map<std::wstring,double> nodes;
    DWORD count{};
    double peak{};
    void take(const std::wstring& id,double value){
        auto pos=id.find(L"_luid");
        if(pos==std::wstring::npos||!std::isfinite(value)||value<0||value>100)return;
        ++count;
        auto key=id.substr(pos,id.find(L"_engtype_",pos)-pos);
        peak=std::max(peak,std::min(100.,nodes[key]+=value));
    }
};
int parity(){
    struct Reader {
        PDH_HQUERY query{};
        ~Reader(){if(query)PdhCloseQuery(query);}
    } pdh;
    PDH_HCOUNTER counter{};
    Probe native;
    if(PdhOpenQueryW(nullptr,0,&pdh.query)||PdhAddEnglishCounterW(pdh.query,
       L"\\GPU Engine(*)\\Utilization Percentage",0,&counter)||!native.start()||
       PdhCollectQueryData(pdh.query)){
        std::cerr<<"Comparison requires GPU Engine data from both readers.\n";
        return 2;
    }
    for(int pass=0;pass<35;++pass){
        Sleep(427);
        Peak a,b;
        if(!native.read([&](const auto& key,double v){a.take(key,v);})||PdhCollectQueryData(pdh.query))return 3;
        DWORD length{},count{};
        PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&length,&count,nullptr);
        if(!length||length>16000000)return 4;
        std::vector<BYTE> buffer(length);
        auto parts=reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buffer.data());
        if(PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&length,&count,parts))return 5;
        for(DWORD k=0;k<count;k++)if(parts[k].szName&&parts[k].FmtValue.CStatus<=1)
            b.take(parts[k].szName,parts[k].FmtValue.doubleValue);
        if(!a.count||!b.count)return 6;
        size_t common{};double maxError{};
        for(const auto& [id,v]:a.nodes){
            auto found=b.nodes.find(id);
            if(found==b.nodes.end())continue;
            ++common;
            maxError=std::max(maxError,std::abs(v-found->second));
        }
        std::cout<<sampler::J{{"n",pass},{"direct",a.peak},{"pdh",b.peak},{"directCount",a.count},
            {"pdhCount",b.count},{"directEngines",a.nodes.size()},{"pdhEngines",b.nodes.size()},
            {"common",common},{"maxEngineGap",maxError}}.dump()<<'\n';
    }
    return 0;
}
int probe(std::string_view mode){
    const auto start=committed();
    sampler::Counters counters(false);
    if(mode=="--probe-legacy")counters.openCatalog();
    const auto loaded=committed();
    auto integer=[](const auto& data,const char* k){return data.contains(k)&&data.at(k).is_number();};
    int gpu=0,cpu=0,disk=0;
    bool before=false;
    for(int n=0;n<7;++n){
        if(n)Sleep(350);
        if(n==3)before=counters.catalog;
        sampler::J data=sampler::J::object();
        counters.read(data,true,n==3&&mode=="--probe-extended");
        if(integer(data,"gpuEngine")){
            auto value=data["gpuEngine"].get<double>();
            assert(value>=0&&value<=100);++gpu;
        }
        if(integer(data,"kernel")&&integer(data,"user"))++cpu;
        if(integer(data,"read")&&integer(data,"write")&&integer(data,"disk"))++disk;
    }
    if(mode!="--probe")assert(counters.catalog);
    const auto stable=committed();
    auto delta=[&](auto current){return (double(current)-double(start))/1048576.;};
    std::cout<<sampler::J{{"probe",mode},{"loadedMiB",delta(loaded)},{"deltaMiB",delta(stable)},
        {"beforeCatalog",before},{"catalog",counters.catalog},{"gpu",gpu},{"cpu",cpu},{"disk",disk}}.dump()<<'\n';
    return 0;
}
}
int main(int argc,char** argv){
    if(argc==1){fixtures();return 0;}
    const std::string_view mode=argv[1];
    if(argc==2&&mode=="--compare")return parity();
    if(argc==2&&(mode=="--probe"||mode=="--probe-legacy"||mode=="--probe-extended"))return probe(mode);
    return 2;
}
