// Dashboard demand only. Leases, automation, telemetry retention, tray tiles
// and manual actions have their own clocks. Never throttle those clocks.
struct DashboardCadence {
    int mode=0;
    ULONGLONG touched=0;
    bool reporting=false;
    int lastPeriod=0;
    bool battery=false;
    ULONGLONG checkPower=0;
    void power(ULONGLONG now){
        if(mode!=1&&mode!=2){battery=false;checkPower=0;return;}
        if(now<checkPower)return;
        checkPower=now+15000;
        SYSTEM_POWER_STATUS status{};
        battery=GetSystemPowerStatus(&status)&&status.ACLineStatus==0;
    }
    bool lastIdle=false;
    struct Cost {
        struct Row {int cpu,privateMiB,workingMiB;};
        std::deque<Row> rows;
        void add(Row r){
            if(rows.size()>=60)rows.pop_front();
            rows.push_back(r);
        }
        J status()const{
            auto n=rows.size();
            if(!n)return nullptr;
            double cpu{},priv{},working{};
            for(auto& row:rows){cpu+=row.cpu;priv+=row.privateMiB;working+=row.workingMiB;}
            auto count=double(n);
            return {{"n",n},{"cpu",std::round(cpu/count)/100.},{"private",std::round(priv/count)},{"working",std::round(working/count)}};
        }
    };
    Cost records[8];
    int previous=-1;
    bool idle(ULONGLONG now)const{
        return (mode==1||mode==2)&&touched&&now>=touched&&now-touched>=(battery?10000u:30000u);
    }
    void engage(ULONGLONG now){touched=now;}
    void select(int value,ULONGLONG now){
        if(mode!=value||!touched){
            mode=std::clamp(value,0,3);previous=-1;engage(now);
        }
    }
    int period(int manual,ULONGLONG now)const{
        switch(mode){
        case 1:return idle(now)?10:5;
        case 2:return idle(now)?5:2;
        case 3:return 1;
        default:return manual;
        }
    }
    int passive(int base,ULONGLONG now)const{
        if(base<=0)return 0;
        if(mode==1)return base*(idle(now)?3:2);
        return idle(now)?base*2:base;
    }
    // Never attribute an interval crossing a visibility or policy change.
    void sampleCost(bool foreground,bool comparable,int cpu,int priv,int working){
        int slotId=comparable?2*mode+int(foreground):-1;
        if(slotId>=0&&slotId==previous&&cpu>=0&&priv>=0&&working>=0)records[slotId].add({cpu,priv,working});
        previous=slotId;
    }
    J costs()const{
        auto result=J::array();
        for(const auto& record:records)result.push_back(record.status());
        return result;
    }
} cadence;
