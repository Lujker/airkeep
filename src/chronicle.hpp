// Typed observations. No command, output, message body, window title, file
// path or endpoint can be passed as an event detail. Only existing scans feed it.
namespace chronicle {
constexpr auto journalKey=L"HistoryEvents.v1",keepKey=L"HistoryRetention.v1";
constexpr int capacities[]={300,1000,2200},days[]={1,7,30};
constexpr long long day=86400000;
enum Source { OS, Guest, Engine, Service, Flow, Pressure, Update, Pulse, SourceCount };
enum State { Started, Stopped, Failed, Recovered, Completed, Cancelled, High, Ready, Reset, StateCount };
struct Event {
    long long at{};
    int src{},state{};
    string target,host;
    int count=1;
    J pack()const{return J::array({at,src,state,target,host,count});}
    bool valid(long long clock)const{
        auto label=[](const string& text){return text.size()<=192&&text.find_first_of("\r\n\t")==string::npos&&text.find('\0')==string::npos;};
        return at>0&&at<=clock&&src>=0&&src<SourceCount&&state>=0&&state<StateCount&&
            label(target)&&label(host)&&count>0&&count<=1000000;
    }
    static Event decode(const J& row){
        if(!row.is_array()||row.size()!=6||!row[0].is_number_integer()||!row[1].is_number_integer()||
           !row[2].is_number_integer()||!row[3].is_string()||!row[4].is_string()||!row[5].is_number_integer())return {};
        return {row[0].get<long long>(),row[1].get<int>(),row[2].get<int>(),row[3].get<string>(),row[4].get<string>(),row[5].get<int>()};
    }
};
struct Book {
    std::deque<Event> rows;
    int retention=1;
    bool enabled=false,dirty=false;
    void prune(long long now){
        auto cutoff=now-days[retention]*day;
        while(!rows.empty()&&(rows.front().at<=cutoff||rows.size()>size_t(capacities[retention]))){rows.pop_front();dirty=true;}
        while(!rows.empty()&&rows.back().at>now){rows.pop_back();dirty=true;}
    }
    void append(Event event){
        if(!enabled||!event.valid(event.at))return;
        prune(event.at);
        for(auto it=rows.rbegin();it!=rows.rend()&&it->at>=event.at-750;it++)
            if(it->src==event.src&&it->state==event.state&&it->target==event.target&&it->host==event.host)return;
        rows.push_back(std::move(event));prune(rows.back().at);dirty=true;
    }
    void read(const J& data,long long now){
        rows.clear();dirty=false;
        if(!data.is_array())return;
        for(auto& row:data){
            auto e=Event::decode(row);
            if(!e.valid(now)||e.at<=now-days[retention]*day||(!rows.empty()&&e.at<rows.back().at)){dirty=true;continue;}
            if(!rows.empty()&&e.at==rows.back().at&&row==rows.back().pack()){dirty=true;continue;}
            rows.push_back(std::move(e));
        }
        prune(now);
    }
    J payload()const{
        J encoded=J::array();
        for(auto& row:rows)encoded.push_back(row.pack());
        return encoded;
    }
    wstring encode(){
        auto data=dump(payload());
        while(data.size()>300000&&!rows.empty()){
            rows.erase(rows.begin(),rows.begin()+std::max<size_t>(1,rows.size()/8));
            data=dump(payload());
        }
        return data;
    }
    void clear(){rows.clear();dirty=true;}
} book;
using Sink=void(*)(const Event&);
Sink sink=nullptr;
void emit(Source source,State state,const string& target={},const string& host={},int count=1){
    Event event{graphs::now(),source,state,target,host,count};
    if(!event.valid(event.at))return;
    if(sink)sink(event);
    if(book.enabled)book.append(std::move(event));
}
// Successful routine checks are only relevant to an already open incident.
void outcome(Source source,bool ok,const string& target,const string& host){
    if(!ok){emit(source,Failed,target,host);return;}
    if(sink)sink({graphs::now(),source,Recovered,target,host});
}
std::map<string,std::map<string,int>> serviceStates;
std::map<string,bool> machines;
std::set<string> applications;
long long processAt{};
void resetBaseline(){serviceStates.clear();applications.clear();machines.clear();processAt=0;}
void configure(bool on){
    book.enabled=on;resetBaseline();
}
void init(bool on){
    book.retention=std::clamp(int(setting(keepKey,1)),0,2);
    book.read(load(journalKey,J::array()),graphs::now());
    configure(on);
}
void flush(){
    if(!book.dirty||IsUserAnAdmin())return;
    auto text=book.encode();
    storeText(journalKey,text);
    if(stored(journalKey)==text)book.dirty=false;
}
void observeGuests(){
    if((!book.enabled&&!sink)||!inventory.known)return;
    std::map<string,bool> next;
    for(auto& d:inventory.entries){
        auto name=utf(d.name);next[name]=d.running;
        auto found=machines.find(name);
        if(found!=machines.end()&&found->second!=d.running)
            emit(!_wcsicmp(d.name.c_str(),L"docker-desktop")?Engine:Guest,d.running?Started:Stopped,name,name);
        if(!d.running)serviceStates.erase(name);
    }
    machines.swap(next);
}
void observeServices(const string& host,const J& list){
    if((!book.enabled&&!sink)||!list.is_array())return;
    auto& previous=serviceStates[host];
    std::map<string,int> newStates;
    for(auto& row:list){
        if(!row.is_object()||!row.contains("id")||!row.at("id").is_string()||!row.contains("state"))continue;
        string id=row.at("id");
        int status=-1;
        if(host.empty()&&row.at("state").is_number_integer()){
            int raw=row.at("state");
            if(raw==SERVICE_RUNNING)status=1;
            if(raw==SERVICE_STOPPED)status=row.value("exit",0u)?2:0;
        }else if(!host.empty()&&row.at("state").is_string()){
            auto raw=row.at("state").get<string>();
            if(raw=="active")status=1;
            if(raw=="inactive")status=0;
            if(raw=="failed")status=2;
        }
        auto old=previous.find(id);
        if(status<0){if(old!=previous.end())newStates[id]=old->second;continue;}
        newStates[id]=status;
        if(old==previous.end()||old->second==status)continue;
        // An intentional stop is not a service failure.
        emit(Service,status==2?Failed:status==1?(old->second==2?Recovered:Started):Stopped,id,host);
    }
    previous.swap(newStates);
}
void observeProcesses(const J& list,long long now){
    if(!book.enabled||!list.is_array())return;
    std::set<string> next;
    for(auto& row:list){
        auto id=row.value("id","");
        if(!id.empty()&&!id.ends_with("-0"))next.insert(std::move(id));
    }
    if(processAt&&now>=processAt&&now-processAt<=20000&&!next.empty()&&!applications.empty()){
        int starts=0,stops=0;
        for(auto& id:next)if(!applications.contains(id))++starts;
        for(auto& id:applications)if(!next.contains(id))++stops;
        if(starts)emit(OS,Started,"","",starts);
        if(stops)emit(OS,Stopped,"","",stops);
    }
    applications.swap(next);processAt=now;
}
}
