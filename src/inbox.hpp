// Notification feed for a single user session. All changes run on the window
// thread. The event journal, this feed and OS notification history are separate.
namespace letterbox {void refresh(bool force,bool notify);void addTo(J&,bool);bool edit(const J&);}
namespace fly {void privacyChanged();}
namespace mail {
using Event=chronicle::Event;
constexpr auto feedKey=L"PulseInbox.v1";
constexpr int maximumRows=160, maximumPins=20;
enum Delivery { Off, Feed, Both, Banner };
constexpr int agents=chronicle::SourceCount, sourceCount=agents+1;
int localMinute(){SYSTEMTIME st{};GetLocalTime(&st);return st.wHour*60+st.wMinute;}
struct Preferences {
    bool quiet=false,scheduled=false,privateText=false;
    int start=1320,end=420,keep=7;
    // Keep existing opt-in system alerts for rules, memory and updates.
    std::array<int,sourceCount> routes={Feed,Feed,Feed,Feed,Both,Both,Both,Feed,Feed};
    bool muted(int minute)const{
        return quiet||(scheduled&&(start<end?minute>=start&&minute<end:minute>=start||minute<end));
    }
    bool keepMessage(int src)const{return routes.at(src)==Feed||routes.at(src)==Both;}
    bool banner(int src,int minute)const{return routes.at(src)>=Both&&!muted(minute);}
    J pack()const{
        return {{"quiet",quiet},{"scheduled",scheduled},{"start",start},{"end",end},
                {"private",privateText},{"keep",keep},{"routes",routes}};
    }
    bool read(const J& j){
        try{
            Preferences next;
            next.quiet=j.at("quiet").get<bool>();
            next.scheduled=j.at("scheduled").get<bool>();next.privateText=j.at("private").get<bool>();
            next.start=j.at("start").get<int>();next.end=j.at("end").get<int>();next.keep=j.at("keep").get<int>();
            next.routes=j.at("routes").get<decltype(routes)>();
            if(next.pack()!=j||next.start<0||next.end<0||next.start>=1440||next.end>=1440||
               (next.scheduled&&next.start==next.end)||(next.keep!=1&&next.keep!=7&&next.keep!=30))return false;
            for(int v:next.routes)if(v<Off||v>Banner)return false;
            *this=next;return true;
        }catch(...){return false;}
    }
};
// A filtered read acknowledges exactly the revisions the user has seen.
inline bool matchesSeen(const J& request,long long id,long long revision){
    if(!request.contains("entries"))return true;
    const auto& entries=request.at("entries");
    if(!entries.is_object()||entries.size()>maximumRows+80)return false;
    auto it=entries.find(std::to_string(id));
    return it!=entries.end()&&it->is_number_integer()&&*it==revision;
}
inline bool validDelay(int m){
    return m==0||m==15||m==30||m==60||m==120||m==240||m==1440;
}
struct Letter {
    Event event; // timestamp of the most recent occurrence, not its recovery
    long long id{},first{},recovery{},later{};
    bool read=false,pin=false;
    string message;
    long long last()const{return std::max(event.at,recovery);}
    J pack()const{
        return {{"id",id},{"e",event.pack()},{"first",first},{"back",recovery},{"later",later},
                {"read",read},{"pin",pin},{"text",message}};
    }
    bool decode(const J& j,long long now){
        try{
            event=Event::decode(j.at("e"));id=j.at("id").get<long long>();
            first=j.at("first").get<long long>();recovery=j.at("back").get<long long>();
            later=j.at("later").get<long long>();message=j.at("text").get<string>();
            read=j.at("read").get<bool>();pin=j.at("pin").get<bool>();
            return event.valid(now)&&first>0&&first<=event.at&&id>0&&id<9007199254740991LL&&
                (!recovery||(recovery>=event.at&&recovery<=now))&&later>=0&&later<=now+chronicle::day&&
                message.size()<=1024&&message.find('\0')==string::npos;
        }catch(...){return false;}
    }
};
struct FeedBook {
    std::deque<Letter> rows;
    Preferences prefs;
    long long serial{};
    bool dirty=false;
    unsigned revision=1;
    void change(){dirty=true;++revision;}
    int unread()const{
        return int(std::count_if(rows.begin(),rows.end(),[](auto& n){return !n.read&&!n.later;}));
    }
    int pins()const{return int(std::count_if(rows.begin(),rows.end(),[](auto& n){return n.pin;}));}
    void trim(long long now){
        auto cutoff=now-prefs.keep*chronicle::day;
        if(std::erase_if(rows,[=](const auto& n){return n.last()<=cutoff||n.last()>now;}))change();
        while(rows.size()>maximumRows){
            auto it=std::find_if(rows.begin(),rows.end(),[](auto& n){return !n.pin;});
            rows.erase(it==rows.end()?rows.begin():it);change();
        }
        for(auto& n:rows)if(n.later&&n.later<=now){n.later=0;n.read=false;change();}
    }
    J entries()const{J arr=J::array();for(auto& n:rows)arr.push_back(n.pack());return arr;}
    J pack()const{return {{"rows",entries()},{"prefs",prefs.pack()},{"serial",serial}};}
    void restore(const J& j,long long now){
        if(!j.is_object()||!j.contains("prefs")||!prefs.read(j.at("prefs"))||
           !j.contains("rows")||!j.at("rows").is_array())return;
        rows.clear();std::set<long long> seen;
        if(j.contains("serial")&&j.at("serial").is_number_integer())serial=std::clamp(j.at("serial").get<long long>(),0LL,9007199254740000LL);
        for(auto& item:j.at("rows")){
            Letter n;
            if(!n.decode(item,now)||!seen.insert(n.id).second){change();continue;}
            if(n.pin&&pins()>=maximumPins)n.pin=false;
            serial=std::max(serial,n.id);
            rows.push_back(std::move(n));
        }
        trim(now);
    }
    // Returns true only for the first alert in a burst, for banner delivery.
    bool take(Event e,const string& body={}){
        using namespace chronicle;
        if(!e.valid(e.at)||body.size()>1024||body.find('\0')!=string::npos)return false;
        bool recovered=e.state==Recovered;
        if(!recovered&&e.state!=Failed&&e.state!=High&&e.state!=Ready)return false;
        if(!prefs.keepMessage(e.src))return !recovered&&prefs.routes[e.src]==Banner;
        trim(e.at);
        auto sameTarget=[&](const Letter& n){
            const auto& prev=n.event;
            return prev.src==e.src&&prev.target==e.target&&prev.host==e.host&&n.message==body;
        };
        if(recovered){
            // A service may have failed on several occasions. Resolve its
            // latest incident, even if an older incident was already closed.
            auto last=std::find_if(rows.rbegin(),rows.rend(),sameTarget);
            if(last!=rows.rend()&&!last->recovery){last->recovery=e.at;change();}
            return false;
        }
        auto it=std::find_if(rows.begin(),rows.end(),[&](const auto& n){
            return sameTarget(n)&&n.event.state==e.state&&e.at-n.last()<(e.src==Update?day:3600000);
        });
        bool fresh=true;
        Letter n;
        if(it!=rows.end()){
            if(!it->recovery&&e.at-it->event.at<750)return false;
            fresh=(it->recovery||e.at-it->event.at>300000)&&!it->later&&e.src!=Update;
            if(e.src==Update)return false;
            e.count=std::min(1000000,it->event.count+1);
            n=*it;n.recovery=0;rows.erase(it);
        }else{
            serial=std::max(e.at,serial+1);
            n.id=serial;n.first=e.at;n.message=body;
        }
        n.event=std::move(e);n.read=false;rows.push_back(std::move(n));change();trim(rows.back().event.at);
        return fresh;
    }
    bool edit(const J& request,long long now){
        auto operationName=request.value("op","");
        if(operationName=="settings"){
            if(!prefs.read(request.at("prefs")))return false;
            change();trim(now);return true;
        }
        if(operationName=="clear"){rows.clear();change();return true;}
        if(operationName=="seen"){
            for(auto& n:rows)if(!n.later&&!n.read&&matchesSeen(request,n.id,n.last())){n.read=true;change();}
            return true;
        }
        auto id=request.at("id").get<long long>();
        auto it=std::find_if(rows.begin(),rows.end(),[&](auto& n){return n.id==id;});
        if(it==rows.end())return false;
        if(operationName=="read")it->read=request.at("on").get<bool>();
        else if(operationName=="pin"){
            bool on=request.at("on").get<bool>();
            if(on&&!it->pin&&pins()>=maximumPins)return false;
            it->pin=on;
        }else if(operationName=="later"){
            int mins=request.at("mins").get<int>();
            if(!request.at("mins").is_number_integer()||request.at("mins")!=mins||!validDelay(mins))return false;
            long long resume=mins?now+mins*60000LL:0;
            if(resume&&resume+10000>=it->last()+prefs.keep*chronicle::day)return false;
            it->later=resume;it->read=false;
        }else if(operationName=="remove")rows.erase(it);
        else return false;
        change();return true;
    }
} feed;
bool open=false,requested=false,failedSave=false,initialized=false;
ULONGLONG saveAt{},expireAt{},lastBurst{};
unsigned sentRevision{};
J pendingVisit;
bool allowBanner(int src,bool permission=true){
    if(!permission||!feed.prefs.banner(src,localMinute()))return false;
    QUERY_USER_NOTIFICATION_STATE state{};
    return awake::unlocked&&SUCCEEDED(SHQueryUserNotificationState(&state))&&state==QUNS_ACCEPTS_NOTIFICATIONS;
}
void ingest(const Event& e){
    if(!feed.take(e)||e.src==chronicle::Pressure||e.src==chronicle::Update||e.state==chronicle::Recovered)return;
    auto now=GetTickCount64();
    if((!lastBurst||now-lastBurst>=30000)&&allowBanner(e.src)){
        lastBurst=now;
        auto msg=wstring(tr(L"New notification · Open Airkeep",L"Новое уведомление · Открыть Airkeep"));
        if(!feed.prefs.privateText&&!e.target.empty())msg=wide(e.target)+L" · "+msg;
        balloon(msg);
    }
}
bool workflow(const wstring& title,const string& body){
    auto name=utf(title);
    if(name.size()>192)name="Airkeep";
    auto fresh=feed.take({graphs::now(),chronicle::Flow,chronicle::Ready,name,""},body);
    return fresh&&allowBanner(chronicle::Flow);
}
void init(){
    if(initialized||IsUserAnAdmin())return;
    initialized=true;
    feed.restore(vault::get(feedKey),graphs::now());
    chronicle::sink=ingest;letterbox::refresh(true,false);
}
void flush(){
    if(!initialized||!feed.dirty)return;
    failedSave=!vault::put(feedKey,feed.pack());
    if(!failedSave)feed.dirty=false;
    saveAt=GetTickCount64()+(failedSave?30000:2000);
}
J payload(bool full,bool reveal=false){
    J result={{"revision",feed.revision},{"unread",feed.unread()},{"waiting",0},
              {"muted",feed.prefs.muted(localMinute())},{"failed",failedSave}};
    if(reveal)result["open"]=true;
    if(full){result["rows"]=feed.entries();result["prefs"]=feed.prefs.pack();}
    letterbox::addTo(result,full);
    return result;
}
void publish(bool reveal=false,bool reject=false){
    if(feed.prefs.privateText)fly::privacyChanged();
    if(!primary.ready)return;
    if(requested){reveal=true;requested=false;}
    if(reveal)open=true;
    auto data=payload(open,reveal);
    if(reject)data["rejected"]=true;
    send({{"mail",std::move(data)}});
    sentRevision=feed.revision;
}
void tick(ULONGLONG now){
    if(!initialized)return;
    letterbox::refresh(false,true);
    if(now>=expireAt){
        feed.trim(graphs::now());expireAt=now+10000;
        static bool previouslyMuted=false;
        if(previouslyMuted!=feed.prefs.muted(localMinute())){previouslyMuted=!previouslyMuted;++feed.revision;}
    }
    if(feed.dirty&&now>=saveAt){
        auto old=failedSave;flush();if(old!=failedSave)++feed.revision;
    }
    if(feed.revision!=sentRevision)publish();
}
void handle(const J& j){
    auto operationName=j.value("op","");
    if(operationName=="open"){publish(true);return;}
    if(operationName=="close"){open=false;return;}
    if(!initialized||IsUserAnAdmin())return publish(false,true);
    if(operationName=="test"){
        ingest({graphs::now(),chronicle::Pulse,chronicle::Ready,"",""});publish();return;
    }
    try{
        if(!letterbox::edit(j)&&!feed.edit(j,graphs::now()))return publish(false,true);
        if(operationName=="clear"||operationName=="settings")flush();
        publish();
    }catch(...){publish(false,true);}
}
} // namespace mail
