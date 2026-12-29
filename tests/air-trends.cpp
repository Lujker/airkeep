// No event-log access, live registry or process handles. Test numeric retention,
// PID boundaries and the projection of two entirely synthetic XML records.
#include "../src/metrics.hpp"
#include <json.hpp>
#include <cassert>
#include <cmath>
#include <deque>
#include <iostream>
using namespace pulse;
using J=nlohmann::json;
static std::string utf(const std::wstring& label){
    if(label.empty())return {};
    int n=WideCharToMultiByte(CP_UTF8,0,label.data(),int(label.size()),nullptr,0,nullptr,nullptr);
    std::string s(size_t(n),'\0');
    WideCharToMultiByte(CP_UTF8,0,label.data(),int(label.size()),s.data(),n,nullptr,nullptr);
    return s;
}
#include "../src/observation.hpp"
int main(){
    using namespace observation;
    Archive data;
    auto row=[](Minute t){return J::array({t,20,40,nullptr,7,"ignored","private",0,"",0});};
    for(Minute i=12000000;i<12000000+70*1440;++i){
        auto r=row(i);
        if(i%30==5)r[1]=100;
        if(i%30==2)r[2]=80;
        if(i%10==0)r[3]=0;
        data.add(r);data.add(r);
    }
    const auto now=12000000LL+70*1440-1;
    auto packed=data.pack();
    assert(packed.size()==1440&&packed.dump().size()<330000);
    assert(packed.dump().find("private")==std::string::npos);
    for(const auto& part:data.slots){
        assert(part.n==30&&part.cpu==680&&part.ram==1240&&part.vCount==3&&part.vm==0);
        assert(part.maxCpu==100&&part.maxRam==80);
    }
    Archive loaded;
    loaded.load(packed,now);
    assert(loaded.pack()==packed&&!loaded.dirty);
    auto bad=packed;
    bad[0][2]=31;bad[1][10]=123;bad[2][4]=-12;bad[3][6]=1e20;bad[4][3]="X";
    bad[5][4]=99999999999999999LL;bad[6][5]=800;bad[7][0]=now+48;
    loaded.load(bad,now);assert(loaded.dirty&&loaded.slots.size()==1432);
    loaded.add(row(now-90));assert(loaded.slots.back().last==now-90);
    loaded.prune(now+retained);assert(loaded.slots.empty());
    loaded.reset();assert(loaded.pack().empty());
    Activity a;
    Processes tasks;
    tasks.times[7]={11,0};tasks.times[8]={12,0};tasks.times[9]={44,0};tasks.times[10]={55,0};
    tasks.items={{L"Rise.exe",7},{L"CPU.exe",8},{L"Steady.exe",9},{L"vmmemWSL",10},{L"Inaccessible.exe",11}};
    for(int i=0;i<15;++i){
        tasks.items[0].ram=Number(350+i*40)*1048576;
        tasks.items[1].cpu=(i%2)?28.:0.;
        tasks.items[2].cpu=4;
        a.observe(tasks,now+i,7);
    }
    auto report=a.report(now+14);assert(report.at("tracked")==3&&report.at("items").size()==3);
    std::string s=report.dump();
    assert(s.find("rise")!=s.npos&&s.find("bursts")!=s.npos&&s.find("away")!=s.npos);
    assert(a.report(now+16).at("items").empty());
    // Reused PID with same title and a missing sample must start fresh.
    tasks.times[7].first=99;a.observe(tasks,now+15,7);
    assert(a.lives.at(7).rows.size()==1&&a.report(now+15).at("items").size()==2);
    a.observe(tasks,now+17,7);
    assert(a.report(now+17)["items"].empty());
    for(int i=0;i<9;++i){
        tasks.items[0].ram=Number(i==5?4800:330)*1048576;
        tasks.items[1].cpu=i==5?-1:7.;
        a.observe(tasks,now+18+i,0);
    }
    assert(a.report(now+26)["items"].empty());
    for(unsigned i=20;i<5020;i++){
        tasks.times[i]={i,0};
        tasks.items.push_back({L"Task.exe",i,1,1000,10});
    }
    a.observe(tasks,now+27,0);
    assert(a.lives.size()==512&&a.skipped==4491);
    a.clear();assert(a.lives.empty());
    const std::wstring stamp=L"<TimeCreated SystemTime='2026-04-04T22:43:02.3210000Z'/>";
    auto hang=incident(stamp+LR"(<Data Name="AppName">D:\Private\demo.exe</Data><Data Name="Command">omit</Data>)",false);
    assert(incident(stamp+L"<Data Name='AppName'>Текст.exe</Data>",false).at("app")=="Текст.exe");
    assert(hang.at("app")=="demo.exe"&&hang.size()==2&&hang.at("time")=="2026-04-04T22:43:02Z");
    auto start=stamp+L"<Data Name='Name'>Example.exe</Data><Data Name='TotalTime'>7000</Data>";
    assert(incident(start,true).is_null());
    assert(incident(start+L"<Data Name='DegradationTime'>8000</Data>",true).is_null());
    assert(incident(stamp+L"<Data Name='AppName'>D:\\bad&lt;word.exe</Data>",false).is_null());
    assert(incident(start+L"<Data Name='DegradationTime'>5000</Data>",true).at("extra")==5000);
    std::cout<<"PASS 70 days, missing vs zero, corrupt, rewind, 5000 processes, spikes, birth tokens, incident whitelist\n";
}
