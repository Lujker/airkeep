// A late renderer reply never authorizes disposal. Run on the same STA as the
// controller, recheck the host and refuse the release on silence or navigation.
struct IdleView {
    static constexpr ULONGLONG repeat=60000,lease=4000;
    ULONGLONG delay=300000;
    ULONGLONG due{},until{};
    DWORD ticket{};
    int top{};
    bool allowed=false,parked=false,restoring=false;
    void cancel(){due=until=0;}
    void configure(bool enabled,int minutes){
        // Shortening a delay never completes an old countdown or vote.
        const auto nextDelay=(minutes==1||minutes==15?minutes:5)*60000ull;
        if(allowed!=enabled||delay!=nextDelay||!enabled)cancel();
        allowed=enabled;delay=nextDelay;
    }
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

// The window close button and Alt+F4 use the same path. A late reply,
// an old dialog or a new renderer must never discard a newer draft.
struct CloseReview {
    enum class Action { Stay, Minimize, Release };
    DWORD ticket{};
    ULONGLONG until{};
    bool reviewing=false;
    void reset(){until=0;reviewing=false;}
    bool timeOut(ULONGLONG now){
        if(!until||now<until)return false;
        reset();return true;
    }
    DWORD ask(ULONGLONG now){
        reset();
        if(++ticket==0)++ticket;
        until=now+3000;
        return ticket;
    }
    Action reply(ULONGLONG now,DWORD id,const std::string& code){
        if(!id||id!=ticket||(!until&&!reviewing))return Action::Stay;
        if(timeOut(now))return Action::Minimize;
        if(code=="review"&&!reviewing){
            until=0;reviewing=true;return Action::Stay;
        }
        const bool ok=reviewing?code=="discard":code=="clean";
        reset();
        if(code=="minimize")return Action::Minimize;
        return ok?Action::Release:Action::Stay;
    }
};
