#include "../src/core.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace pulse;
    InventoryCadence scans;
    scans.complete(false,false,1);
    assert(!scans.hadGuests&&scans.next(32000,33000)==92000);
    scans.complete(true,true,2);
    assert(scans.hadGuests&&scans.next(11000,13000)==13000);
    for(auto seconds:{5u,10u,20u,40u,60u,60u,60u}){
        scans.complete(false,false,1);
        assert(scans.hadGuests&&scans.retrySeconds==seconds&&scans.next(9000,500)==9000+seconds*1000);
    }
    scans.complete(true,false,2);assert(!scans.hadGuests&&!scans.retrySeconds);
    scans.complete(false,true,30);assert(scans.hadGuests&&scans.retrySeconds==30);
    scans.complete(true,true,2);assert(!scans.failures);

    assert(utilization({0,0,0},{75,80,20}) == 25);
    assert(utilization({1,1,1},{1,1,11}) == 100);
    assert(!utilization({1,1,1},{1,1,1}));
    assert(!utilization({1,2,0},{0,1,1}));
    assert(!utilization({0,0,0},{90,1,1}));
    const auto names = lines(L"\ufeffExample OS\r\nDemo\n\nDocker\r");
    assert(names.size() == 3 && names[0] == L"Example OS");
    auto list = combine(names, {L"Demo", L"New"});
    assert(list.size() == 4 && list[0].name == L"Demo");
    assert(list[1].running && !list[2].running && !list[3].running);
    assert(combine({}, {}).empty() && lines(L"").empty());
    Pressure p;
    for (int i=0; i<4; ++i) assert(p.update(97,95) == Advice::Normal);
    assert(p.update(25,10) == Advice::Normal);
    for (int i=0; i<5; ++i) p.update(99,95);
    assert(p.update(88,86) == Advice::Both);
    assert(p.update(35,90) == Advice::Memory);
    assert(p.update(15,77) == Advice::Normal);
    assert(p.update(-1,15) == Advice::Unknown);
    std::cout << "Core tests passed\n";
}
