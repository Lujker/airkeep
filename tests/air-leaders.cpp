// Compare the previous stable full sorts and the bounded leaders in isolation.
#include "../src/metrics.hpp"
#include <cassert>
#include <chrono>
#include <iostream>

using namespace pulse;
static auto reference(const Processes& data,bool cpu,bool omit){
    std::map<std::wstring,size_t> index;
    std::vector<App> result;
    for(const auto& item:data.items){
        if(omit&&(item.name.empty()||!_wcsicmp(item.name.c_str(),L"vmmemWSL")||!_wcsicmp(item.name.c_str(),L"vmmem")))continue;
        auto [it,first]=index.emplace(item.name,result.size());
        if(first){result.push_back(item);continue;}
        auto& dst=result[it->second];
        dst.count++;
        dst.ram+=item.ram;
        if(item.cpu>=0)dst.cpu=std::max(0.,dst.cpu)+item.cpu;
    }
    std::stable_sort(result.begin(),result.end(),[cpu](const App& a,const App& b){
        return cpu&&a.cpu!=b.cpu?a.cpu>b.cpu:a.ram>b.ram;
    });
    return result;
}

int main(){
    using clock=std::chrono::steady_clock;
    for(DWORD n:{0u,1u,20u,400u,6000u,30000u}){
        Processes set;
        for(DWORD i=0;i<n;++i){
            auto title=i==7?L"VmMemWSL":i==8?L"vmmem":i==9?L"":L"application-"+std::to_wstring((i*179)%(1+n/2));
            set.items.push_back({title,i,1,(i*672)%666,double(int(i%15)-2)});
        }
        for(bool omit:{true,false}){
            const auto start=clock::now();
            std::array expected={reference(set,false,omit),reference(set,true,omit)};
            const auto mid=clock::now();
            auto actual=set.leaders(4,omit);
            const auto end=clock::now();
            if(n>=400&&!omit)std::cout<<n<<" items: two full rankings "<<std::chrono::duration<double,std::micro>(mid-start).count()
                <<" us, two short lists "<<std::chrono::duration<double,std::micro>(end-mid).count()<<" us\n";
            for(size_t limit:{0u,1u,3u,4u}){
                actual=set.leaders(limit,omit);
                for(size_t k=0;k<2;k++){
                    assert(actual[k].size()==std::min(limit,expected[k].size()));
                    for(size_t i=0;i<actual[k].size();i++){
                        auto& a=actual[k][i];auto& r=expected[k][i];
                        assert(a.pid==r.pid&&a.ram==r.ram&&a.cpu==r.cpu&&a.count==r.count&&a.name==r.name);
                    }
                }
            }
        }
    }
    std::cout<<"PASS bounded grouped readings, VM filter, CPU gaps and stable ties\n";
}
