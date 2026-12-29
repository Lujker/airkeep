// Part of the existing Windows process sampling pass. Never enumerate extra
// processes, open remote handles, or keep the names of other WebView hosts.
struct PulseCosts {
    enum Group { MonitorApp, Service, Web, Actions, Count };
    struct Part {
        Number working{},privateBytes{};
        double cpu=-1;
        int count{};
        bool partial{};
    };
    struct Clock {Number birth{},time{};};
    std::array<Part,Count> parts{};
    std::vector<DWORD> web;
    std::map<DWORD,ULONGLONG> actionBrowser;
    unsigned activeSessions{};
    bool completeBrowser=true;
    // The Windows pass may be later than the browser event. Reject a newer
    // occupant of the same PID and never count the main environment twice.
    void actions(std::map<DWORD,ULONGLONG> ids,unsigned sessions,bool complete){
        activeSessions=sessions;completeBrowser=complete;
        if(sessions)for(auto id:web)if(ids.erase(id))completeBrowser=false;
        actionBrowser=std::move(ids);
    }
    DWORD client{},service{};
    std::map<DWORD,Clock> past,next;
    ULONGLONG previous{};
    double elapsed{};
    bool good{},legacy{};
    void begin(DWORD owner,DWORD broker,ULONGLONG now,DWORD cores){
        client=owner;service=broker;parts={};next.clear();good=legacy=false;
        elapsed=previous&&now>previous&&now-previous<=15000?
            double(now-previous)*10000.*std::max<DWORD>(1,cores):0;
        previous=now;
    }
    void add(Group group,DWORD id,Number birth,Number time,Number working,Number privateBytes){
        auto& dst=parts[group];
        dst.working+=working;dst.privateBytes+=privateBytes;++dst.count;
        auto it=past.find(id);
        if(birth&&elapsed&&it!=past.end()&&it->second.birth==birth&&it->second.time<=time)
            dst.cpu=std::min(100.,std::max(0.,dst.cpu)+100.*double(time-it->second.time)/elapsed);
        else dst.partial=true;
        next[id]={birth,time};
    }
    void observe(const SYSTEM_PROCESS_INFORMATION& p){
        auto id=DWORD(ULONG_PTR(p.UniqueProcessId));
        if(!id)return;
        Group g;
        auto is=[&](const wchar_t* name){
            return p.ImageName.Buffer&&p.ImageName.Length==wcslen(name)*sizeof(wchar_t)&&
                !_wcsnicmp(name,p.ImageName.Buffer,p.ImageName.Length/sizeof(wchar_t));
        };
        if(id==client)g=MonitorApp;
        else if(id==service&&is(L"WslPulseService.exe"))g=Service;
        else if(!web.empty()&&std::binary_search(web.begin(),web.end(),id)&&is(L"msedgewebview2.exe"))g=Web;
        else if(!actionBrowser.empty()&&actionBrowser.contains(id)&&is(L"msedgewebview2.exe"))g=Actions;
        else return;
        static_assert(offsetof(SYSTEM_PROCESS_INFORMATION,ImageName)==56);
        auto bytes=reinterpret_cast<const BYTE*>(&p);
        Number born{},user{},kernel{};
        memcpy(&born,bytes+32,8);memcpy(&user,bytes+40,8);memcpy(&kernel,bytes+48,8);
        if(g==Actions&&(!born||born>actionBrowser.at(id)))return;
        add(g,id,born,user+kernel,p.WorkingSetSize,p.PrivatePageCount);
    }
    void finish(bool generic){
        past.swap(next);legacy=generic;good=true;
        if(size_t(parts[Web].count)!=web.size())parts[Web].partial=true;
        if(!completeBrowser||size_t(parts[Actions].count)!=actionBrowser.size())parts[Actions].partial=true;
    }
};