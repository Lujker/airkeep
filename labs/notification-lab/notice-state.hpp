#pragma once
#include <set>
#include <utility>
#include <cstdint>

namespace notice_lab {
using Identity=std::pair<std::uint32_t,std::int64_t>;
// Only the lab's own package can contribute, never names or message text.
struct Batch {
    std::set<Identity> seen;
    unsigned text{},created{};
    template<class Inspect>
    void accept(bool ours,Identity id,Inspect inspect){
        if(!ours||seen.size()>=32||!seen.insert(id).second)return;
        if(inspect())++text;
        if(id.second>0)++created;
    }
};
struct Session {
    unsigned generation{},reads{},added{},gone{};
    bool active{},reading{},again{};
    Batch last;
    void stop(){
        ++generation;
        active=reading=again=false;
        last={};reads=added=gone=0;
    }
    unsigned request(){stop();return generation;}
    bool allow(unsigned token,bool enabled){
        if(token!=generation||active)return false;
        if(!enabled){stop();return false;}
        active=true;return true;
    }
    bool startRead(bool allowed){
        if(!active||!allowed){stop();return false;}
        if(reading){again=true;return false;}
        reading=true;again=false;return true;
    }
    bool deliver(unsigned token,bool allowed,Batch data){
        if(token!=generation||!reading||!active)return false;
        if(!allowed){stop();return false;}
        reading=false;added=gone=0;
        for(auto& id:last.seen)if(!data.seen.contains(id))++gone;
        for(auto& id:data.seen)if(!last.seen.contains(id))++added;
        ++reads;last=std::move(data);return true;
    }
};
}
