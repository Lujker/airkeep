// Included in desk after diagnostics.hpp. Two separate lifetimes:
// 30-day numeric buckets when local history is on, process identities only
// in the current session. Neither path opens a process or launches a guest.
namespace observation {
using Minute=long long;
constexpr Minute span=30,retained=30*24*60;

struct Totals {
    Minute at{},last{},n{},cpu{},ram{},vm{},net{},vCount{},nCount{};
    Minute maxCpu{},maxRam{},maxVm{},maxNet{};
    J pack()const{
        return J::array({at,last,n,cpu,ram,vm,net,vCount,nCount,maxCpu,maxRam,maxVm,maxNet});
    }
    bool read(const J& v,Minute now){
        if(!v.is_array()||v.size()!=13)return false;
        for(auto& x:v)if(!x.is_number_integer()||x<0||x>30000000000000LL)return false;
        at=v[0];last=v[1];n=v[2];cpu=v[3];ram=v[4];vm=v[5];net=v[6];vCount=v[7];nCount=v[8];
        maxCpu=v[9];maxRam=v[10];maxVm=v[11];maxNet=v[12];
        const auto valid=[](Minute sum,Minute count,Minute peak,Minute ceiling){
            return peak<=ceiling&&sum>=peak&&sum<=count*peak;
        };
        return at>now-retained&&at%span==0&&last>=at&&last<at+span&&last<=now&&
            n>0&&n<=last-at+1&&vCount<=n&&nCount<=n&&
            valid(cpu,n,maxCpu,100)&&valid(ram,n,maxRam,100)&&
            valid(vm,vCount,maxVm,1000000000000LL)&&valid(net,nCount,maxNet,1000000000000LL);
    }
};
struct Archive {
    std::deque<Totals> slots;
    bool dirty=false;
    void prune(Minute now){
        while(!slots.empty()&&slots.front().at<=now-retained){slots.pop_front();dirty=true;}
        // A corrected wall clock invalidates buckets with future readings.
        while(!slots.empty()&&slots.back().last>now){slots.pop_back();dirty=true;}
    }
    void reset(){slots.clear();dirty=true;}
    void load(const J& data,Minute now){
        slots.clear();dirty=false;
        if(!data.is_array())return;
        for(auto& v:data){
            Totals r;
            if(!r.read(v,now)||(!slots.empty()&&slots.back().at>=r.at)){dirty=true;continue;}
            slots.push_back(r);
        }
    }
    // Called after validating the existing timeline row. Keep first reading
    // per minute, including when a monitor is restarted within a minute.
    void add(const J& row){
        Minute at=row.at(0);
        prune(at);
        if(!slots.empty()&&at==slots.back().last)return;
        if(slots.empty()||slots.back().at!=at/span*span)slots.push_back({at/span*span});
        auto& dst=slots.back();
        ++dst.n;dst.last=at;
        auto account=[&](size_t k,Minute& sum,Minute& peak){
            auto v=row.at(k).get<Minute>();sum+=v;peak=std::max(peak,v);
        };
        account(1,dst.cpu,dst.maxCpu);account(2,dst.ram,dst.maxRam);
        if(!row[3].is_null()){++dst.vCount;account(3,dst.vm,dst.maxVm);}
        if(!row[4].is_null()){++dst.nCount;account(4,dst.net,dst.maxNet);}
        dirty=true;
    }
    J pack()const{
        J a=J::array();a.get_ref<J::array_t&>().reserve(slots.size());
        for(const auto& r:slots)a.push_back(r.pack());
        return a;
    }
};

struct Activity {
    // At most 3 hours at one minute per slot. There is no serialized state.
    struct Point {uint32_t resident{};int16_t cpu=-1;bool away=false;};
    struct Life {
        Number birth{};
        std::wstring name;
        std::deque<Point> rows;
        Minute last{};
    };
    static constexpr size_t capacity=512;
    std::map<DWORD,Life> lives;
    Minute last{};
    int skipped{};
    void clear(){lives.clear();last=0;skipped=0;}
    void observe(const Processes& data,Minute minute,DWORD foreground){
        if(minute==last)return;
        if(minute!=last+1)clear();
        last=minute;skipped=0;
        // Bound memory even for hosts with very high churn. Keep the largest
        // working sets plus high CPU users when there are more than 512 PIDs.
        std::vector<const App*> active;
        active.reserve(data.items.size());
        for(const auto& app:data.items){
            if(!app.pid||app.name.empty()||!_wcsicmp(app.name.c_str(),L"vmmemWSL")||!_wcsicmp(app.name.c_str(),L"vmmem"))continue;
            auto it=data.times.find(app.pid);
            if(it==data.times.end()||!it->second.first)continue;
            active.push_back(&app);
        }
        if(active.size()>capacity){
            auto score=[](const App* a){return double(a->ram)/1048576.+16.*std::max(0.,a->cpu);};
            std::nth_element(active.begin(),active.begin()+capacity,active.end(),[&](const App* a,const App* b){
                auto x=score(a),y=score(b);
                return x!=y?x>y:a->pid<b->pid;
            });
            skipped=int(active.size()-capacity);active.resize(capacity);
        }
        for(const auto* app:active){
            auto birth=data.times.at(app->pid).first;
            auto& dst=lives[app->pid];
            if(dst.last==minute)continue;
            if(dst.birth!=birth||dst.name!=app->name||dst.last+1!=minute){
                dst.rows.clear();dst.birth=birth;dst.name=app->name;
            }
            if(dst.rows.size()>=180)dst.rows.pop_front();
            dst.rows.push_back({uint32_t(app->ram/1048576),int16_t(app->cpu<0?-1:std::round(std::min(100.,app->cpu)*10.)),
                foreground&&foreground!=app->pid});
            dst.last=minute;
        }
        std::erase_if(lives,[&](auto& it){return it.second.last!=minute;});
    }
    J report(Minute minute)const{
        J out={{"tracked",0},{"limited",0},{"items",J::array()}};
        if(!last||minute<last||minute-last>1)return out;
        out["tracked"]=lives.size();out["limited"]=skipped;out["at"]=last;
        struct Result {double weight;J item;};
        std::vector<Result> found;
        for(const auto& [pid,life]:lives){
            const auto& values=life.rows;
            if(values.size()<6)continue;
            auto add=[&](const char* kind,double weight,int count,int a,int b,int c){
                auto label=utf(life.name);
                if(label.size()>256)return;
                found.push_back({weight,{{"app",label},{"pid",pid},{"kind",kind},{"n",count},{"from",a},{"to",b},{"peak",c}}});
            };
            // Compare medians of three equal windows. Reject a single step,
            // a transient spike, and a return to the original working set.
            for(size_t spanMinutes:{60u,20u,5u,2u}){
                if(values.size()<3*spanMinutes)continue;
                auto firstSample=values.size()-3*spanMinutes;
                int med[3]{};
                for(int part=0;part<3;part++){
                    std::array<int,60> v{};
                    for(size_t k=0;k<spanMinutes;++k)v[k]=int(values[firstSample+spanMinutes*part+k].resident);
                    std::nth_element(v.begin(),v.begin()+(spanMinutes-1)/2,v.begin()+spanMinutes);
                    med[part]=v[(spanMinutes-1)/2];
                }
                int delta=med[2]-med[0],margin=std::max(128,(med[0]+4)/5);
                if(delta>=margin&&med[1]-med[0]>=delta/5&&med[2]-med[1]>=delta/5&&
                   int(values.back().resident)>=med[2]-delta/10){
                    add("rise",delta,int(spanMinutes*3),med[0],med[2],med[1]);break;
                }
            }
            int peaks=0,peak=0,total=0,background=0,valid=0;
            bool high=false;
            for(size_t i=values.size()>30?values.size()-30:0;i<values.size();++i){
                auto v=values[i];
                if(v.cpu<0){high=false;peaks=peak=background=total=valid=0;continue;}
                ++valid;
                peak=std::max(peak,int(v.cpu));
                if(v.cpu>=150&&!high){high=true;++peaks;}
                if(v.cpu<80)high=false;
                if(v.away&&v.cpu>=30){++background;total+=v.cpu;}
            }
            if(valid>=6&&peaks>=3)add("bursts",peaks*30.,valid,peaks,0,peak);
            if(valid>=6&&background*5>=4*valid)add("away",background*10.,valid,background,total/background,peak);
        }
        std::stable_sort(found.begin(),found.end(),[](auto& a,auto& b){return a.weight>b.weight;});
        for(size_t i=0;i<std::min<size_t>(6,found.size());++i)out["items"].push_back(std::move(found[i].item));
        return out;
    }
};
// Whitelist the few fields shown in Diagnostics. Never forward system event
// XML, command lines, descriptions, absolute paths or message contents.
inline std::wstring attribute(const std::wstring& text,const std::wstring& attributeName){
    for(auto quote:{L'"',L'\''}){
        auto token=attributeName+L"="+quote;
        auto at=text.find(token);
        if(at==std::wstring::npos)continue;
        at+=token.size();
        auto end=text.find(quote,at);
        if(end==std::wstring::npos||end-at>128)return {};
        return text.substr(at,end-at);
    }
    return {};
}
inline J incident(const std::wstring& xml,bool launch){
    auto field=[&](const std::wstring& name){
        for(auto q:{L'\'',L'"'}){
            auto tag=L"<Data Name="+std::wstring(1,q)+name+q+L">";
            auto p=xml.find(tag);if(p==std::wstring::npos)continue;
            p+=tag.size();
            auto e=xml.find(L"</Data>",p);
            if(e!=std::wstring::npos&&e-p<=512)return xml.substr(p,e-p);
        }
        return std::wstring{};
    };
    auto name=field(launch?L"Name":L"AppName");
    auto slash=name.find_last_of(L"/\\");
    if(slash!=std::wstring::npos)name.erase(0,slash+1);
    if(name.size()<5||name.size()>128||_wcsicmp(name.c_str()+name.size()-4,L".exe")||
       name.find_first_of(L":\n\r\t\"<&>")!=std::wstring::npos)return nullptr;
    auto time=attribute(xml,L"SystemTime");
    if(time.size()<20||time.size()>35||time.back()!=L'Z'||time[10]!=L'T'||
       time.find_first_not_of(L"0123456789-:TZ.")!=std::wstring::npos)return nullptr;
    J result={{"app",utf(name)},{"time",utf(time.substr(0,19)+L"Z")}};
    if(launch){
        auto duration=field(L"DegradationTime"),total=field(L"TotalTime");
        auto millis=[](const std::wstring& v){
            if(v.empty()||v.size()>8||v.find_first_not_of(L"0123456789")!=std::wstring::npos)return -1;
            return _wtoi(v.c_str());
        };
        auto extra=millis(duration),elapsed=millis(total);
        if(extra<0||elapsed<extra)return nullptr;
        result["extra"]=extra;result["total"]=elapsed;
    }
    return result;
}
} // namespace observation
