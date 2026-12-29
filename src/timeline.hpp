// Optional minute samples and half-hour peaks. Never record command lines or paths.
namespace timeline {
constexpr auto keyName=L"Insights.v1",enabledName=L"RecordInsights";
bool enabled=false,dirty=false,loaded=false;
ULONGLONG nextSample{},nextFlush{};
J entries=J::array();
constexpr auto aggregateKey=L"Airkeep.HalfHours.v1";
observation::Archive totals;
observation::Activity activity;
long long minute(){return (static_cast<long long>(Runtime::clockSeconds())-11644473600LL)/60;}
bool valid(const J& row){
    if(!row.is_array()||row.size()!=10)return false;
    for(int k=0;k<10;++k){
        if(k==5||k==6||k==8){if(!row.at(k).is_string()||row.at(k).get_ref<const string&>().size()>192)return false;}
        else if((k==3||k==4)&&row.at(k).is_null())continue;
        else if(!row.at(k).is_number_integer()||row.at(k)<0||row.at(k)>1000000000000LL)return false;
    }
    return row[1]<=100&&row[2]<=100;
}
void prune(J& items,long long now){
    // Retain full minute detail for two hours and the highest RAM observation in each older half hour.
    if(!items.is_array()){items=J::array();return;}
    auto& a=items.get_ref<J::array_t&>();
    size_t cursor=0;
    long long previous=-1;
    for(size_t pos=0;pos<a.size();++pos){
        auto& row=a[pos];
        if(!valid(row))continue;
        long long t=row[0];
        if(t<=now-43200||t>now||t<previous)continue;
        if(cursor&&(t==previous||(t<=now-120&&t/30==previous/30))){
            if(row[2]>=a[cursor-1][2])a[cursor-1]=std::move(row);
        }else{
            if(cursor!=pos)a[cursor]=std::move(row);
            ++cursor;
        }
        previous=t;
    }
    a.resize(cursor);
}
void init(){
    if(loaded)return;
    enabled=setting(enabledName,0)==1;
    chronicle::init(enabled);
    entries=load(keyName,J::array());prune(entries,minute());
    totals.load(load(aggregateKey,J::array()),minute());
    loaded=true;
}
void flush(){
    chronicle::flush();
    if(IsUserAnAdmin())return;
    if(totals.dirty){
        auto text=dump(totals.pack());
        storeText(aggregateKey,text);
        if(stored(aggregateKey)==text)totals.dirty=false;
    }
    if(!dirty)return;
    auto dataText=dump(entries);
    while(dataText.size()>430000&&entries.size()>1){
        entries.erase(entries.begin(),entries.begin()+std::max<size_t>(1,entries.size()/10));
        dataText=dump(entries);
    }
    storeText(keyName,dataText);
    if(stored(keyName)==dataText)dirty=false;
}
void publish(){
    init();
    auto& book=chronicle::book;book.prune(graphs::now());
    totals.prune(minute());
    send({{"timeline",{{"enabled",enabled},{"samples",entries},{"buckets",totals.pack()},{"now",minute()},{"pending",dirty||book.dirty||totals.dirty},
        {"retention",book.retention},{"events",book.payload()}}}});
}
void update(ULONGLONG now){
    chronicle::observeGuests();
    const auto at=minute();
    if(sample.vm&&!processes.items.empty()&&activity.last!=at&&
       ((enabled&&now>=nextSample)||(primary.visible()&&!primary.freeze&&view==9&&!primary.diagnosticScope))){
        DWORD foreground{};
        if(auto h=GetForegroundWindow())GetWindowThreadProcessId(h,&foreground);
        activity.observe(processes,at,foreground);
    }else if(activity.last&&(at<activity.last||at-activity.last>1))activity.clear();
    if(now>=nextFlush){
        totals.prune(at);
        auto count=entries.size();
        if(count&&(!valid(entries.front())||entries.front()[0]<=at-43200||entries.back()[0]>at)){
            prune(entries,at);dirty|=count!=entries.size();
        }
        chronicle::book.prune(graphs::now());
        if(!enabled||now<nextSample||sample.memory<0||sample.cpu<0){flush();nextFlush=now+60000;}
    }
    if(!enabled||now<nextSample||sample.memory<0||sample.cpu<0)return;
    nextSample=now+60000;
    auto [ram,cpu]=processes.leaders(1,false);
    auto label=[](const wstring& name){
        auto s=utf(name);
        return s.size()<=192?s:string("…");
    };
    auto t=minute();
    entries.push_back(J::array({t,sample.cpu,sample.memory,sample.vm?J(*sample.vm/1048576):J(nullptr),
        sample.network?J((sample.network->up+sample.network->down)/1024):J(nullptr),label(modes::title(modes::active())),
        ram.empty()?"":label(ram[0].name),ram.empty()?0:ram[0].ram/1048576,
        cpu.empty()||cpu[0].cpu<0?"":label(cpu[0].name),cpu.empty()?0:std::max(0,int(cpu[0].cpu))}));
    if(valid(entries.back()))totals.add(entries.back());
    prune(entries,t);dirty=true;
    if(now>=nextFlush){flush();nextFlush=now+60000;}
    if(primary.visible()&&view==9&&primary.timelineVisible)publish();
}
void handle(const J& req){
    init();auto op=req.at("op");
    if(op=="clear"){
        if(!approve(tr(L"Clear saved resource history?",L"Очистить сохранённую историю нагрузки?")))return;
        storeText(keyName,L"[]");center::require(stored(keyName)==L"[]");
        entries=J::array();dirty=false;nextSample=GetTickCount64()+60000;
        activity.clear();totals.reset();flush();
        center::require(!totals.dirty);
        chronicle::book.clear();chronicle::resetBaseline();chronicle::flush();
        center::require(!chronicle::book.dirty);
    }else if(op=="retention"){
        int choice=req.at("value").get<int>();
        center::require(choice>=0&&choice<=2);
        auto& book=chronicle::book;
        if(choice<book.retention&&!book.rows.empty()&&!approve(tr(L"Shorten event retention and remove older events?",L"Сократить срок хранения и удалить старые события?")))return;
        remember(chronicle::keepKey,choice);center::require(setting(chronicle::keepKey,9)==DWORD(choice));
        book.retention=choice;book.prune(graphs::now());chronicle::flush();
    }else if(op=="enable"){
        bool on=req.at("value").get<bool>();
        remember(enabledName,on?1:0);center::require(setting(enabledName,0)==DWORD(on));
        enabled=on;chronicle::configure(on);
        if(on)nextSample=0;else{activity.clear();flush();}
    }
    publish();
}
}
void historyTick(){timeline::update(GetTickCount64());}
bool needsRanking(){
    timeline::init();
    return (primary.visible()&&!primary.freeze&&((view==9&&!primary.diagnosticScope)||(view==4&&previewTile>=0)))||(timeline::enabled&&GetTickCount64()+3500>=timeline::nextSample);
}
