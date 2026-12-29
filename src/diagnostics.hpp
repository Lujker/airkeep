// An in-memory view of the last 15 minutes. Values are measurements, not
// promises of savings. A long gap or an unavailable counter breaks continuity.
namespace diagnosis {
constexpr ULONGLONG period=900000,gap=15000;
struct PressureWindow {
    ULONGLONG since{},last{};
    int limit{},duration{};
    bool high{},tracking{},seen{};
    bool observe(ULONGLONG now,int ram,int threshold,int seconds){
        if(!seen||now<last||now-last>gap||limit!=threshold||duration!=seconds||ram<0||ram>100){
            since=0;high=tracking=false;
        }
        seen=true;limit=threshold;duration=seconds;last=now;
        if(ram<threshold||ram>100){tracking=false;since=0;if(ram<=threshold-5)high=false;}
        else if(!tracking){since=now;tracking=true;}
        else if(now-since>=1000ull*seconds)high=true;
        return high;
    }
};
struct Point {
    ULONGLONG t{};
    int ram=-1,cpu=-1,free=-1,vm=-1,pulse=-1,commit=-1;
    int appCpu=-1; // hundredths of total machine CPU
    int cost=-1; // microseconds spent on the base reading
};
struct Signal {
    int threshold=85,duration=60,cooldown=900;
    bool valid()const{return threshold>=50&&threshold<=99&&duration>=10&&duration<=600&&cooldown>=60&&cooldown<=3600;}
};
struct Observation {
    ULONGLONG covered{},longest{},above{},longestSegment{},current{},span{};
    int gaps{},missing{},valid{},cycles{},eligible{},peak=-1,minimum=-1,first=-1,latest=-1;
    bool ongoing{};
    J json(const Signal& settings)const{
        return {{"threshold",settings.threshold},{"duration",settings.duration},{"cooldown",settings.cooldown},
            {"points",valid},{"gaps",gaps},{"missing",missing},{"seconds",span/1000},{"covered",covered/1000},
            {"longest",longest/1000},{"continuous",longestSegment/1000},{"above",above/1000},{"current",current/1000},
            {"sufficient",longestSegment>=uint64_t(settings.duration)*1000},
            {"episodes",cycles},{"eligible",eligible},{"suppressed",cycles-eligible},
            {"peak",peak},{"min",minimum},{"first",first},{"latest",latest},{"ongoing",ongoing}};
    }
};
template<class Series,class Read>
Observation project(const Series& series,const Signal& settings,Read read){
    Observation o;
    if(series.empty()||!settings.valid())return o;
    PressureWindow win;
    ULONGLONG segment{},previous{},nextReady{};
    bool valid=false,started=false;
    for(const auto& item:series){
        const int v=read(item);
        auto now=item.t;
        if(started&&now<=previous)continue;
        bool lost=started&&now-previous>gap;
        bool ok=v>=0&&v<=100;
        if(lost||(!ok&&valid))++o.gaps;
        bool continuous=!lost&&valid&&ok;
        if(continuous){
            o.covered+=now-previous;
            if(v>=settings.threshold&&o.latest>=settings.threshold)o.above+=now-previous;
        }else segment=now;
        if(ok){
            if(!o.valid)o.first=v;
            ++o.valid;
            o.longestSegment=std::max(o.longestSegment,now-segment);
            o.peak=std::max(o.peak,v);
            o.minimum=o.minimum<0?v:std::min(o.minimum,v);
        }else ++o.missing;
        const bool active=win.observe(now,v,settings.threshold,settings.duration);
        if(active&&!o.ongoing){
            ++o.cycles;
            if(now>=nextReady){
                ++o.eligible;
                nextReady=now+1000ull*settings.cooldown;
            }
        }
        o.current=win.tracking?now-win.since:0;
        o.longest=std::max(o.longest,o.current);
        o.ongoing=active;o.latest=ok?v:-1;valid=ok;
        previous=now;started=true;
    }
    o.span=previous>=series.front().t?previous-series.front().t:0;
    return o;
}
struct Trace {
    std::deque<Point> rows;
    void append(Point entry){
        if(!rows.empty()&&entry.t<rows.back().t)rows.clear();
        if(!rows.empty()&&entry.t==rows.back().t)rows.pop_back();
        while(!rows.empty()&&(entry.t-rows.front().t>period||rows.size()>=301))rows.pop_front();
        rows.push_back(entry);
    }
    J plot()const{
        J list=J::array();
        for(auto& row:rows)list.push_back(J::array({rows.back().t-row.t,row.ram,row.cpu,row.free,row.vm,row.pulse,row.commit,row.appCpu,row.cost}));
        return list;
    }
    J report(const Signal& rule)const{
        auto ram=project(rows,rule,[](auto& p){return p.ram;});
        const Signal load{85,30,900};
        auto cpu=project(rows,load,[](auto& p){return p.cpu;});
        int peakCpu=-1,maxUs=-1,count=0,probes=0,lowest=-1;
        long long time=0,total=0;
        for(auto& p:rows){
            if(p.appCpu>=0){total+=p.appCpu;++count;peakCpu=std::max(peakCpu,p.appCpu);}
            if(p.cost>=0){time+=p.cost;++probes;maxUs=std::max(maxUs,p.cost);}
            if(p.free>=0)lowest=lowest<0?p.free:std::min(lowest,p.free);
        }
        return {{"memory",ram.json(rule)},{"cpu",cpu.json(load)},{"minFree",lowest},
            {"selfAvg",count?double(total)/count/100:-1.0},{"selfPeak",peakCpu<0?-1.:peakCpu/100.},
            {"readUs",probes?time/probes:-1},{"peakUs",maxUs},{"samples",probes}};
    }
} trace;

J figures(const Point& p){
    return {{"free",p.free},{"cpu",p.cpu},{"vm",p.vm},{"pulse",p.pulse},{"appCpu",p.appCpu},{"ram",p.ram}};
}
// Compare equivalent windows, not two convenient individual readings.
// appCpu is in hundredths of one percentage point of machine CPU.
struct CostWindow {
    int count{},cpu=-1,self=-1,spread=-1,memory=-1;
    ULONGLONG span{};
    static int middle(std::vector<int> values){
        if(values.empty())return -1;
        std::sort(values.begin(),values.end());
        auto m=values.size()/2;
        return values.size()%2?values[m]:values[m-1]+(values[m]-values[m-1])/2;
    }
    static CostWindow read(const Trace& samples,ULONGLONG end){
        CostWindow result;
        if(end<30000)return result;
        ULONGLONG first{},last{};
        std::vector<int> total,app,ram;
        for(auto& p:samples.rows){
            if(p.t>end||end-p.t>30000)continue;
            if(p.appCpu<0||p.cpu<0||p.pulse<0||(result.count&&p.t-last>gap))return {};
            if(!result.count)first=p.t;
            ++result.count;
            last=p.t;total.push_back(p.cpu);app.push_back(p.appCpu);ram.push_back(p.pulse);
        }
        result.span=last-first;
        if(result.count>=3&&result.span>=20000){
            result.cpu=middle(total);result.self=middle(app);result.memory=middle(ram);
            for(auto& n:app)n=std::abs(n-result.self);
            result.spread=middle(app);
        }
        return result;
    }
    J value()const{
        return {{"n",count},{"span",span/1000},{"cpu",cpu},{"appCpu",self},{"mad",spread},{"private",memory}};
    }
};
inline J compareCost(CostWindow before,CostWindow after){
    const bool enough=before.self>=0&&after.self>=0;
    const bool mixed=enough&&std::abs(after.cpu-before.cpu)>10;
    int margin=enough?std::max(10,before.spread+after.spread):-1;
    int delta=after.self-before.self;
    const char* status=!enough?"missing":mixed?"mixed":std::abs(delta)<=margin?"similar":delta<0?"lower":"higher";
    return {{"before",before.value()},{"after",after.value()},{"margin",margin},{"status",status}};
}
struct Comparison {
    J impact;
    bool open{};
    Point start{};
    std::array<std::optional<Point>,2> after;
    std::array<bool,2> missed{};
    static constexpr unsigned delays[]={30000,120000};
    void begin(const Point& p){open=true;start=p;missed={};after={};impact=nullptr;}
    void observe(const Point& p,const Trace* observed=nullptr){
        if(!open)return;
        if(p.t<start.t){open=false;return;}
        if(observed&&p.t>=start.t+120000&&impact.is_null())impact=compareCost(
            CostWindow::read(*observed,start.t),CostWindow::read(*observed,start.t+120000));
        for(size_t i=0;i<after.size();++i){
            auto target=start.t+delays[i];
            if(p.t<target||after[i]||missed[i])continue;
            if(p.t-target>gap)missed[i]=true;
            else if(p.ram>=0&&p.free>=0)after[i]=p;
        }
    }
    J state(ULONGLONG now)const{
        if(!open||now<start.t)return J(nullptr);
        auto slots=J::array();
        for(size_t i=0;i<after.size();++i){
            auto& p=after[i];
            bool absent=missed[i]||(!p&&now-start.t>delays[i]+gap);
            slots.push_back({{"seconds",delays[i]/1000},{"missed",absent},
                {"actual",p?J((p->t-start.t)/1000):J(nullptr)},{"point",p?figures(*p):J(nullptr)}});
        }
        return {{"elapsed",(now-start.t)/1000},{"start",figures(start)},{"checks",slots},{"impact",impact}};
    }
} comparison;
struct Trial {
    ULONGLONG until{},serial{};
    int seconds{},index=-1;
    bool requested{},priority{};
    bool active()const{return until!=0;}
    bool begin(ULONGLONG now,int minutes,int pace,int selection=-1){
        if(active()||(minutes!=5&&minutes!=15&&minutes!=30&&minutes!=60))return false;
        if(selection< -1||(selection<0?(pace!=5&&pace!=10):pace!=0))return false;
        until=now+uint64_t(minutes)*60000;seconds=pace;index=selection;++serial;
        return true;
    }
    bool beginPriority(ULONGLONG now,int minutes){
        if(!begin(now,minutes,5))return false;
        seconds=0;priority=true;
        return true;
    }
    bool clear(){
        if(!active())return false;
        priority=false;
        until=0;seconds=0;index=-1;requested=false;++serial;return true;
    }
    int delay(int normal,ULONGLONG now)const{
        return active()&&now<until?std::max(normal,seconds):normal;
    }
    J state(ULONGLONG now)const{
        return {{"active",active()},{"serial",serial},{"seconds",seconds},{"profile",index},{"priority",priority},
            {"left",now<until?(until-now+999)/1000:0}};
    }
} trial;
J detailReport(ULONGLONG now);
J findings();
void measure(ULONGLONG now){
    if(trace.rows.empty()||now-trace.rows.back().t>gap||trace.rows.back().free<0){
        comparison.open=false;return;
    }
    auto at=trace.rows.back();at.t=now;
    comparison.begin(at);
}
void capture(ULONGLONG now);
void share(ULONGLONG now);
void disconnect();
} // namespace diagnosis
