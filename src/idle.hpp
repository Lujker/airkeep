// A late renderer reply never authorizes disposal. Run on the same STA as the
// controller, recheck the host and refuse the release on silence or navigation.
struct IdleView {
    static constexpr ULONGLONG delay=300000,repeat=60000,lease=4000;
    ULONGLONG due{},until{};
    DWORD ticket{};
    int top{};
    bool allowed=false,parked=false,restoring=false;
    void cancel(){due=until=0;}
    DWORD ask(ULONGLONG now,bool eligible){
        if(!allowed||!eligible||parked||restoring){cancel();return 0;}
        if(!due)due=now+delay;
        if(now<due)return 0;
        due=now+repeat;until=now+lease;
        if(++ticket==0)++ticket;
        return ticket;
    }
    bool accept(ULONGLONG now,DWORD id,bool clean,bool eligible){
        if(!until||id!=ticket)return false;
        const bool valid=now<until&&allowed&&!parked&&!restoring&&eligible&&clean;
        until=0;
        return valid;
    }
};
