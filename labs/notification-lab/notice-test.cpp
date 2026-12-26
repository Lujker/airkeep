#include "notice-state.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <vector>
#include <algorithm>

int main(){
    using namespace notice_lab;
    Session s;
    assert(!s.startRead(true));auto r=s.request();assert(!s.allow(r,false)&&!s.allow(r,true));
    auto n=s.request();assert(s.allow(n,true)&&s.startRead(true));
    Batch first;unsigned inspections=0;
    auto inspect=[&]{++inspections;return true;};
    first.accept(false,{10,1},inspect);
    first.accept(true,{10,1},inspect);
    first.accept(true,{10,1},inspect);
    assert(inspections==1&&first.text==1&&first.created==1);
    assert(!s.startRead(true)&&s.again);
    assert(s.deliver(n,true,first)&&s.added==1&&!s.gone&&s.again);
    assert(s.startRead(true)&&!s.again);
    assert(s.deliver(n,true,first)&&!s.added&&!s.gone);
    Batch second;second.accept(true,{10,2},[]{return false;});
    assert(s.startRead(true)&&s.deliver(n,true,second)&&s.added==1&&s.gone==1&&s.last.text==0);
    assert(s.startRead(true)&&!s.deliver(n,false,second)&&!s.reads&&s.last.seen.empty());
    auto now=s.request();assert(s.allow(now,true)&&s.startRead(true));
    assert(!s.deliver(n,true,first)&&s.reading&&s.active);
    s.stop();assert(!s.deliver(now,true,second)&&s.last.seen.empty());
    Session restart;assert(!restart.active&&!restart.reads);
    n=s.request();assert(s.allow(n,true));
    std::vector<double> times;
    for(int i=0;i<1000;i++){
        auto begin=std::chrono::steady_clock::now();
        Batch data;inspections=0;assert(s.startRead(true));
        for(unsigned j=0;j<400;j++)data.accept(j%3==0,{j,i},inspect);
        assert(s.deliver(n,true,std::move(data)));
        assert(s.last.seen.size()==32&&inspections==32&&s.last.text==32);
        times.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count());
    }
    std::sort(times.begin(),times.end());
    std::cout<<"Opt-in, overlap, denial, duplicates, missed updates, revoke, restart and own-package filter passed. 400 rows, p95 us "<<times[949]<<std::endl;
}