#include <windows.h>
#include <winsvc.h>
#include <utility>
#include <cassert>
#include <cstdio>
#include "../src/startup_change.hpp"
// All writes are to a pair in this process. No manager, broker or registry access.
int main(){
    DWORD mode=3;bool delay=false;
    int mutations=0;
    auto read=[&]{return std::pair(mode,delay);};
    auto change=[&](DWORD m)->DWORD{++mutations;mode=m;return 0;};
    auto defer=[&](bool on)->DWORD{++mutations;delay=on;return 0;};
    auto fail=[](bool)->DWORD{return ERROR_ACCESS_DENIED;};
    assert(updateStartMode(2,false,2,true,read,change,defer)==ERROR_REVISION_MISMATCH);
    assert(updateStartMode(3,false,4,true,read,change,defer)==ERROR_INVALID_PARAMETER);
    assert(!mutations);
    assert(updateStartMode(3,false,2,true,read,change,fail)==ERROR_ACCESS_DENIED);
    assert(mode==3&&mutations==2);
    assert(updateStartMode(3,false,2,true,read,change,defer)==ERROR_SUCCESS&&mode==2&&delay);
    assert(updateStartMode(2,false,3,false,read,change,defer)==ERROR_REVISION_MISMATCH);
    assert(mode==2&&delay);
    assert(updateStartMode(2,true,2,false,read,change,defer)==ERROR_SUCCESS&&!delay);
    assert(updateStartMode(2,false,3,false,read,change,defer)==ERROR_SUCCESS&&mode==3);
    auto concurrent=[&](bool)->DWORD{mode=4;return ERROR_WRITE_FAULT;};
    assert(updateStartMode(3,false,2,true,read,change,concurrent)==ERROR_PARTIAL_COPY&&mode==4);
    puts("Service startup transaction: rollback, stale state, delay and concurrent edit passed");
}
