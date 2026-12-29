// Included inside pulse.cpp's private namespace so there is one owner of every policy and lease.
#include "version.h"
namespace desk {
using namespace dashboard;
using Microsoft::WRL::Callback;
#include "dashboard_frame.hpp"
#include "idle.hpp"
struct Surface {
    IdleView idle;
    CloseReview closing;
    void finishClose();
    bool canPark()const;
    void inspectIdle(ULONGLONG);
    void wakeDisplay();
    HWND window{};
    ComPtr<ICoreWebView2Controller> controller;
    ComPtr<ICoreWebView2> web;
    bool ready=false,failed=false,freeze=false,persistView=true,backgrounded=false;
    int auxiliary=0;
    int targetPage=-1,view=1,wslPanel=-1,overviewSensors=0,diagnosticScope=0;
    bool timelineVisible=false,extendedCounters=false;
    wstring focus,initialUrl;
    string webRuntime;
    std::deque<J> inbox;
    uint64_t frameGeneration{};
    std::atomic<uint64_t> guestGeneration{};
    Sampler::IconKeys knownIcons;
    J lastConfig;
    ULONGLONG nextSettings{};
    bool postFrame(const J& j){return web&&ready&&SUCCEEDED(web->PostWebMessageAsJson(dump(j).c_str()));}
    void send(const J& j){
        if(!lastConfig.is_null()&&j.contains("config"))lastConfig=nullptr;
        postFrame(j);
    }
    void invalidateFrames(){++frameGeneration;++guestGeneration;knownIcons.clear();}
    bool deliver(DashboardFrame&& data){
        if(data.generation!=frameGeneration||data.page!=view||data.message.empty())return false;
        // The worker has already serialized the process list. Pass the JSON
        // text straight through the same ordered channel to avoid parsing a
        // second large object on the UI thread. Other messages stay objects.
        if(web&&ready){
            const auto sentFrame=data.page==1?web->PostWebMessageAsString(data.message.c_str())
                                            :web->PostWebMessageAsJson(data.message.c_str());
            if(SUCCEEDED(sentFrame)){knownIcons=std::move(data.icons);return true;}
        }
        invalidateFrames();return false;
    }
    static constexpr int retryId=4108,probeTimer=408;
    HWND retryButton{};
    DWORD incarnation{},probeId{},failures{};
    ULONGLONG lastFailure{};
    bool resumeNotice=false,deferFailure=false,loadingTerminal=false,loadedTerminal=false;
    bool loadingStudio=false,loadedStudio=false,loadingGuide=false,loadedGuide=false,loadingTools=false,loadedTools=false;
    bool opening=false;
    static constexpr int openingTimer=409;
    void beginOpening();
    void present(DWORD token);
    enum class Module { Board, Guide, Tools };
    void loadModule(Module);
    void loadStudio(bool guide=false){loadModule(guide?Module::Guide:Module::Board);}
    void loadTerminal(bool reconnect=false);
    void detach();
    void retry(bool manual);
    void offerRetry(bool waiting);
    void placeRetry();
    void hideRetry();
    bool connect();
    void economize(bool background);
    void shutdown();
    void bounds();
    void dispatch(const J&);
    HRESULT attach(HWND,ICoreWebView2Controller*);
    int pendingChart=-1;
    void chart(int);
    bool show(int);
    LRESULT message(HWND,UINT,WPARAM,LPARAM);
    bool visible()const{return ready&&window&&IsWindowVisible(window)&&!IsIconic(window);}
} primary;
auto& window=primary.window;
auto& web=primary.web;
auto& ready=primary.ready;
auto& failed=primary.failed;
auto& view=primary.view;
bool woke=false,initial=true,busy=false;
int interval=2;
#include "cadence.hpp"
#include "chronicle.hpp"
bool pinned=setting(L"DeskPinned",0)!=0;
struct Prompt { wstring text; };
J pending;
wstring challenge,accepted;
ULONGLONG serial{},expires{};

J startup=load(startupKey,J::array()),nativeServices;
std::map<string,ULONGLONG> pendingApps;
std::map<wstring,std::set<string>> unitCatalog;
ServiceImages scmImages; // Access only on the scan thread until scmJob.get().
bool scmFull=true;
std::future<J> catalogJob,startupJob,scmJob,infoJob;
void scanServices(bool force=false){
    scmFull|=force;
    if(!scmJob.valid())scmJob=std::async(std::launch::async,[]{return windowsServices(scmImages);});
}
void deliverServices(J catalogRows){
    if(!primary.ready){scmImages={};nativeServices=nullptr;scmFull=true;return;}
    if(!catalogRows.is_array())scmImages={};
    else chronicle::observeServices("",catalogRows);
    J changes=scmFull?J(nullptr):serviceDelta(nativeServices,catalogRows);
    if(!changes.is_null()&&changes.empty())return;
    nativeServices=std::move(catalogRows);
    J packet;
    if(changes.is_null()){
        packet["windows"]=nativeServices;
        packet["serviceIcons"]=scmImages.icons();
    }else{
        packet["windowsDelta"]=std::move(changes);
        packet["serviceCount"]=nativeServices.size();
    }
    scmFull=!primary.postFrame(packet);
}
ULONGLONG nextScm{};
bool loginHandled=false,firstWindows=true;
// Match the dashboard subpages. Only the process and socket lists need
// the full ps table. Services retain their unit-to-PID navigation.
enum class GuestQuery { none, disk, summary, services, units, processes };
constexpr GuestQuery guestQuery(int pageId,int subId,bool focused){
    if(pageId==0||pageId==9)return GuestQuery::summary;
    if(pageId==1)return GuestQuery::processes;
    if(pageId==3||pageId==6)return GuestQuery::units;
    if(pageId==5&&focused)return GuestQuery::services;
    if(pageId!=2||subId==-2||subId==9||subId==11)return GuestQuery::none;
    if(subId==4)return GuestQuery::disk;
    if(subId==2||subId==3||subId<0)return GuestQuery::processes;
    return GuestQuery::summary;
}
constexpr int linuxPeriod(int pageId,int subId,bool focused){
    if(pageId==9)return 0; // WSL diagnostics opt in separately.
    switch(guestQuery(pageId,subId,focused)){
        case GuestQuery::none:return 0;
        case GuestQuery::disk:case GuestQuery::units:case GuestQuery::services:return 30000;
        default:return pageId<2?5000:10000;
    }
}
J readGuest(const wstring& name,GuestQuery type,int tab,int guestPanel,bool info,bool leaders){
    switch(type){
        case GuestQuery::disk:return diskUsage(name);
        case GuestQuery::units:return startupUnits(name);
        case GuestQuery::services:{
            J row={{"machine",utf(name)}};
            guestServices(row,name);
            return row;
        }
        case GuestQuery::summary:{
            auto row=guestSummary(name,tab==0&&info,tab==0&&leaders,tab==9||(tab==2&&guestPanel==0));
            if(tab==2&&info){
                if(guestPanel==1||guestPanel==5)guestServices(row,name);
                else if(guestPanel==0)row.update(startupUnits(name));
                guestFacts(row,name,guestPanel);
            }
            return row;
        }
        case GuestQuery::processes:return linuxData(name,info&&tab==1,info&&tab==2,guestPanel);
        default:return J::object();
    }
}
ULONGLONG nextMetrics{},nextLinux{},nextInfo{},nextRule{};
std::future<DashboardFrame> snapshot;
std::future<J> linuxScan,serviceScan;
uint64_t guestRequest{};
void deliverGuests(J&& batch,uint64_t request){
    if(request!=primary.guestGeneration.load()||primary.freeze||!primary.visible())return;
    J acceptedRows=J::array();
    for(auto& d:batch){
        auto name=wide(d.at("machine"));
        if(!isUp(name)||guestBlocked(name))continue;
        if(d.contains("units")){
            chronicle::observeServices(utf(name),d.at("units"));
            auto& ids=unitCatalog[name];ids.clear();
            for(auto& u:d["units"])ids.insert(u["id"].get<string>());
        }
        acceptedRows.push_back(std::move(d));
    }
    if(!acceptedRows.empty()){
        J payload;payload["linux"]=std::move(acceptedRows);
        primary.send(payload);
    }
}
std::shared_ptr<Sampler> sampler;
std::future<wstring> job;
std::map<string,Event> events;
std::map<string,int> unitStates;
struct StoppedProcess{wstring machine;DWORD pid;string token;};
std::map<string,StoppedProcess> suspended;
void resumeProcesses(){
    held.clear();
    for(auto& [id,p]:suspended)signalLinux(p.machine,p.pid,p.token,false,true);
    suspended.clear();
}
std::deque<std::pair<J,int>> queue;

J rules=load(ruleKey,J::array());
wstring jobName,serviceJob;
namespace flow {J config();extern J parked;extern std::future<bool> work;}
namespace center {extern std::future<J> task;J disk(const wstring&);J state();}
namespace admin {extern bool waiting;namespace persistent {extern Handle installer;}}
namespace workspace {extern std::future<J> work;}
bool working(){return workspace::work.valid()||admin::waiting||admin::persistent::installer.value||job.valid()||busy||center::task.valid()||flow::work.valid();}
void wake(){woke=true;}
void send(const J& j){primary.send(j);}
void notice(const wstring& text){send({{"notice",utf(text)}});}
wstring summary(const J& r){
    return wide(r.value("name",""))+L" · "+(r.value("windows",false)?L"Windows":wide(r.value("machine","")));
}
bool available(const wstring& name){
    return inventory.known&&eligible(name)&&runtimes.contains(name)&&
        std::any_of(inventory.entries.begin(),inventory.entries.end(),[&](auto& d){return d.name==name;});
}
J options(){
    J o={{"inbox",bell::enabled},{"inboxKey",bell::hotkey},{"inboxConflict",bell::conflict},{"compact",compact},{"fullscreen",display.fullscreen},{"hover",display.hover},{"scan",display.scan},
        {"preview",prefs.preview},{"mask",prefs.mask},{"order",prefs.order}};
    o["bar"]=islands::options();
    for(int i=0;i<6;i++){
        auto& d=prefs.details[i];
        o["tiles"].push_back({{"name",utf(metricName(i))},{"group",d.group},{"enabled",d.enabled},
            {"expanded",d.expanded},{"blocks",d.blocks},{"buttons",d.buttons}});
    }
    for(int i=0;i<BlockCount;i++)o["blocks"].push_back(utf(blockName(i)));
    for(auto a:choices)if(allowed(a,hasController(),profile))o["actions"].push_back({{"id",int(a)},{"label",utf(label(a))}});
    return o;
}
void layout(const J& j){
    string field=j.at("field");int i=j.value("index",0),v=j.value("value",0),pos=j.value("slot",0);
    if(i<0||i>5||pos<0||pos>2)return;
    auto& d=prefs.details[i];
    if(field.starts_with("bar")){islands::set(field,i,v);return;}
    if(field=="inbox"){
        bell::enabled=!bell::enabled;remember(bell::keyTile,bell::enabled);
        if(!bell::enabled)fly::hide(true);
    }else if(field=="inboxKey"&&v>=0&&v<=3){
        bell::bind(v);remember(bell::keyHot,v);
    }else if(field=="preview")prefs.preview=!prefs.preview;
    else if(field=="move")prefs.move(i,v);
    else if(field=="mask")prefs.toggle(i);
    else if(field=="enabled")d.enabled=!d.enabled;
    else if(field=="expanded")d.expanded=!d.expanded;
    else if(field=="compact")command(ToggleCompact);
    else if(field=="fullscreen")command(FullHide);
    else if(field=="group"&&v>=0&&v<=3)d.group=v;
    else if(field=="block"&&v>=0&&v<BlockCount&&pos<2)d.blocks[pos]=v;
    else if(field=="button"&&allowed(Action(v),hasController(),profile))d.buttons[pos]=Action(v);
    else if(field=="hover"&&v>=0&&v<=3)remember(L"HoverDelay",display.hover=v);
    else if(field=="scan"&&v>=0&&v<=3){remember(L"InventoryInterval",display.scan=v);nextScan=0;}
    else return;
    prefs.save();dismiss();locateStrip();drawStrip();
}
namespace emergency {extern std::set<wstring> bootErrors,stopping;void scheduleBoot(const wstring&,bool);}
// Distinguish an explicit start from routine health checks.
string activity(const wstring& name){
    auto& stops=emergency::stopping;
    if(stops.contains(name)||stops.contains(L"WSL")||stops.contains(L"WSL + Docker Desktop")||
       (name==L"docker-desktop"&&stops.contains(L"Docker Desktop")))return "force";
    if(!runtimes.contains(name))return {};
    const auto& rt=runtimes.at(name);
    if(rt.state==Run::Stopping)return rt.relaunch?"restart":"stop";
    if(rt.state==Run::Pending&&rt.armed)return "pending";
    if(rt.state==Run::Starting)return "start";
    return {};
}
void syncActivity(){
    static std::map<wstring,string> old;
    std::map<wstring,string> now;
    if(inventory.known)for(auto& d:inventory.entries){
        auto op=activity(d.name);if(!op.empty())now[d.name]=op;
    }
    if(old==now)return;
    old=std::move(now);nextMetrics=0;
}
J canvasState();
J configuration(){
    J machines=J::array();
    if(inventory.known)for(auto& d:inventory.entries){
        auto name=d.name;J m={{"name",utf(name)},{"running",d.running},{"managed",available(name)}};
        m["bootError"]=emergency::bootErrors.contains(name);
        m["activity"]=activity(name);
        m["blocked"]=guestBlocked(name);
        if(m["blocked"]==true)m["hold"]=utf(stored(L"Hold/"+name));
        if(available(name)){
            if(stored(L"BootPaused/"+name)==L"yes"&&stored(L"Hold/"+name)!=L"manual")m["bootError"]=true;
            auto& r=runtimes.at(name);auto& p=r.config;
            if(schedulesKnown&&stored(L"Hold/"+name)==L"manual"&&
               std::any_of(schedules.begin(),schedules.end(),[&](auto& t){return t.ours&&t.target==name&&t.enabled;}))
                m["bootError"]=true;
            m["lastRequest"]=r.lastRequest;m["holding"]=r.lease&&r.lease->alive();
            m["recover"]=p.recover;m["boot"]=hasBoot(name);m["revision"]=utf(p.encode());
            m["start"]=p.login;m["keep"]=p.keep;m["delay"]=p.delay;m["paused"]=r.paused();
            m["hooks"]={{"boot",utf(stored(L"BootScript/"+name))},{"cron",utf(stored(L"CronScript/"+name))},{"period",utf(stored(L"CronPeriod/"+name))}};
            m["disk"]=center::disk(name);m["hold"]=utf(stored(L"Hold/"+name));m["external"]=stored(L"ExternalStop/"+name)==L"pause";
            m["state"]=utf(runtimeText(r.state));m["linked"]=!p.link.empty();
            m["plan"]=J::array();
            for(auto& step:p.services)m["plan"].push_back({{"id",utf(step.unit.id())},{"optional",step.optional}});
            m["watch"]=linesJson(lines(stored(L"Watch/"+name)));
            m["eco"]=economy(p);
        }
        machines.push_back(m);
    }
    LoginLink link;
    const auto launchIssue=flow::loginIssue(link);
    J pausedIds=J::array();
    for(auto& h:held)pausedIds.push_back(h.first);
    for(auto& h:suspended)pausedIds.push_back(h.first);
    J out={{"machines",machines},{"known",inventory.known},{"lang",russian?1:0},{"widget",widget},
        {"login",utf(autoLoginSetting())},{"pulse",link.state==LinkState::Owned&&launchIssue.empty()},{"pulseIssue",launchIssue},{"history",linesJson(lines(stored(L"StartupHistory")))},
        {"rules",rules},{"held",pausedIds},{"selected",utf(selected)},{"pressure",sample.memory}};
    if(!inventory.known&&checked){
        out["inventoryRetry"]=scanCadence.retrySeconds;
        out["inventoryStale"]=scanCadence.hadGuests;
        out["inventoryBusy"]=scanning.valid();
    }
    // A drive hint can guide the overview link. Never accept it as a
    // removal target. scanTemp obtains its own trusted source on each scan.
    static const string localVolume=[]{
        auto root=airfiles::tempRoot();
        return root.size()>2&&root[1]==L':'?utf(root.substr(0,2)):string{};
    }();
    out["tempDrive"]=localVolume;
    out["confirmEmergency"]=setting(L"ConfirmEmergency",1)!=0;
    out["manualStop"]=setting(L"ManualStop",1)!=0;
    if(job.valid()&&!serviceJob.empty())out["serviceJob"]={{"machine",utf(jobName)},{"unit",utf(serviceJob)}};
    out["stopping"]=!emergency::stopping.empty();
    out["logical"]=GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    out["flow"]=flow::config();out["parked"]=J::array();for(auto& x:flow::parked)out["parked"].push_back(x.at("id"));
    out["canvasState"]=canvasState();
    out["layout"]=options();out["startup"]=startup;out["profile"]=profile;out["profileName"]=utf(stored(L"ManagedDistribution"));
    for(auto& line:report)out["report"].push_back(utf(line));
    return out;
}
int previewTile=-1;
bool previewBar=false,firstPreview=true;
// Draw through the real taskbar painters, with independent geometry and hit regions.
enum class TileSheet { All, Taskbar, Tiles };
struct StripReadings {
    Appearance theme;
    std::vector<Segment> parts;
    int selection{},bellX{},unread{},waiting{};
    bool mutedBell{},guestKnown{},guestOn{},language{},cpuHigh{},memoryHigh{};
    std::array<wstring,6> values;
    bool operator==(const StripReadings&)const=default;
};
std::optional<StripReadings> lastStrip;
J tileImages(int tileIndex,TileSheet sheet=TileSheet::All,bool changesOnly=false){
    if(tileIndex<0||tileIndex>=6)return nullptr;
    J out={{"tile",tileIndex}};
    const bool taskbar=sheet==TileSheet::Taskbar;
    if(sheet!=TileSheet::Tiles){
        auto image=islands::preview(changesOnly);
        if(!image.is_null())out["bar"]=std::move(image);
    }
    std::vector<Segment> parts;
    int length{};DWORD mask{};
    arrangeMetrics(1024,parts,length,mask);
    if(!length){
        if(!taskbar)return nullptr;
        lastStrip.reset();
        out["strip"]="";out["segments"]=J::array();
        return out;
    }
    constexpr int scale=144;
    auto image=[](Capsules& surface,bool opaque){
        auto pixels=static_cast<BYTE*>(surface.bits);
        if(!pixels)return string{};
        GdiFlush();
        if(opaque)for(int i=3;i<surface.w*surface.h*4;i+=4)pixels[i]=255;
        return encodePng(surface.w,surface.h,pixels,262144);
    };
    auto bellAt=bell::enabled?bell::reserve(1024,length):-1;
    if(bellAt>=0)length=bellAt+bell::width;
    // Both rows are shown in Taskbar settings. Compare exactly the displayed
    // values independently: a task title cannot invalidate the Windows strip,
    // a network reading cannot invalidate the floating bar.
    StripReadings stamp{appearance,parts,tileIndex,bellAt,bell::unread,bell::waiting,
        bell::muted,inventory.known,inventory.known&&inventory.count()>0,russian,sample.cpu>=90,sample.memory>=88,{}};
    for(auto& part:parts)stamp.values[part.id]=stripValue(part.id);
    if(taskbar&&changesOnly&&lastStrip==stamp){
        if(!out.contains("bar"))return nullptr;
        out["patch"]=true;
        return out;
    }
    Capsules line(scale,length,false,Capsules::height,false);
    paintStrip(line,parts,tileIndex,&stamp.values);
    bell::draw(line,bellAt,false,bell::unread,bell::waiting,bell::muted);
    auto stripImage=image(line,false);
    if(!stripImage.empty()&&taskbar)lastStrip=std::move(stamp);
    out["strip"]=std::move(stripImage);out["width"]=length;out["light"]=line.light;
    out["visible"]=bool(mask&(1u<<tileIndex));out["segments"]=J::array();
    if(taskbar&&changesOnly)out["patch"]=true;
    for(auto& part:parts)out["segments"].push_back({part.id,part.x,lengths[part.id],part.lane});
    if(!taskbar&&prefs.preview&&prefs.details[tileIndex].enabled){
        Capsules popup(scale,miniWidth(tileIndex),false,miniHeight(tileIndex),false);
        if(popup.bits){
            decltype(miniUI) hit;
            paintMini({popup.dc,scale},tileIndex,hit);
            out["card"]=image(popup,true);out["cardWidth"]=miniWidth(tileIndex);
        }
    }
    return out;
}
void sendImages(){
    if(view!=4||previewTile<0||!primary.visible())return;
    auto images=tileImages(previewTile,previewBar?TileSheet::Taskbar:TileSheet::Tiles,previewBar&&!firstPreview);
    if(!images.is_null())firstPreview=!primary.postFrame({{"tileImages",std::move(images)}});
}
// Limit slow shell/registry and VHD reads on ordinary graph ticks. Always
// take a fresh snapshot after a command, a page switch, or a live transition.
// Only passive presentation can use this cache. Operations read live state.
bool stableForDisplay(const J& last){
    if(last.is_null()||last.at("known")!=inventory.known||last.at("widget")!=widget||
        last.at("lang")!=(russian?1:0)||last.at("selected")!=utf(selected)||
        last.at("stopping")!=!emergency::stopping.empty()||
        last.contains("serviceJob")!=(job.valid()&&!serviceJob.empty()))return false;
    const auto& machines=last.at("machines");
    if(!inventory.known)return machines.empty()&&last.value("inventoryRetry",0u)==scanCadence.retrySeconds&&
        last.value("inventoryBusy",false)==(checked&&scanning.valid())&&last.value("inventoryStale",false)==scanCadence.hadGuests;
    if(inventory.entries.size()!=machines.size())return false;
    for(size_t i=0;i<machines.size();++i){
        const auto& entry=inventory.entries[i];
        const auto& name=entry.name;
        const auto& m=machines[i];
        if(m.at("name")!=utf(name)||m.at("running")!=entry.running||m.at("managed")!=available(name)||
           m.at("blocked")!=guestBlocked(name)||m.at("activity")!=activity(name))return false;
        if(!available(name))continue;
        const auto& r=runtimes.at(name);
        if(m.value("lastRequest","")!=r.lastRequest||m.value("holding",false)!=bool(r.lease&&r.lease->alive())||
           m.at("state")!=utf(runtimeText(r.state))||m.at("paused")!=r.paused()||
           m.at("hold")!=utf(stored(L"Hold/"+name))||m.at("boot")!=hasBoot(name)||
           m.at("revision")!=utf(r.config.encode()))return false;
    }
    return true;
}
// Only counters may be patched. A new VHD identity, directory, permission
// change or disappearing reading forces a complete configuration instead.
bool counterChanges(J& last,const J& freshConfig,J& packet){
    if(last.at("pressure")!=freshConfig.at("pressure"))
        packet["pressure"]=last["pressure"]=freshConfig.at("pressure");
    auto& old=last.at("machines");
    const auto& fresh=freshConfig.at("machines");
    if(old.size()!=fresh.size())return false;
    for(size_t i=0;i<old.size();++i){
        if(!old[i].contains("disk")||!fresh[i].contains("disk"))continue;
        auto& disk=old[i].at("disk");
        const auto& stats=fresh[i].at("disk");
        J patch;
        for(auto field:{"vhdMB","freeMB"}){
            if(!disk.contains(field)||!stats.contains(field)||!stats.at(field).is_number())continue;
            if(disk.at(field)!=stats.at(field))patch[field]=disk[field]=stats.at(field);
        }
        if(!patch.is_null()){
            patch["machine"]=fresh[i].at("name");
            packet["diskSamples"].push_back(std::move(patch));
        }
    }
    return freshConfig==last;
}
void sync(bool periodic=false,bool forced=false){
    if(!primary.ready)return;
    const auto now=GetTickCount64();
    auto& last=primary.lastConfig;
    if(periodic&&!forced&&now<primary.nextSettings&&view!=3&&view!=4&&view!=6&&stableForDisplay(last)){
        if(last.at("pressure")!=sample.memory){
            if(primary.postFrame({{"pressure",sample.memory}}))last["pressure"]=sample.memory;
            else last=nullptr;
        }
        sendImages();return;
    }
    auto cfg=configuration();
    primary.nextSettings=now+8000;
    J packet;
    if(periodic&&!last.is_null()&&counterChanges(last,cfg,packet)){
        if(!packet.is_null()&&!primary.postFrame(packet))last=nullptr;
    }else{
        packet=nullptr;packet["config"]=std::move(cfg);
        if(primary.postFrame(packet))last=std::move(packet["config"]);
        else last=nullptr;
    }
    sendImages();
}
bool approve(const wstring& message){
    if(!busy)return false;
    if(!accepted.empty()&&accepted==message){accepted.clear();return true;}
    throw Prompt{message};
}
void balloon(const wstring& text);
void information(const wstring& message){
    if(primary.ready)primary.send({{"information",utf(message)}});
    else balloon(message);
}
bool controllable(const wstring& m){
    return available(m)&&!IsUserAnAdmin()&&schedulesKnown&&!searching.valid()&&!conflicts(m)&&
        runtimes.at(m).config.link.empty()&&!busyRuntime()&&!unitBusy()&&!operation.valid()&&
        !job.valid()&&!flow::work.valid()&&!center::task.valid()&&Policy::read(m).encode()==runtimes.at(m).config.encode();
}
bool power(const wstring& name,bool start,bool restart=false){
    if(!controllable(name))return false;
    auto& r=runtimes.at(name);
    if(start){
        if(!emergency::stopping.empty())return false;
        emergency::scheduleBoot(name,false);r.resume();
    }else r.suspend(true,restart);
    nextScan=nextLinux=nextInfo=0;return true;
}
bool policy(const wstring& name,bool keep,bool enabled){
    if(!controllable(name)||setup.step)return false;
    auto& r=runtimes.at(name);auto p=r.config;
    auto encoded=stored(L"Runtime/"+name);
    if(!encoded.empty()&&encoded!=p.encode())return false;
    if(keep){p.keep=p.recover=enabled;}
    else p.login=enabled;
    LoginLink link;
    bool created=false;
    if(p.login&&!r.config.login&&!flow::loginReady(link)){
        if(link.state!=LinkState::Absent||!approve(tr(L"Enable Airkeep at sign-in?",L"Включить Airkeep при входе?"))||!link.toggle())return false;
        created=true;
    }
    if((created&&!flow::loginReady(link))||!p.save()){
        if(created)link.toggle();
        return false;
    }
    r.config=p;
    if(keep&&!r.paused()){
        if(enabled)r.resume();
        else {r.armed=false;r.lease.reset();r.state=Run::Idle;}
    }
    recordEvent(name,tr(L"Policy updated",L"Настройки запуска сохранены"));return true;
}
void record(const wstring& name,const wstring& message){
    recordEvent(name,message);notice(message);nextInfo=nextScan=nextLinux=0;
}
void runUnit(const wstring& m,Plan steps){
    jobName=m;serviceJob=steps.front().unit.id();nextMetrics=0;
    job=std::async(std::launch::async,[m,steps,ru=russian](){
        auto result=executePlan(m,steps);
        return steps.front().unit.id()+(result.done==steps.size()?(ru?L" · Готово":L" · OK"):(ru?L" · Ошибка":L" · Failed"));
    });
}
void balloon(const wstring& text){
    NOTIFYICONDATAW n=tray;n.uFlags=NIF_INFO;n.dwInfoFlags=NIIF_INFO;
    wcscpy_s(n.szInfoTitle,L"Airkeep");wcsncpy_s(n.szInfo,text.c_str(),_TRUNCATE);Shell_NotifyIconW(NIM_MODIFY,&n);
}
template<class T> bool done(std::future<T>& f){return f.valid()&&f.wait_for(std::chrono::milliseconds(0))==std::future_status::ready;}
#include "center.hpp"
bool allowStep(const J&);
namespace modes {
string token(const string&,const J&);
bool enabled(const string&,const J&);
bool machineEnabled(const Policy&);
}
bool deferStep(ULONGLONG,const J&);
#include "vault.hpp"
namespace awake {extern bool unlocked;}
#include "inbox.hpp"
void reportRuntime(const wstring& name,Run state){
    if(state==Run::Running||state==Run::Failed||state==Run::Unhealthy||state==Run::Conflict)
        chronicle::outcome(chronicle::Guest,state==Run::Running,"startup",utf(name));
}
#include "connections.hpp"
#include "sequence.hpp"
namespace updates {std::array<int,3> version(const string&);}
#include "first_run.hpp"
#include "library.hpp"
namespace inspector {bool finishPriority(bool keep);bool priorityLive();}
#include "diagnostics.hpp"
#include "modes.hpp"
J canvasState(){
    J cfg={{"rules",J::array()},{"hosts",J::array()},{"queue",J::array()},
        {"draft",!stored(L"AgentDraft.v1").empty()&&(setting(L"AgentAccess.v1",0)==2||setting(L"AgentAccess.v1",0)==3)},{"profile",utf(modes::title(modes::active()))}};
    for(auto& r:rules){
        try{cfg["rules"].push_back({{"id",flow::routeKey(r)},{"allowed",validRule(r)&&modes::enabled("r",r)}});}
        catch(...){cfg["rules"].push_back({{"allowed",false}});}
    }
    for(auto& e:flow::steps){
        try{cfg["queue"].push_back(allowStep(e));}catch(...){cfg["queue"].push_back(false);}
    }
    for(auto& d:inventory.entries)if(available(d.name)&&!modes::machineEnabled(runtimes.at(d.name).config))
        cfg["hosts"].push_back(utf(d.name));
    return cfg;
}
#include "letterbox.hpp"
#include "agent.hpp"
#include "observation.hpp"
#include "timeline.hpp"
#include "findings.hpp"
#include "updates.hpp"
#include "awake.hpp"
#include "air_power.hpp"
#include "admin.hpp"
#include "graph_cache.hpp"
#include "meter.hpp"
#include "diagnostics_bridge.hpp"
#include "equipment.hpp"
#include "terminal.hpp"
#include "workspace.hpp"
#include "emergency.hpp"
#include "process_batch.hpp"
#include "inspector.hpp"
#include "tune.hpp"
#include "air_storage.hpp"
// The per-user sequence retains its original storage and transfer metadata.
// Only login events participate. No other rule or event is reordered.
std::vector<int> loginOrder(const J& entries){
    std::vector<int> before,after;
    int pos=0;
    for(const auto& row:entries){
        if(row.is_object()&&row.contains("t")&&row.at("t")==0)
            (row.contains("beforeQueue")&&row.at("beforeQueue")==true?before:after).push_back(pos);
        ++pos;
    }
    before.push_back(-1);
    before.insert(before.end(),after.begin(),after.end());
    return before;
}
J reorderLogin(const J& base,const J& order){
    auto slots=loginOrder(base);
    if(!order.is_array()||order.size()!=slots.size())throw std::runtime_error("order");
    std::sort(slots.begin(),slots.end());
    std::set<int> remaining(slots.begin(),slots.end());
    J updated=base;
    size_t dst=1;
    bool before=true;
    for(auto& n:order){
        if(!n.is_number_integer()||n< -1||n>=int(base.size())||!remaining.erase(n.get<int>()))throw std::runtime_error("index");
        if(n==-1){before=false;continue;}
        auto row=base.at(n.get<size_t>());
        if(before)row["beforeQueue"]=true;else row.erase("beforeQueue");
        updated.at(slots.at(dst++))=std::move(row);
    }
    return updated;
}
// Insert in reverse at the front so unrelated events cannot split the sign-in batch.
void enqueueLogin(const std::set<int>& due,bool queueReady){
    auto order=loginOrder(rules);
    for(auto it=order.rbegin();it!=order.rend();++it){
        if(*it==-1){
            if(!flow::started&&queueReady){
                flow::started=true;
                if(!flow::steps.empty())queue.push_front({nullptr,-1});
            }
        }else if(due.contains(*it))queue.push_front({rules.at(*it),0});
    }
}
void saveLoginOrder(const J& request){
    if(flow::running||std::any_of(queue.begin(),queue.end(),[](auto& entry){
        return entry.second==-1||entry.first.value("t",-1)==0;
    }))return notice(tr(L"Wait for sign-in actions to finish",L"Дождитесь завершения действий при входе"));
    if(request.at("base")!=rules||load(ruleKey,J::array())!=rules)throw std::runtime_error("changed");
    auto list=reorderLogin(rules,request.at("order"));
    if(list.dump().size()>150000)throw std::runtime_error("order");
    if(list==rules){sync();return;}
    auto data=dump(list);
    storeText(ruleKey,data);
    if(stored(ruleKey)!=data)throw std::runtime_error("save");
    rules=std::move(list);
    record(L"Airkeep",tr(L"Sign-in order saved for next sign-in",L"Порядок сохранён для следующего входа"));
    sync();
}
// Moving a workflow between visible hosts or expanding a group is not a new
// event. Keep cooldown, time and edge detection independent from layout.
string eventIdentity(const J& row){
    if(!row.contains("graph"))return row.dump();
    if(row.contains("flowId")&&flow::validId(row.at("flowId"))){
        J trigger={{"id",row.at("flowId")}};
        for(auto field:{"windows","machine","t","c","unit","triggerApp","app","limit","time","watch"})
            if(row.contains(field))trigger[field]=row.at(field);
        return trigger.dump();
    }
    return flow::routeKey(row);
}
#include "scene_poll.hpp"
void schedule(ULONGLONG now){
    if(IsUserAnAdmin())return;
    bool wslReady=inventory.known&&initialized&&schedulesKnown;
    const bool login=firstWindows&&signInSession;
    // Allow time for WSL inventory, but do not hold Windows workflows indefinitely.
    static const ULONGLONG grace=now+15000;
    if(login&&!wslReady&&now<grace)return;
    if(signInSession&&!flow::started&&!firstWindows&&initialized&&schedulesKnown){
        flow::started=true;
        if(!flow::steps.empty())queue.push_back({nullptr,-1});
    }
    if(!login&&rules.empty()&&queue.empty())return;
    if(done(serviceScan)){unitStates=serviceScan.get().get<std::map<string,int>>();}
    if(now>=nextRule){
        nextRule=now+3000;
        SYSTEMTIME tm;GetLocalTime(&tm);
        auto minute=std::format("{:02}:{:02}",tm.wHour,tm.wMinute);
        J check=J::array();
        std::set<int> due;
        auto sampled=signals::collect(now);std::map<string,J> requests;
        for(size_t ruleIndex=0;ruleIndex<rules.size();++ruleIndex){
            auto& r=rules.at(ruleIndex);
            if(!validRule(r)||!r["on"].get<bool>()||!modes::enabled("r",r))continue;
            bool win=r.value("windows",false),first=win?firstWindows:initial;
            auto m=wide(r["machine"]);if(!win&&(!wslReady||!available(m)))continue;
            bool up=win||isUp(m);
            const bool checkService=up&&(r["t"]==2||r["c"]==3);
            const auto ruleId=checkService?r.dump():string();
            if(checkService)check.push_back(r);
            auto& state=events[eventIdentity(r)];
            if((first||state.first)&&r["t"]==1)state.clock=minute;
            bool fired=r.at("t")==8?signals::fired(state,now,r.at("watch"),sampled,requests):eventMatches(r,state,first&&signInSession,woke,up,
                r["t"]==4&&appRunning(wide(r.value("triggerApp",r.value("app","")))),sample.memory,
                checkService&&unitStates.contains(ruleId)?unitStates[ruleId]:-1,minute,now);
            if(fired&&login&&r.at("t")==0)due.insert(int(ruleIndex));
            else if(fired&&queue.size()<64)queue.push_back({r,0});
        }
        signals::start(std::move(requests),now);
        if(login)enqueueLogin(due,initialized&&schedulesKnown);
        if(!check.empty()&&!serviceScan.valid())serviceScan=std::async(std::launch::async,[check](){
            J states=J::object();for(auto& r:check)states[r.dump()]=activeState(r);return states;
        });
        woke=firstWindows=false;if(wslReady)initial=false;
    }
    if(queue.empty()||job.valid()||busyRuntime()||unitBusy()||operation.valid())return;
    if(flow::running)return;
    auto [r,index]=queue.front();queue.pop_front();
    if(index==-1){flow::start(now);return;}
    if(std::find(rules.begin(),rules.end(),r)==rules.end()||!modes::enabled("r",r))return;
    if(r.contains("graph")){
        bool ok=flow::beginChain(r,now);
        recordEvent(L"Airkeep",summary(r)+(ok?tr(L" · Started",L" · Запущено"):tr(L" · Skipped",L" · Пропущено")));
        return;
    }
    auto m=wide(r["machine"]);auto title=summary(r);int act=r[index?"next":"a"];
    if(r.value("windows",false)){
        bool ok=true;
        if(act==1){
            auto id=r.at("unit").get<string>();
            if(winState(id)!=0)ok=false;
            else{
                jobName=L"Windows";serviceJob=wide(id);
                job=std::async(std::launch::async,windowsControl,wide(id),true,russian,false);
            }
        }else if(act==2)balloon(title);
        else if(act==3)ok=launchApp(wide(r["app"]));
        else ok=false;
        recordEvent(L"Windows",title+(ok?L" · dispatched":L" · skipped / failed"));
        if(ok&&!index&&r["next"]!=-1)queue.push_front({r,1});
        return;
    }
    if(!available(m))return;
    auto& rt=runtimes.at(m);
    bool ok=true;
    if(index&&r["a"]==0&&rt.state!=Run::Running)ok=false;
    if(rt.paused()||(act!=2&&act!=3&&!controllable(m)))ok=false;
    if(ok)switch(act){
        case 0:ok=power(m,true);break;
        case 1:if(!isUp(m))ok=false;else runUnit(m,service(r));break;
        case 2:balloon(title);break;
        case 3:ok=launchApp(wide(r["app"]));break;
        case 4:case 5:
            jobName=m;
            job=std::async(std::launch::async,script,act==5?0:r["script"].get<int>(),rt.config,russian);break;
        case 6:ok=isUp(m)&&power(m,false);break;
        default:ok=false;
    }
    recordEvent(m,title+(ok?L" · dispatched":L" · skipped / failed"));
    if(ok&&!index&&r["next"]!=-1)queue.push_front({r,1});
}
void editStartup(const J& j){
    if(load(startupKey,J::array())!=startup)throw std::runtime_error("changed");
    auto list=startup;
    int i=j.at("index");
    if(i<0||i>int(list.size())||i>=64)return;
    if(i<int(list.size())&&j.at("old")!=list[i])throw std::runtime_error("stale");
    if(j.contains("entry")){
        auto entry=j.at("entry");
        if(entry.value("on",false))for(auto& step:flow::steps)if(step["kind"]=="app"&&sameWindowsPath(wide(step.at("name")),wide(entry.at("path"))))throw std::runtime_error("duplicate");
        if(!validEntry(entry)){
            // A missing executable may still be disabled or removed.
            if(i==int(list.size()))throw std::runtime_error("app");
            auto disabled=list[i];disabled["on"]=false;
            if(entry!=disabled)throw std::runtime_error("app");
        }
        auto path=wide(entry.at("path"));
        for(int k=0;k<int(list.size());k++)if(i!=k&&sameWindowsPath(wide(list[k].at("path")),path))
            return notice(tr(L"Already in startup",L"Уже в автозапуске"));
        if(entry["on"]==true){
            LoginLink link;
            if(!flow::loginReady(link))return notice(tr(L"Enable Airkeep at sign-in first",L"Сначала включите запуск Airkeep при входе"));
            if(!approve(tr(L"Start at sign-in?",L"Запускать при входе?")+wstring(L"\n\n")+path+L"\n+ "+to_wstring(entry["delay"].get<int>())+L" s"))return;
            bool existing=i<int(list.size())&&list[i].value("on",false)&&sameWindowsPath(wide(list[i].at("path")),path);
            if(!existing&&flow::registeredLogin(path))return notice(tr(L"Already in Windows startup",L"Уже есть в автозагрузке Windows"));
        }
        list[i]=entry;
    }else if(i<int(list.size()))list.erase(i);
    auto data=dump(list);
    if(data.size()>30000)throw std::runtime_error("size");
    storeText(startupKey,data);
    if(stored(startupKey)!=data)throw std::runtime_error("write");
    startup=list;
    recordEvent(L"Windows",tr(L"Startup updated",L"Автозапуск обновлён"));
}
void runStartup(ULONGLONG now){
    if(!loginHandled){
        loginHandled=true;
        if(!signInSession||IsUserAnAdmin())return;
        for(auto& e:startup)if(validEntry(e)&&e["on"]==true&&modes::enabled("a",e))pendingApps[e.dump()]=now+1000ull*e["delay"].get<int>();
    }
    for(auto it=pendingApps.begin();it!=pendingApps.end();){
        if(now<it->second){++it;continue;}
        auto e=J::parse(it->first);
        if(!modes::guarded(modes::entry("a",e))&&modes::defer(now)){++it;continue;}
        it=pendingApps.erase(it);
        if(!modes::enabled("a",e)||std::find(startup.begin(),startup.end(),e)==startup.end()||load(startupKey,J::array())!=startup)continue;
        auto path=wide(e.at("path"));
        if(!appRunning(path))recordEvent(L"Windows",std::filesystem::path(path).filename().wstring()+
            (launchApp(path)?tr(L" · Started",L" · Запущено"):tr(L" · Failed",L" · Ошибка")));
    }
}
bool editProfile(const wstring& m,const J& j,Policy* candidate=nullptr,bool sameInstallation=false){
    if(!controllable(m))return false;
    auto& rt=runtimes.at(m);auto p=rt.config;
    auto source=stored(L"Runtime/"+m);
    if((!source.empty()&&source!=p.encode())||j.at("revision")!=utf(p.encode()))return false;
    if(candidate){
        p.keep=j.at("keep").get<bool>();p.login=j.at("login").get<bool>();
        if(p.login&&!rt.config.login&&!flow::loginReady(LoginLink{}))return false;
    }
    p.delay=j.at("delay");p.recover=p.keep&&j.at("recover").get<bool>();
    auto& list=j.at("plan");if(!list.is_array()||list.size()>profileLimit)return false;
    std::set<string> seen;wstring additions;
    p.services.clear();
    for(auto& item:list){
        auto id=item.at("id").get<string>();
        auto parsed=service({{"unit",id}});
        if(parsed.empty()||!seen.insert(id).second)return false;
        if(std::none_of(rt.config.services.begin(),rt.config.services.end(),[&](auto& step){return utf(step.unit.id())==id;})){
            // An authenticated restore on the same registered installation
            // can re-add previously approved units without waking the guest.
            if(!(candidate&&sameInstallation)&&(!unitCatalog[m].contains(id)||!isUp(m)))return false;
            additions+=L"\n"+wide(id);
        }
        parsed.front().optional=item.at("optional").get<bool>();p.services.push_back(parsed.front());
    }
    if(candidate){*candidate=p;return p.valid();}
    if(!p.valid()||(!additions.empty()&&!approve(m+tr(L"\nAdd to startup? System units run as Linux root.",L"\nДобавить в автозапуск? Системные службы запускаются от root.")+additions)))return false;
    if(stored(L"Runtime/"+m)!=source||!p.save())return false;
    rt.config=p;record(m,tr(L"Startup updated",L"Автозапуск обновлён"));return true;
}
namespace rescue {void expire(ULONGLONG);}
void poll(){
    try{
        auto now=GetTickCount64();
        if(busy)return;
        housekeeping::poll();
        rescue::expire(now);
        if(primary.deferFailure){primary.deferFailure=false;primary.retry(false);}
        if(!pending.is_null()&&now>=expires){
            if(pending.value("cmd","")=="guide")connections::setup::reject(pending,"declined");
            pending=nullptr;challenge.clear();send({{"expiredPrompt",serial}});
        }
        if(done(batch::detail)){
            auto line=batch::detail.get();
            information(line.empty()?tr(L"Process unavailable",L"Процесс недоступен"):line);
        }
        if(done(batch::worker))batch::report(batch::worker.get());
        mail::tick(now);inspector::tick();
        emergency::tick();admin::tick();center::finish();firstRun::tick();workspace::tick();
        connections::poll();
        updates::tick(now);
        if(done(job)){
            auto msg=job.get();serviceJob.clear();
            if(!queue.empty()&&queue.front().second==1&&
               (msg.ends_with(L" · Failed")||msg.ends_with(L" · Ошибка")||msg==L"Check failed"||
                msg==L"WSL offline"||(jobName==L"Windows"&&!msg.ends_with(L" · Request accepted")&&!msg.ends_with(L" · Запрос принят"))||msg.starts_with(L"Backup ")))queue.pop_front();
            record(jobName,msg);sync();
        }
        diagnosis::checkMachine(now);modes::pollModes(now);
        if(!center::task.valid()){runStartup(now);flow::tick(now);if(!flow::work.valid())schedule(now);}
        if(done(infoJob))primary.send({{"detail",infoJob.get()}});
        if(done(startupJob))send({{"sources",startupJob.get()}});
        if(done(catalogJob))send({{"catalog",catalogJob.get()}});
        if(done(scmJob))deliverServices(scmJob.get());
        if(primary.visible()&&((view==5&&primary.focus.empty())||(view==6&&nativeServices.is_array()))&&!primary.freeze&&now>=nextScm&&!scmJob.valid()){
            nextScm=now+cadence.passive(view==6?30000:8000,now);scanServices();
        }
        archive::tick(now,primary.visible()&&!primary.freeze);equipment::poll(now);
        if(done(linuxScan))deliverGuests(linuxScan.get(),guestRequest);
        primary.inspectIdle(now);
        bool mainActive=primary.visible()&&!primary.freeze;
        if(!primary.visible())return;
        syncActivity();
        cadence.power(now);
        const int seconds=modes::refresh(interval);
        if(cadence.lastPeriod!=seconds||cadence.lastIdle!=cadence.idle(now)){
            cadence.lastIdle=cadence.idle(now);cadence.lastPeriod=seconds;
            send({{"cadenceSeconds",seconds}});
        }
        if(now>=nextMetrics&&!snapshot.valid()){
            const bool forced=!nextMetrics;
            nextMetrics=now+seconds*1000;sync(true,forced);
            if(mainActive&&view<=1){
                if(!sampler)sampler=std::make_shared<Sampler>();
                snapshot=std::async(std::launch::async,[s=sampler,pageId=view,widgets=primary.overviewSensors,keys=primary.knownIcons,
                    extended=primary.extendedCounters,id=primary.frameGeneration,record=chronicle::book.enabled]{
                    ProcessRows stream(record&&pageId==1);
                    auto data=s->read(pageId==1,pageId==0?widgets:0,keys,extended,&stream);
                    return DashboardFrame::encode(std::move(data),pageId,id,record,&stream);
                });
            }
        }
        int period=view==9&&primary.diagnosticScope==1?15000:linuxPeriod(view,primary.wslPanel,!primary.focus.empty());
        // With only PC widgets on Overview there is no Linux consumer.
        // Leave the independent inventory, service and schedule clocks alone.
        if(view==0&&(primary.overviewSensors&4))period=0;
        if(period&&view<=2)period=diagnosis::trial.delay(cadence.passive(period,now)/1000,now)*1000;
        if(mainActive&&period&&now>=nextLinux&&!linuxScan.valid()&&inventory.known&&!busyRuntime()&&!job.valid()&&!center::task.valid()){
            nextLinux=now+period;
            auto type=guestQuery(view,primary.wslPanel,!primary.focus.empty());
            guestRequest=primary.guestGeneration.load();
            auto names=inventory.entries;
            bool info=now>=nextInfo;
            if(info)nextInfo=now+30000;
            linuxScan=std::async(std::launch::async,[names=std::move(names),info,type,tab=view,guestPanel=primary.wslPanel,
                    request=guestRequest,machine=primary.focus,leaders=bool(primary.overviewSensors&1)]{
                J a=J::array();
                for(auto& d:names){
                    if(request!=primary.guestGeneration.load())break;
                    if(d.running&&eligible(d.name)&&!guestBlocked(d.name)&&(tab<2||tab==6||tab==9||d.name==machine))
                        a.push_back(readGuest(d.name,type,tab,guestPanel,info,leaders));
                }
                return a;
            });
        }
    } catch(...){notice(L"Data unavailable");}
}
void describeSteps(wstring& details,const J& nodes,int depth=0){
    for(auto& step:nodes)if(step.at("on")==true){
        if(step.at("machine")!=""&&!available(wide(step.at("machine"))))throw std::runtime_error("target");
        details+=L"\n"+wstring(size_t(depth)*3,L' ')+wide(step.at("kind"))+L" · "+wide(step.at("machine"))+L" · "+wide(step.at("name"))+L" "+wide(step.at("args"));
        if(step.at("kind")=="tune")details+=flow::describeTuning(step);
        if(connections::handles(step.at("kind")))details+=connections::describe(step);
        if(step.at("kind")=="builtin")
            details+=L" · "+wstring(std::array{L"Health check",L"Backup /home",L"Listening ports"}[step.at("script").get<int>()]);
        if(flow::graphOps::group(step.at("kind")))for(auto& part:step.at("parts"))
            describeSteps(details,part.at("graph"),depth+1);
    }
}
void editRules(const J& request,wstring* preview=nullptr){
    auto list=request.at("rules");
    if(request.contains("base")&&request.at("base")!=rules)throw std::runtime_error("changed");
    if(!list.is_array()||list.size()>64||list.dump().size()>150000||load(ruleKey,J::array())!=rules)throw std::runtime_error("rules");
    std::set<string> ids;
    for(auto& r:list){
        if(r.contains("flowId")&&(!flow::validId(r["flowId"])||!ids.insert(r.at("flowId").get<string>()).second))
            throw std::runtime_error("workflow identity");
        if(std::find(rules.begin(),rules.end(),r)!=rules.end())continue;
        if(r.is_object()&&r.contains("on")&&r.at("on")==false){
            auto enabled=r;enabled["on"]=true;
            if(std::find(rules.begin(),rules.end(),enabled)!=rules.end())continue;
        }
        if(!validRule(r)||(!r.value("windows",false)&&!available(wide(r.at("machine")))))throw std::runtime_error("rule");
        if(r.contains("graph")){
            if(!flow::validChain(r))throw std::runtime_error("graph");
            if(r.at("on")==true){
                wstring details=tr(L"Enable workflow with the following actions?",L"Включить цепочку с этими действиями?");
                details+=L"\n"+summary(r);
                if(r.at("t")==0)details+=tr(L" · Runs at Windows sign-in",L" · Запуск при входе в Windows");
                if(r.at("t")==8)details+=L"\n"+wide(r.at("watch").at("kind"))+L" · "+wide(r.at("watch").at("subject"))+L" · "+to_wstring(r.at("watch").at("value").get<int>());
                if(r.at("t")==7)details+=tr(L" · Manual only",L" · Только вручную");
                describeSteps(details,r.at("graph"));
                if(preview)*preview+=L"\n"+details;
                else if(!approve(details))return;
            }
            continue;
        }
        if(r["on"]==true){
            if(r.value("windows",false)&&(r["t"]==2||r["c"]==3||r["a"]==1||r["next"]==1)&&winState(r.at("unit"))<0)
                throw std::runtime_error("service");
            auto prompt=tr(L"Enable this automation?",L"Включить автоматизацию?")+wstring(L"\n\n")+summary(r);
            for(auto k:{"a","next"}){
                int a=r[k];if(a<0)continue;
                prompt+=wstring(L"\n")+std::array{L"Start WSL",L"Start service",L"Notify",L"Launch app",L"Run script",L"Health check",L"Stop WSL"}[a];
                if(a==3)prompt+=L" · "+wide(r["app"]);
                if(a==1)prompt+=L" · "+wide(r["unit"]);
                if(a==4)prompt+=L" · "+wstring(std::array{L"Health check",L"Backup /home",L"Listening ports"}[r["script"].get<int>()]);
            }
            if(preview)*preview+=L"\n"+prompt;
            else if(!approve(prompt))return;
        }
    }
    if(preview)return;
    auto data=dump(list);storeText(ruleKey,data);
    if(stored(ruleKey)!=data)throw std::runtime_error("save");
    rules=list;initial=false;nextRule=0;record(L"Rules",tr(L"Saved",L"Сохранено"));
}
#include "studio.hpp"
#include "rescue.hpp"
bool Surface::canPark()const{
    if(!idle.allowed||auxiliary||!window||!backgrounded||!ready||!controller||!web||
       view!=0||freeze||loadingTerminal||loadingStudio||loadingGuide||loadingTools||connections::setup::guide.token||connections::setup::guide.working()||retryButton||deferFailure||resumeNotice)return false;
#ifdef PULSE_TEST
    // The inert fixture has a hidden parent instead of a minimized live desktop.
    if(persistView&&!IsIconic(window))return false;
#else
    if(!IsIconic(window))return false;
#endif
    return inbox.empty()&&pending.is_null()&&accepted.empty()&&challenge.empty()&&
        !mail::open&&!mail::requested&&mail::pendingVisit.empty()&&console::sessions.empty()&&
        !connections::dock::active()&&!connections::local::recorder.worker.valid()&&
        !connections::local::selection.work.valid()&&!connections::test.valid()&&
        !rescue::stage.until&&!diagnosis::trial.active()&&!workspace::work.valid()&&
        !housekeeping::worker.valid()&&!housekeeping::picking&&
        !admin::waiting&&!admin::persistent::installer.value&&!job.valid()&&!center::task.valid()&&
        !flow::work.valid()&&!flow::running&&!operation.valid()&&!updates::transfer.valid()&&
        !firstRun::child.value&&!firstRun::checking.valid()&&!firstRun::versionJob.valid()&&
        !batch::detail.valid()&&!batch::worker.valid()&&!busyRuntime()&&!unitBusy();
}
void Surface::inspectIdle(ULONGLONG now){
    if(closing.timeOut(now)&&visible())ShowWindow(window,SW_MINIMIZE);
    if(!idle.allowed||idle.parked)return;
    if(auto id=idle.ask(now,canPark()))send({{"idleCheck",id}});
}
void Surface::wakeDisplay(){
    idle.cancel();
    if(!idle.parked)return;
    idle.parked=false;idle.restoring=true;
    if(!connect())offerRetry(false);
}
// A prompt may outlive a session switch. Invalidate responses even if a
// renderer was suspended and still has an old submit event queued.
ULONGLONG inputEpoch=0;
void lockInputs(){
    ++inputEpoch;
    if(flow::manualValues)flow::cancelled=true;
    if(pending.is_object()&&pending.contains("inputValues")&&pending.value("cmd","")=="runManual"){
        pending=nullptr;challenge.clear();accepted.clear();
        send({{"expiredPrompt",serial}});
    }
    send({{"discardInputs",true}});
}
void Surface::dispatch(const J& j){
    string type=j.at("cmd");auto m=wide(j.value("machine",""));
    if(type=="engaged"){
        auto now=GetTickCount64();
        if(visible()&&cadence.idle(now)){
            nextMetrics=std::min(nextMetrics,now+1000);
            nextLinux=std::min(nextLinux,now+2000);
        }
        if(visible())cadence.engage(now);
        return;
    }
    if(type=="retryInventory"){
        if(visible()&&!inventory.known&&checked&&!scanning.valid())refreshInventory();
        sync();return;
    }
    if(type=="cancelDownload"){
        if(center::task.valid()&&center::progress.cancel(j.at("transfer").get<ULONGLONG>()))
            send({{"centerProgress",center::progress.snapshot()}});
        else notice(tr(L"Too late to cancel. Wait for the operation to finish.",L"Операцию уже нельзя прервать. Дождитесь результата."));
        return;
    }
    if(type=="targetCheck"){center::probe(j);return;}
    if(type=="guide"&&this==&primary&&ready){
        try{
            if(!pending.is_null()&&pending.value("cmd","")=="guide"&&j.value("op","")!="slot"){
                if(j.value("op","")!="reset")return connections::setup::reject(j,"busy");
                if(j.value("token",0u)!=pending.value("token",0u))return;
                pending=nullptr;challenge.clear();send({{"expiredPrompt",serial}});
            }
            connections::setup::guide.handle(j,flow::running||connections::test.valid());
        }catch(const Prompt&){throw;}catch(...){connections::setup::reject(j,"invalid");}
        return;
    }
    if(type=="toolModule"&&this==&primary&&ready){loadModule(Module::Tools);return;}
    if(type=="guideModule"&&this==&primary&&ready){loadStudio(true);return;}
    if(type=="connections"){
        try{
            if(flow::running&&!connections::revoking(j)&&!connections::oneOf(j.at("op"),{"read","recordPause","recordStop","recordCancel","cancelPick"}))return send(connections::state("busy"));
            connections::handle(j);
        }catch(const Prompt&){throw;}catch(...){send(connections::state("invalid"));}
        return;
    }
    if(type=="forecast"){
        J result={{"id",j.at("id")},{"valid",false}};
        try{result["result"]=agent::Forecast{}.simulate(j.at("rule"),j.at("options"),true);result["valid"]=true;}catch(...){}
        send({{"forecast",result}});return;
    }
    if(type=="studioWorking"){
        try{
            auto reply=studio::working.update(j);
            if(!reply.is_null())send({{"workingBoard",reply}});
        }catch(...){send({{"workingBoard",{{"error",true}}}});}
        return;
    }
    if(type=="studioHistory"){send({{"studioHistory",studio::comparisons()}});return;}
    if(type=="studioModule"&&this==&primary&&ready){loadStudio();return;}
    if(type=="studioLoad"){send(connections::state());send(studio::state());return;}
    if(type=="studio"){
        try{
            if(j.contains("proposal")){
                agent::Guard lock;
                auto proposal=agent::pendingDraft({{"token",j.at("proposal")}});
                center::require(!proposal.contains("operation")&&!proposal.value("profile",false));
                studio::apply(j);
                agent::consume(proposal.at("id"),"applied");
                agent::publish();
            }else if(j.contains("edition"))studio::apply(studio::editionRequest(j));
            else if(j.value("restore",false))studio::apply(studio::rollbackRequest(j));else studio::apply(j);
            auto response=studio::state();response["studioResult"]=true;response["config"]=configuration();send(response);
        }
        catch(const Prompt&){throw;}
        catch(...){send({{"studioResult",false},{"config",configuration()},
            {"studioError",utf(tr(L"Check the steps, targets and profile revision.",L"Проверьте шаги, доступность целей и версию профиля."))}});}
        return;
    }
    if(type=="present"){present(j.value("token",DWORD{}));return;}
    if(type=="ready"){
        if(ready)return;
        if(retryButton&&!auxiliary){hideRetry();beginOpening();}
        if(opening)SetTimer(window,openingTimer,1200,nullptr);
        ready=true;invalidateFrames();lastConfig=nullptr;scmFull=true;
        send({{"airTone",{{"dark",!appearance.light()},{"systemDark",!appearance.osLight},
                {"osGlass",appearance.osGlass},{"osMotion",appearance.osMotion},{"glass",appearance.glass},{"motion",appearance.motion}}},{"version",PULSE_VERSION},{"webRuntime",webRuntime},{"recovery",rescue::state()},{"center",center::state()},{"exports",load(L"Exports.v1",J::array())},{"init",load(L"Desktop.v1",J::object())},{"presentWhenRendered",opening?incarnation:0},{"page",targetPage},{"restoreOverviewTop",idle.restoring&&targetPage==0?idle.top:0},{"pinned",pinned},{"startupPage",targetPage==3},{"config",configuration()}});
        if(pendingChart>=0&&targetPage==1)send({{"barChart",pendingChart}});
        pendingChart=-1;
        idle.restoring=false;
        if(resumeNotice){
            resumeNotice=false;
            if(console::sessions.empty())send({{"rendererRestored",J::array()}});
            else loadTerminal(true);
        }
        mail::publish();if(!mail::pendingVisit.empty()){send({{"mailVisit",mail::pendingVisit}});mail::pendingVisit=nullptr;}modes::status();updates::publish();awake::publish();admin::publish();equipment::publish();archive::publish();awake::navigate();nextMetrics=nextLinux=nextInfo=0;return;
    }
    if(!ready)return;
    if(type=="storageWatch"&&this==&primary){
        try{
            J args={{"requestId",connections::newId()},{"revision",agent::stamp()},{"time",j.at("time")},
                    {"minimumGiB",j.at("minimumGiB")},{"language",russian?"ru":"en"}};
            auto draft=agent::watchPreview(args,true);
            send({{"storageWatch",draft}});
        }catch(...){send({{"storageWatch",{{"error",true}}}});}
        return;
    }
    if(type=="localPower"&&this==&primary&&view==9){
        try{airpower::handle(j);}
        catch(const Prompt&){throw;}
        catch(...){send({{"localPower",{{"code","unavailable"},{"rows",J::array()}}}});}
        return;
    }
    if(type=="signInTiming"){
        if(this==&primary)diagnosis::markLogin(j);
        return;
    }
    if(type=="housekeeping"){if(this==&primary)housekeeping::handle(j,window);return;}
    if(type=="closeState"&&!auxiliary){
        const auto decision=closing.reply(GetTickCount64(),j.at("token").get<DWORD>(),j.at("choice").get<string>());
        if(decision==CloseReview::Action::Release)finishClose();
        else if(decision==CloseReview::Action::Minimize&&visible())ShowWindow(window,SW_MINIMIZE);
        return;
    }
    if(type=="idleState"){
        if(idle.accept(GetTickCount64(),j.at("token").get<DWORD>(),j.at("ok")==true,canPark())){
            idle.top=std::clamp(j.value("top",0),0,10000000);targetPage=0;
            detach();
            idle.parked=true;
            if(this==&primary&&!scmJob.valid()){scmImages={};nativeServices=nullptr;scmFull=true;}
        }
        return;
    }
    if(type=="rendererAlive"){if(retryButton&&j.at("id")==probeId)hideRetry();return;}
    if(type=="recovery"){
        try{rescue::handle(j);}
        catch(const Prompt&){throw;}
        catch(...){
            rescue::stage={};
            send({{"recovery",rescue::state()},{"recoveryError",true}});
        }
        return;
    }
    if(type=="mail"){mail::handle(j);return;}
    if(type=="frame"){
        auto action=j.at("action").get<string>();
        if(action=="pin"&&SetWindowPos(window,pinned?HWND_NOTOPMOST:HWND_TOPMOST,0,0,0,0,
             SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE)){
            pinned=!pinned;remember(L"DeskPinned",pinned);send({{"pinned",pinned}});
        }
        if(action=="min")ShowWindow(window,SW_MINIMIZE);
        if(action=="max")ShowWindow(window,IsZoomed(window)?SW_RESTORE:SW_MAXIMIZE);
        if(action=="close")PostMessageW(window,WM_CLOSE,0,0);
        return;
    }
    if(IsUserAnAdmin())return;
    if(type=="serviceEvents"){
        if(!batch::detail.valid()&&nativeServices.is_array())for(auto& row:nativeServices)if(row.at("id")==j.at("unit")){
            batch::detail=std::async(std::launch::async,batch::serviceEvents,wide(row["id"]),wide(row["name"]),russian);break;
        }
        return;
    }
    if(type=="inspector"){inspector::dispatch(j);return;}
    if(type=="processFolder"||type=="processCommand"){batch::inspect(j,type=="processFolder");return;}
    if(type=="emergency"){emergency::stop(j);return;}
    if(type=="stopOptions"){
        auto field=j.at("field").get<string>();
        if(field!="confirmEmergency"&&field!="manualStop")return;
        bool value=j.at("value");
        if(field=="confirmEmergency"&&!value&&!approve(tr(L"Disable emergency confirmation? Unsaved changes may be lost.",L"Отключить подтверждение? Возможна потеря несохранённых данных.")))return;
        remember(field=="confirmEmergency"?L"ConfirmEmergency":L"ManualStop",value);sync();return;
    }
    if(type=="bootRepair"&&available(m)&&(emergency::bootErrors.contains(m)||stored(L"BootPaused/"+m)==L"yes"||(hasBoot(m)&&stored(L"Hold/"+m)==L"manual"))){
        if(changeBoot(window,m,stored(L"Hold/"+m)==L"manual"?-4:-5))emergency::bootErrors.erase(m);
        scanScheduler();sync();return;
    }
    if(type=="dockerResume"&&emergency::stopping.empty()){
        auto cli=workspace::dockerClient();
        if(cli.empty()||job.valid()||!approve(tr(L"Resume and start Docker Desktop?",L"Снять паузу и запустить Docker Desktop?")))return;
        jobName=L"Docker Desktop";
        job=std::async(std::launch::async,[cli]()->wstring{
            if(!capture(cli,L"docker.exe desktop start --detach",true,true,10000))return L"Docker Desktop · Failed";
            return L"Docker Desktop · OK";
        });
        clearGuest(L"docker-desktop");
        return;
    }
    if(type=="view"){
        int next=std::clamp(j.at("page").get<int>(),0,9);
        auto now=GetTickCount64();
        int cadenceMode=std::clamp(j.value("pace",0),0,3);
        bool manualPaceChange=cadence.mode!=cadenceMode;
        if(manualPaceChange||interval!=j.at("interval").get<int>()){
            nextMetrics=nextLinux=nextScm=0;
            cadence.previous=-1;
            cadence.lastPeriod=0;
        }
        cadence.select(cadenceMode,now);
        cadence.reporting=next==4&&j.value("costs",false);
        if(cadence.reporting)send({{"cadenceCosts",cadence.costs()}});
        bool changed=next!=view;
        idle.configure(j.value("idleView",false),j.value("idleMinutes",5));
        if(changed)idle.cancel();
        if(changed||freeze!=j.at("freeze").get<bool>())invalidateFrames();
        if(persistView&&j.contains("prefs")&&diagnosis::trial.active()&&diagnosis::trial.seconds&&
           (manualPaceChange||interval!=std::clamp(j.at("interval").get<int>(),1,10)))modes::endTrial(true);
        auto newScope=next==9?std::clamp(j.value("diagnosticScope",0),0,3):0;
        bool renewScope=newScope!=diagnosticScope||(!j.at("freeze").get<bool>()&&freeze);
        if(renewScope)nextLinux=nextInfo=0;
        diagnosticScope=newScope;
        timelineVisible=next==9&&newScope==3&&j.value("timelineVisible",false);
        int nextPanel=next==2?j.value("wslPanel",-1):-1;
        if(next!=view||m!=focus||nextPanel!=wslPanel)nextScm=nextMetrics=nextLinux=nextInfo=0;
        int sensors=next==0?j.value("overviewSensors",0)&7:0;
        if(sensors!=overviewSensors)nextMetrics=0;
        if(renewScope||nextPanel!=wslPanel||m!=focus||sensors!=overviewSensors){
            ++guestGeneration;nextLinux=nextInfo=0;
        }
        if(next<=1&&!extendedCounters&&j.value("extendedCounters",false)){
            extendedCounters=true;
            nextMetrics=0;
        }
        overviewSensors=sensors;
        wslPanel=nextPanel;
        view=next;
        int tile=j.value("tile",-1);
        previewTile=view==4&&tile>=0&&tile<6?tile:-1;
        previewBar=previewTile>=0&&j.value("barPreview",false);firstPreview=true;
        sendImages();
        focus=m;interval=std::clamp(j.at("interval").get<int>(),1,10);
        freeze=j.at("freeze").get<bool>();
        if(changed&&view<=1)archive::publish();
        if(changed&&(view==3||view==4||view==8||view==9)){modes::publish();modes::status();}
        else if(renewScope&&view==9&&!freeze)modes::status();
        if(persistView&&j.contains("prefs")&&j["prefs"].is_object()){
            auto prefsText=dump(j["prefs"]);if(prefsText.size()<24000&&stored(L"Desktop.v1")!=prefsText){
                storeText(L"Desktop.v1",prefsText);
                updateAppearance(j["prefs"]);
            }
        }
        return;
    }
    if(type=="terminalModule"){loadTerminal(!console::sessions.empty()&&!loadedTerminal);return;}
    if(type=="console"){console::handle(j);return;}
    if(type=="dragFile"){workspace::dragOut(m,wide(j.at("folder")));return;}
    if(type=="favorites"){
        if(!bootName(m)||!available(m))return;
        auto keyPath=L"Places/"+m;
        if(j.contains("paths")){
            const auto& paths=j.at("paths");
            if(!paths.is_array()||paths.size()>24||paths.dump().size()>16000)return;
            for(auto& path:paths)if(!path.is_string()||!wide(path).starts_with(L"/")||wide(path).size()>1024)return;
            storeText(keyPath.c_str(),dump(paths));
        }
        send({{"places",load(keyPath.c_str(),J::array())},{"machine",utf(m)}});return;
    }
    if(type=="workspace"){workspace::handle(j,m);return;}
    if(type=="firstRun"){firstRun::handle(j);return;}
    if(type=="graphCache"){archive::handle(j);return;}
    if(type=="permissions"){admin::persistent::manage(j);return;}
    if(type=="adminMode"){admin::toggle(j.at("on").get<bool>());return;}
    if(type=="adminManual"){admin::manual(j);return;}
    if(type=="awake"){awake::handle(j);return;}
    if(type=="pulseUpdate"){updates::handle(j);return;}
    if(type=="timeline"){timeline::handle(j);return;}
    if(type=="agent"&&j.at("op")=="confirmAction"){
        agent::Guard lock;
        auto draft=agent::pendingDraft(j);
        string op=draft.at("operation");
        center::require(agent::canRequest()&&rules==load(ruleKey,J::array()));
        if(op=="trial"||op=="undoTrial"){
            diagnosis::review(draft);agent::consume(draft.at("id"),op=="trial"?"trialStarted":"trialEnded");
        }else if(op=="restore"){
            studio::apply(studio::rollbackRequest(draft));agent::consume(draft.at("id"),"restored");
            auto response=studio::state();response["config"]=configuration();send(response);
        }else if(op=="run"){
            center::require(!flow::running);
            auto idx=draft.at("index").get<size_t>();
            dispatch({{"cmd","runManual"},{"index",idx},{"rule",rules.at(idx)}});
            if(flow::running&&flow::runId==draft.at("route").get<string>()){
                flow::requestedRun=true;agent::consume(draft.at("id"),"ran");
            }
        }else{
            center::require(op=="cancel"&&flow::running&&flow::requestedRun&&flow::runId==draft.at("route").get<string>()&&
                flow::chain==rules.at(draft.at("index").get<size_t>()));
            center::require(approve(tr(L"Stop the run requested by MCP?",L"Остановить запрошенный через MCP запуск?")+wstring(L"\n")+wide(draft.at("title"))));
            flow::cancelled=true;agent::consume(draft.at("id"),"cancelled");
        }
        agent::publish();return;
    }
    if(type=="actionClients"){
        auto updated=agent::clients::manage(j);
        agent::publish();send({{"actionClients",std::move(updated)}});return;
    }
    if(type=="mailClients"){letterbox::preferences(j);return;}
    if(type=="agent"){agent::handle(j);return;}
    if(type=="mode"){modes::handle(j);return;}
    if(type=="library"){library::dispatch(j,m);return;}
    if(type=="flow")flow::change(j);
    else if(type=="center"){
        if(flow::running)return notice(tr(L"Wait for the startup sequence",L"Дождитесь завершения очереди"));
        if(workspace::work.valid())return notice(tr(L"Wait for diagnostics",L"Дождитесь окончания диагностики"));
        if(firstRun::child.value)return notice(tr(L"Finish setup first",L"Сначала завершите установку"));
        center::dispatch(j);
    }
    else if(type=="layout")layout(j);
    else if(type=="sources"){
        flow::refresh();nextInfo=nextLinux=0;
    }else if(type=="catalog"){
        if(!catalogJob.valid())catalogJob=std::async(std::launch::async,[]{return appCatalog();});
    }else if(type=="listWindows"){
        scanServices(true);
    }else if(type=="refreshServices"){nextInfo=nextLinux=nextScm=0;}
    else if(type=="startup")editStartup(j);
    else if(type=="control"){
        int i=j.at("index");if(i>=0&&i<5&&m==stored(L"ManagedDistribution"))startOperation(StartProfile+i);
    }else if(type=="check"&&available(m)){
        loginLink.emplace();
        configCheck(runtimes.at(m).config,flow::loginReady(*loginLink),true);
    }else if(type=="inspectUnit"&&available(m)&&isUp(m)){
        auto unit=service(j);
        if(!unit.empty()&&!infoJob.valid()&&unitCatalog[m].contains(j.at("unit").get<string>())){
            infoJob=std::async(std::launch::async,[m,u=unit.front().unit]{
                auto a=sampleUnit(m,u,false);
                J det={{"id",utf(u.id())},{"machine",utf(m)},{"pid",utf(a.pid)},{"tasks",utf(a.tasks)},
                    {"state",utf(a.state)},{"sub",utf(a.sub)},{"mode",utf(a.startup)}};
                if(a.ram)det["memory"]=*a.ram/1048576.;
                if(a.cpuNs)det["cpuTime"]=*a.cpuNs/1000000000.;
                return det;
            });
        }
    }else if(type=="pinUnit"&&available(m)){
        auto unit=service(j);
        if(!unit.empty()){
            Watch pins;pins.select(m);
            auto id=unit.front().unit.id();
            if(!pins.stars.erase(id)&&unitCatalog[m].contains(utf(id)))pins.stars.insert(id);
            pins.save();if(watch.machine==m)watch=pins;
        }
    }else if(type=="winUnit"&&!job.valid()&&nativeServices.is_array()){
        auto id=j.at("unit").get<string>();bool start=j.at("start");
        for(auto& row:nativeServices)if(row["id"]==id&&
          (start?(row["state"]==SERVICE_STOPPED&&row["mode"]!=SERVICE_DISABLED):
                 (row["state"]==SERVICE_RUNNING&&row["stop"]==true))){
            bool restart=j.value("restart",false)&&!start;
            if(restart&&(admin::protectedName(wide(id))||row["mode"]==SERVICE_DISABLED))return;
            if(admin::active)return admin::service(row,restart?admin::Action::Restart:start?admin::Action::Start:admin::Action::Stop);
            if(approve(wstring(restart?tr(L"Restart service?",L"Перезапустить службу?"):start?tr(L"Start service?",L"Запустить службу?"):tr(L"Stop service?",L"Остановить службу?"))+
                L"\n\n"+wide(row["name"])+L"\n"+wide(id))){
                jobName=L"Windows";
                job=std::async(std::launch::async,windowsControl,wide(id),start,russian,restart);
                nextScm=0;
            }
            break;
        }
    }else if(type=="runManual"){
        const auto index=j.at("index").get<size_t>();
        if(index>=rules.size()||rules.at(index)!=j.at("rule")||rules!=load(ruleKey,J::array()))
            return notice(tr(L"Workflow changed",L"Сценарий изменился"));
        auto candidate=rules.at(index);
        // dispatch owns busy during both the initial request and its confirmed replay.
        const int restartAt=j.value("retry",-1);
        if(j.contains("retry")&&(!j.at("retry").is_number_integer()||j.at("retry")<0||j.at("retry")>=20||
            !j.contains("run")||!flow::retryAllowed(candidate,j.at("run"),restartAt)))
            return notice(tr(L"Cannot restart here. Check the revision and start at a step that supplies all required inputs.",
                             L"Нельзя повторить отсюда. Проверьте версию и выберите блок, который создаёт все необходимые входные данные."));
        if((restartAt<0&&candidate.at("t")!=7)||candidate.at("on")!=true||!flow::validChain(candidate)||
           !modes::enabled("r",candidate)||flow::running||job.valid()||flow::work.valid()||workspace::work.valid()||
           admin::waiting||center::task.valid()||busyRuntime()||unitBusy()||operation.valid()||IsUserAnAdmin())
            return notice(tr(L"Check the workflow, profile and running actions",L"Проверьте сценарий, профиль и выполняющиеся действия"));
        airinputs::Values answers;
        if(airinputs::has(candidate.at("graph"),true)){
            try{
                auto inputForm=connections::inputPlan(candidate);
                if(!j.contains("inputValues"))++inputEpoch;
                auto stamp=modes::token("input-",J::array({inputEpoch,flow::routeKey(candidate),inputForm.grants}));
                if(!j.contains("inputValues")){
                    J request={{"index",index},{"rule",candidate},{"inputStamp",stamp}};
                    for(auto field:{"breaks","retry","run"})if(j.contains(field))request[field]=j.at(field);
                    send({{"runInputs",{{"fields",std::move(inputForm.sheet)},{"request",std::move(request)}}}});
                    return;
                }
                if(j.at("inputStamp")!=stamp||!inputForm.bind(j.at("inputValues"),answers).empty())
                    return notice(tr(L"Check input types, dates, allowed options and current permissions. Nothing ran.",
                                     L"Проверьте типы, даты, варианты и действующие разрешения. Запуск отменён."));
            }catch(...){
                return notice(tr(L"Review input names, date dependencies and approved actions before running.",
                                 L"Проверьте имена полей, связь дат и разрешённые действия перед запуском."));
            }
        }else if(j.contains("inputValues")||j.contains("inputStamp"))return;
        auto prompt=wstring(tr(L"Run once?",L"Выполнить один раз?"))+L"\n"+summary(candidate);
        if(restartAt>=0)prompt=tr(L"Start a new run from step #",L"Начать заново с блока №")+to_wstring(restartAt+1)+
            tr(L"? Earlier steps will be skipped. External operations may run again. All workflow steps are listed below.\n",
               L"? Предыдущие блоки будут пропущены. Внешние действия могут повториться. Ниже показан весь сценарий.\n")+summary(candidate);
        if(answers)prompt+=tr(L"\nThe selected inputs will be sent to the approved controls for this run only.",
                              L"\nВведённые данные попадут в разрешённые поля только при этом запуске.");
        describeSteps(prompt,candidate.at("graph"));
        if(!approve(prompt))return;
        if(load(ruleKey,J::array())!=rules||index>=rules.size()||rules.at(index)!=candidate||
           !modes::enabled("r",candidate)||(restartAt>=0&&!flow::retryAllowed(candidate,j.at("run"),restartAt))||
            !flow::beginChain(candidate,GetTickCount64(),restartAt,std::move(answers)))
            return notice(tr(L"Cannot start workflow",L"Не удалось запустить сценарий"));
        if(j.contains("breaks")&&j.at("breaks").is_array()&&j.at("breaks").size()<=100){
            for(auto& point:j.at("breaks"))if(point.is_string()&&point.get<string>().size()<25)flow::stops.insert(point.get<string>());
            if(flow::running&&flow::stops.contains(flow::location(flow::cursor))){
                flow::graphOps::paused=true;flow::graphOps::pauseStart=GetTickCount64();
            }
        }
        recordEvent(L"Airkeep",summary(candidate)+tr(L" · Manual start",L" · Запуск вручную"));sync();
    }else if(type=="loginOrder")saveLoginOrder(j);
    else if(type=="rules")editRules(j);
    else if(type=="lang"){if(russian!=j.at("ru").get<bool>())command(Language);}
    else if(type=="widget")command(Widget);
    else if(type=="login")setupAction(AccountInfo);
    else if(type=="pulse"){
        if(!setup.step){
            loginLink.emplace();
            // The UI can be stale after an external Startup Apps edit.
            // Revalidate the desired direction before and after confirmation.
            if(!flow::loginIssue(*loginLink).empty()||!j.contains("value")||
               !j.at("value").is_boolean()||j.at("value")!=(loginLink->state==LinkState::Absent)){
                notice(tr(L"Startup changed or is controlled by Windows. Review the current status.",
                          L"Состояние автозапуска изменилось или задано в Windows. Проверьте его ещё раз."));
            }else if(loginLink->state==LinkState::Owned&&(!flow::steps.empty()||std::any_of(startup.begin(),startup.end(),[](auto& e){return e.value("on",false);})||std::any_of(runtimes.begin(),runtimes.end(),[](auto& pair){return pair.second.config.login;}))){
                notice(tr(L"Disable startup apps and distribution sign-in first.",L"Сначала отключите автозапуск приложений и дистрибутивов."));
            }else setupAction(StageLink,j.at("value").get<bool>());
        }
    }
    else if(type=="support")command(Support);
    else if(type=="repository")launch(L"https://github.com/Lujker/wsl-pulse");
    else if(type=="releases")launch(L"https://github.com/Lujker/wsl-pulse/releases");
    else if(type=="browse"){
        wchar_t file[MAX_PATH]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=window;
        of.lpstrFile=file;of.nMaxFile=MAX_PATH;of.lpstrFilter=L"Application\0*.exe\0\0";
        of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
        if(GetOpenFileNameW(&of)&&localApp(file))send({{"app",utf(file)}});
    }else if(type=="process"){
        batch::dispatch(j);
    }else if(available(m)){
        bool ok=false;
        if(type=="profile"){
            ok=editProfile(m,j);if(ok)send({{"saved",utf(m)}});
        }
        if(type=="boot"&&runtimes.at(m).paused()&&j.at("delay")!=-1)return notice(tr(L"Resume before enabling boot",L"Сначала снимите паузу"));
        if(type=="boot"&&schedulesKnown&&!searching.valid()&&bootName(m)){
            int delay=j.at("delay");
            if(((delay==-1&&hasBoot(m))||((delay==0||delay==15||delay==30||delay==60||delay==120)&&controllable(m)))&&
               approve(m+(delay<0?tr(L"\nRemove Airkeep boot task?",L"\nУдалить задачу Airkeep?"):
                 tr(L"\nStart WSL before sign-in? Requires administrator approval. Remove this task before uninstalling Airkeep.",
                    L"\nЗапускать WSL до входа? Потребуются права администратора. Удалите задачу перед удалением Airkeep.")))){
                ok=changeBoot(window,m,delay);scanScheduler();
            }
        }
        if(type=="start"||type=="keep")ok=policy(m,type=="keep",j.at("value"));
        if(type=="power"||type=="restart"){
            if((type=="restart"||!j.at("start").get<bool>())&&std::any_of(console::sessions.begin(),console::sessions.end(),[&](const auto& pair){
                return pair.second->machine==m&&!pair.second->finished;
            })&&!approve(m+tr(L"\nThis will end the open terminal sessions and their processes. Continue?",L"\nОткрытые сеансы терминала и их процессы завершатся. Продолжить?")))return;
            int pause=j.value("pause",setting(L"ManualStop",1)?-1:0);
            if(pause!=0&&pause!=30&&pause!=60&&pause!=-1&&pause!=-2)return;
            if(view==9&&type=="power"&&j.at("start")==false){
                auto& p=runtimes.at(m).config;
                if(modes::guarded(modes::mid(m))||modes::necessary(p))return notice(tr(L"Protected",L"Защищено"));
            }
            if(type=="power"&&j.at("start")==false&&pause==-2&&!policy(m,true,false))return;
            ok=power(m,j.at("start"),type=="restart");
            if(ok&&type=="power"&&j.at("start")==false){
                if(view==9)diagnosis::measure(GetTickCount64());
                if(pause&&pause!=-2)runtimes.at(m).holdFor(pause);
                if(pause==-1)emergency::scheduleBoot(m,true);
                std::erase_if(queue,[&](auto& queued){return queued.first.value("machine","")==utf(m);});
            }
        }
        if(type=="unit"&&controllable(m)&&isUp(m)){
            auto steps=service(j);
            bool restart=j.value("restart",false);
            auto verb=restart?tr(L"Restart",L"Перезапустить"):j.at("start")==true?tr(L"Start",L"Запустить"):tr(L"Stop",L"Остановить");
            if(!steps.empty()&&approve(m+L"\n"+steps[0].unit.id()+L" · "+verb+
                (steps[0].unit.user?L"":tr(L"\nUses Linux root.",L"\nВыполняется от root в Linux.")))){
                steps[0].action=restart?Change::Restart:j.at("start")==true?Change::Start:Change::Stop;
                runUnit(m,steps);ok=true;
            }
        }
        if(!ok)notice(tr(L"Action cancelled or blocked. Check Startup and pending jobs.",L"Действие отменено или недоступно. Проверьте запуск и активные операции."));
    }
    sync();
}
void Surface::shutdown(){
    mail::open=false;console::closeAll();detach();failures=0;resumeNotice=deferFailure=false;
    if(this==&primary&&!scmJob.valid()){scmImages={};nativeServices=nullptr;scmFull=true;}
    focus.clear();view=1;freeze=false;idle={};
    if(window){auto hwnd=window;window=nullptr;DestroyWindow(hwnd);}
}
// Primary UI recovery never terminates Airkeep, restarts an automation or replays
// a WebMessage. An unresponsive renderer can recover by itself, so offer a
// native inline control and dismiss it when the packaged document replies.
void Surface::hideRetry(){
    if(retryButton){DestroyWindow(retryButton);retryButton=nullptr;}
    if(window)KillTimer(window,probeTimer);
}
void Surface::offerRetry(bool waiting){
    if(!window||auxiliary)return;
    if(opening){KillTimer(window,openingTimer);opening=false;InvalidateRect(window,nullptr,TRUE);}
    const auto text=waiting?tr(L"Not responding · Reload interface (unsaved edits will be lost)",
        L"Нет ответа · Перезагрузить интерфейс (несохранённые правки будут потеряны)"):
        tr(L"Dashboard unavailable · Reload interface",L"Окно недоступно · Перезагрузить интерфейс");
    if(!retryButton){
        retryButton=CreateWindowExW(0,L"BUTTON",text,WS_CHILD|WS_TABSTOP|BS_PUSHBUTTON,
            0,0,1,1,window,HMENU(INT_PTR(retryId)),GetModuleHandleW(nullptr),nullptr);
        if(!retryButton)return;
        SendMessageW(retryButton,WM_SETFONT,WPARAM(GetStockObject(DEFAULT_GUI_FONT)),0);
    }
    SetWindowTextW(retryButton,text);
    if(waiting&&ready){
        send({{"rendererPing",++probeId}});
        SetTimer(window,probeTimer,3000,nullptr);
    }else KillTimer(window,probeTimer);
    placeRetry();
}
void Surface::placeRetry(){
    if(!retryButton||!window)return;
    RECT rc{};GetClientRect(window,&rc);
    int h=MulDiv(36,GetDpiForWindow(window),96);
    SetWindowPos(retryButton,HWND_TOP,4,4,std::max(1L,rc.right-8),std::min<LONG>(h,rc.bottom),
        SWP_SHOWWINDOW|SWP_NOACTIVATE);
}
void Surface::detach(){
    idle.cancel();closing.reset();backgrounded=false;
    if(opening&&window)KillTimer(window,openingTimer);
    opening=false;
    hideRetry();++incarnation;ready=false;loadingTerminal=loadedTerminal=loadingStudio=loadedStudio=loadingGuide=loadedGuide=loadingTools=loadedTools=false;
    // Invalidate all queued commands, approvals and import tokens first.
    inbox.clear();initialUrl.clear();invalidateFrames();lastConfig=nullptr;
    if(this==&primary){
        ++inputEpoch;housekeeping::clear();mail::open=false;rescue::stage={};pending=nullptr;challenge.clear();accepted.clear();++serial;
        connections::dock::cancel();connections::local::stop();connections::setup::guide.reset();
        if(window)KillTimer(window,console::timer);
    }
    if(controller)controller->Close();
    web.Reset();controller.Reset();
}
void Surface::retry(bool manual){
    if(!window||auxiliary)return;
    if(busy){deferFailure=true;return;}
    auto now=GetTickCount64();
    if(manual||now-lastFailure>90000)failures=0;
    lastFailure=now;
    targetPage=view;resumeNotice=true;
    detach();
    if(++failures>2||!connect())offerRetry(false);
}
// Load the board only for a visit to the editor. Resolve the factory and
// translations together, once per document, even if visits overlap. A late
// callback from a retired WebView must never signal a new window.
// Views refer to the current process module, valid until process exit.
static std::string_view embeddedText(int id){
    auto module=GetModuleHandleW(nullptr);
    auto r=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
    auto p=r?static_cast<const char*>(LockResource(LoadResource(module,r))):nullptr;
    return p?std::string_view(p,SizeofResource(module,r)):std::string_view{};
}
void Surface::loadModule(Module module){
    const bool guide=module==Module::Guide,tools=module==Module::Tools;
    auto& loading=tools?loadingTools:guide?loadingGuide:loadingStudio;
    if(auxiliary||!web||!ready||loading)return;
    const auto birth=incarnation;
    auto complete=[this,birth,guide,tools](bool ok){
        if(birth!=incarnation||!ready)return;
        (tools?loadingTools:guide?loadingGuide:loadingStudio)=false;
        (tools?loadedTools:guide?loadedGuide:loadedStudio)=ok;
        send({{tools?"toolModule":guide?"guideModule":"studioModule",ok}});
    };
    if(tools?loadedTools:guide?loadedGuide:loadedStudio){complete(true);return;}
    auto code=embeddedText(tools?116:guide?115:111);
    if(code.empty()){complete(false);return;}
    // No bridge payload, editor text, file path or other input is evaluated.
    string body="(()=>{\n";
    if(guide){
        if(!airkeep::editor::append(body,code)){complete(false);return;}
    }else body.append(code);
    if(tools)body.append("\n;globalThis.createAirTools=createAirTools;return true})()");
    else body.append(guide?"\n;globalThis.createActionGuide=createActionGuide;return true})()":"\n;Object.assign(globalThis,{createPulseStudio,studioEnglish,studioLocale});return true})()");
    auto script=wide(body);
    loading=true;
    if(FAILED(web->ExecuteScript(script.c_str(),Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
        [complete](HRESULT result,LPCWSTR json)->HRESULT{
            complete(SUCCEEDED(result)&&json&&!wcscmp(json,L"true"));
            return S_OK;
        }).Get())))complete(false);
}
// Load the two pinned, local terminal resources only on demand. No bytes from
// the bridge, user commands or terminal output are evaluated as JavaScript.
void Surface::loadTerminal(bool reconnect){
    if(auxiliary||!web||!ready||loadingTerminal)return;
    const auto birth=incarnation;
    auto complete=[this,birth,reconnect](bool ok){
        if(birth!=incarnation||!ready)return;
        loadingTerminal=false;loadedTerminal=ok;
        send({{"terminalAvailable",ok}});
        if(ok&&reconnect)send({{"rendererRestored",console::reconnect()}});
    };
    if(loadedTerminal){complete(true);return;}
    wstring script;
    auto module=GetModuleHandleW(nullptr);
    for(int id:{106,107}){
        auto res=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
        auto p=res?LockResource(LoadResource(module,res)):nullptr;
        if(!p){complete(false);return;}
        script+=wide(string(static_cast<const char*>(p),SizeofResource(module,res)))+L"\n;\n";
    }
    script+=L"typeof window.Terminal==='function'&&typeof window.FitAddon?.FitAddon==='function'";
    loadingTerminal=true;
    if(FAILED(web->ExecuteScript(script.c_str(),Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
        [complete](HRESULT hr,LPCWSTR json)->HRESULT{
            complete(SUCCEEDED(hr)&&json&&!wcscmp(json,L"true"));
            return S_OK;
        }).Get())))complete(false);
}
void Surface::economize(bool background){
    // Leave the renderer alive for terminal output, drafts and local prompts.
    // Older runtimes can still hide the controller without this optional hint.
    ComPtr<ICoreWebView2_19> modern;
    if(!web||FAILED(web.As(&modern)))return;
    COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL memoryTarget{};
    const auto desired=background?COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_LOW:COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL;
    if(FAILED(modern->get_MemoryUsageTargetLevel(&memoryTarget))||memoryTarget!=desired)
        modern->put_MemoryUsageTargetLevel(desired);
}
void Surface::bounds(){
    if(!window||!controller)return;
    RECT r{};GetClientRect(window,&r);
    // Keep a client-coloured resize target outside the child WebView.
    if(!auxiliary&&!IsZoomed(window)&&r.right>8&&r.bottom>8)InflateRect(&r,-4,-4);
    controller->put_Bounds(r);placeRetry();
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NCCREATE)SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
    auto surface=reinterpret_cast<Surface*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    return surface?surface->message(h,msg,wp,lp):DefWindowProcW(h,msg,wp,lp);
}
void Surface::finishClose(){
    // An operation may have started while the renderer was answering. Keep
    // the controller until the outcome and any pending approval can be seen.
    if(!auxiliary&&(housekeeping::worker.valid()||housekeeping::picking||!pending.is_null()||
       console::active()||connections::dock::active())){
        if(visible())ShowWindow(window,SW_MINIMIZE);
        return;
    }
    if(persistView&&!IsZoomed(window)&&!IsIconic(window)){
        RECT r{};
        if(GetWindowRect(window,&r)){
            remember(L"DeskWidth",r.right-r.left);remember(L"DeskHeight",r.bottom-r.top);
        }
    }
    shutdown();
}
#include "air_opening.hpp"
LRESULT Surface::message(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NCCALCSIZE){
        if(!wp)return 0;
        auto& rc=reinterpret_cast<NCCALCSIZE_PARAMS*>(lp)->rgrc[0];
        if(IsZoomed(h)){
            MONITORINFO mi{sizeof(mi)};
            if(GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi))rc=mi.rcWork;
        }
        return 0;
    }
    if(msg==WM_NCACTIVATE)return DefWindowProcW(h,msg,wp,-1);
    if(msg==WM_NCPAINT)return 0;
    if(msg==WM_ERASEBKGND){
        RECT rc{};GetClientRect(h,&rc);
        auto dc=reinterpret_cast<HDC>(wp);
        SetDCBrushColor(dc,appearance.base());
        FillRect(dc,&rc,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        return 1;
    }
    if(msg==WM_NCHITTEST){
        if(IsZoomed(h))return HTCLIENT;
        RECT rc{};GetWindowRect(h,&rc);
        int x=short(LOWORD(lp)),y=short(HIWORD(lp));
        bool l=x<rc.left+4,r=x>=rc.right-4,t=y<rc.top+4,b=y>=rc.bottom-4;
        if(t||b){
            if(x<rc.left+12)return t?HTTOPLEFT:HTBOTTOMLEFT;
            if(x>=rc.right-12)return t?HTTOPRIGHT:HTBOTTOMRIGHT;
            return t?HTTOP:HTBOTTOM;
        }
        if(opening&&!l&&!r&&y<rc.top+MulDiv(42,GetDpiForWindow(h),96))return HTCAPTION;
        return l?HTLEFT:r?HTRIGHT:HTCLIENT;
    }
    if(msg==WM_PAINT&&opening){
        PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);RECT rc{};GetClientRect(h,&rc);
        drawOpening({dc,int(std::max(96u,GetDpiForWindow(h)))},rc.right,rc.bottom,idle.restoring||resumeNotice,
                    awake::unlocked&&!history.empty());
        EndPaint(h,&ps);return 0;
    }
    if(msg==WM_TIMER&&wp==openingTimer){
        KillTimer(h,openingTimer);
        if(opening){
            if(ready)present(incarnation);
            else offerRetry(false);
        }
        return 0;
    }
    if(msg==WM_SIZE||msg==WM_SHOWWINDOW){
        const bool quiet=msg==WM_SIZE?wp==SIZE_MINIMIZED||!IsWindowVisible(h):!wp||IsIconic(h);
        if(!quiet)wakeDisplay();
        if(msg==WM_SIZE&&!quiet)bounds();
        if(controller&&(quiet!=backgrounded||msg==WM_SHOWWINDOW)){
            if(quiet&&!backgrounded)++guestGeneration;
            if(quiet!=backgrounded)cadence.previous=-1;
            if(!quiet&&ready){nextMetrics=nextLinux=nextInfo=0;cadence.checkPower=0;cadence.engage(GetTickCount64());}
            controller->put_IsVisible(!quiet&&!opening);economize(quiet);
            backgrounded=quiet;
        }
        if(msg==WM_SIZE)return 0;
    }
    if(msg==WM_GETMINMAXINFO){reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={660,540};return 0;}
    if(msg==WM_SETFOCUS&&controller&&!connections::dock::active()){controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);return 0;}
    if(msg==WM_TIMER&&wp==console::timer){if(ready)console::pump();return 0;}
    if(msg==WM_TIMER&&wp==probeTimer){if(retryButton&&ready)send({{"rendererPing",probeId}});return 0;}
    if(msg==WM_COMMAND&&LOWORD(wp)==retryId&&retryButton&&reinterpret_cast<HWND>(lp)==retryButton){retry(true);return 0;}
    if(msg==WM_APP+90){
        if(wp!=incarnation||window!=h)return 0;
        if(lp==COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_UNRESPONSIVE)offerRetry(true);
        else retry(false);
        return 0;
    }
    if(msg==WM_CLOSE){
        if(connections::dock::active()){
            connections::dock::cancel();ShowWindow(h,SW_HIDE);return 0;
        }
        if(console::active()){ShowWindow(h,SW_HIDE);return 0;}
        if(!auxiliary&&ready&&web&&!retryButton){
            if(!postFrame({{"checkClose",closing.ask(GetTickCount64())}})){
                closing.reset();
                if(visible())ShowWindow(h,SW_MINIMIZE);
            }
        }else finishClose();
        return 0;
    }
    if(msg==WM_APP+88){if(wp==incarnation){failed=true;detach();offerRetry(false);}return 0;}
    if(msg==WM_APP+89){
        if(inbox.empty()||busy)return 0;
        auto request=std::move(inbox.front());inbox.pop_front();
        if(ready||request["cmd"]=="ready"){
            busy=true;
            try{
                if(request.value("cmd","")=="answer"){
                    if(!pending.is_null()&&request.at("serial")==serial&&GetTickCount64()<expires){
                        auto original=std::move(pending);pending=nullptr;
                        if(request.at("yes")==true){
                            accepted=challenge;
                            request=std::move(original);
                            dispatch(request);
                        }else if(original.value("cmd","")=="guide")connections::setup::reject(original,"declined");
                        else if(original.value("cmd","")=="studio")send({{"studioResult",false}});
                        else sync();
                    }else {send({{"studioResult",false}});notice(tr(L"Confirmation expired",L"Время подтверждения истекло"));}
                }else dispatch(request);
            }catch(const Prompt& prompt){
                // Keep the validated request in the host. A reply can only replay that request once.
                pending=std::move(request);challenge=prompt.text;expires=GetTickCount64()+120000;
                J review={{"prompt",utf(challenge)},{"serial",++serial}};
                if(pending.value("cmd","")=="center"){
                    auto op=pending.value("op","");
                    if(center::installOp(op))review["installationReview"]=pending;
                    else if(op=="compact"||op=="move"||op=="delete"||op=="export"){
                        review["diskReview"]={{"op",op},{"machine",pending.value("machine","")},
                            {"backup",pending.value("backup","")},{"path",pending.value("path","")}};
                    }
                }
                send(review);
            }catch(...){notice(tr(L"Unable to apply changes. Check the selected values.",L"Проверьте выбранные значения."));sync();}
            accepted.clear();if(pending.is_null())challenge.clear();busy=false;
            if(window&&!inbox.empty())PostMessageW(window,WM_APP+89,0,0);
        }
        return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
HRESULT Surface::attach(HWND h,ICoreWebView2Controller* c){
    controller=c;appearance.applyController(c);failed=false;auto hr=c->get_CoreWebView2(&web);if(FAILED(hr))return hr;
    ComPtr<ICoreWebView2Settings> settings;
    if(SUCCEEDED(web->get_Settings(&settings))){
        ComPtr<ICoreWebView2Settings9> frame;
        if(SUCCEEDED(settings.As(&frame)))frame->put_IsNonClientRegionSupportEnabled(TRUE);
        settings->put_AreDevToolsEnabled(FALSE);settings->put_AreDefaultContextMenusEnabled(FALSE);
        settings->put_AreHostObjectsAllowed(FALSE);settings->put_IsStatusBarEnabled(FALSE);
        settings->put_AreDefaultScriptDialogsEnabled(FALSE);
    }
    EventRegistrationToken t{};
    const auto birth=incarnation;
    web->add_ProcessFailed(Callback<ICoreWebView2ProcessFailedEventHandler>(
        [this,h,birth](ICoreWebView2* sender,ICoreWebView2ProcessFailedEventArgs* args)->HRESULT{
            COREWEBVIEW2_PROCESS_FAILED_KIND kind{};
            if(window!=h||incarnation!=birth||web.Get()!=sender||!args||FAILED(args->get_ProcessFailedKind(&kind)))return S_OK;
            if(kind==COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED||
               kind==COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED||
               kind==COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_UNRESPONSIVE)
                PostMessageW(h,auxiliary?WM_APP+88:WM_APP+90,birth,kind);
            return S_OK;
        }).Get(),&t);
    auto navigation=std::make_shared<UINT64>(0);
    if(FAILED(web->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
        [this,h,birth,navigation](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* a)->HRESULT{
            if(h!=window||birth!=incarnation){a->put_Cancel(TRUE);return S_OK;}
            LPWSTR u{};a->get_Uri(&u);

            // NavigateToString bootstraps the packaged document using a data URI.
            if(u&&initialUrl.empty()&&(!wcscmp(u,L"about:blank")||
                std::wstring_view(u).starts_with(L"data:text/html;charset=utf-8;base64,"))&&
               SUCCEEDED(a->get_NavigationId(navigation.get())))initialUrl=u;
            else a->put_Cancel(TRUE);
            CoTaskMemFree(u);return S_OK;
        }).Get(),&t)))return E_FAIL;
    web->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>(
        [](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* a)->HRESULT{return a->put_Handled(TRUE);}).Get(),&t);
    web->add_PermissionRequested(Callback<ICoreWebView2PermissionRequestedEventHandler>(
        [](ICoreWebView2*,ICoreWebView2PermissionRequestedEventArgs* a)->HRESULT{return a->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);}).Get(),&t);
    if(FAILED(web->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
        [this,h,birth](ICoreWebView2* sender,ICoreWebView2WebMessageReceivedEventArgs* args)->HRESULT{
            if(h!=window||birth!=incarnation||web.Get()!=sender)return S_OK;
            LPWSTR source{},raw{};args->get_Source(&source);

            if(h==window&&source&&!initialUrl.empty()&&(!wcscmp(source,L"about:blank")||initialUrl==source)&&
               SUCCEEDED(args->get_WebMessageAsJson(&raw))&&raw&&wcslen(raw)<1400000){
                auto j=J::parse(utf(raw),nullptr,false);
                // Only board commits can carry two full sets of validated
                // workflows, queue and layout. Never enqueue two large saves.
                const bool commit=j.is_object()&&j.contains("cmd")&&j.at("cmd")=="studio";
                const bool oversized=wcslen(raw)>=320000;
                const bool queued=commit&&std::any_of(inbox.begin(),inbox.end(),[](auto& item){
                    return item.contains("cmd")&&item.at("cmd")=="studio";
                });
                if(j.is_object()&&(!auxiliary||wcslen(raw)<8192)&&inbox.size()<64&&!queued&&(commit||!oversized)){
                    if(!auxiliary&&j["cmd"]=="workspace"&&j.contains("op")&&j["op"]=="fileop"&&j.contains("action")&&j["action"]=="import"){
                        j.erase("source");
                        ComPtr<ICoreWebView2WebMessageReceivedEventArgs2> a2;
                        ComPtr<ICoreWebView2ObjectCollectionView> extra;
                        ComPtr<IUnknown> obj;ComPtr<ICoreWebView2File> dropped;UINT32 count{};LPWSTR filePath{};
                        if(SUCCEEDED(args->QueryInterface(IID_PPV_ARGS(&a2)))&&SUCCEEDED(a2->get_AdditionalObjects(&extra))&&extra&&
                           SUCCEEDED(extra->get_Count(&count))&&count==1&&SUCCEEDED(extra->GetValueAtIndex(0,&obj))&&obj&&
                           SUCCEEDED(obj.As(&dropped))&&SUCCEEDED(dropped->get_Path(&filePath))&&filePath)j["source"]=utf(filePath);
                        CoTaskMemFree(filePath);
                    }
                    if(j.contains("cmd")&&j["cmd"]=="ready")inbox.push_front(std::move(j));else inbox.push_back(std::move(j));
                    PostMessageW(h,WM_APP+89,0,0);
                }
            }
            CoTaskMemFree(source);CoTaskMemFree(raw);return S_OK;
        }).Get(),&t)))return E_FAIL;
    ComPtr<ICoreWebView2Controller4> drops;
    if(SUCCEEDED(controller.As(&drops)))drops->put_AllowExternalDrop(!auxiliary);
    bounds();backgrounded=IsIconic(h)!=FALSE;
    c->put_IsVisible(!backgrounded&&!opening);if(backgrounded)economize(true);
    // The executable is already mapped. Slice UTF-8 resources in place,
    // copy the short document only, and convert the code once for WebView2.
    const auto doc=embeddedText(auxiliary?auxiliary:101);
    auto at=doc.find("</head>");
    if(at==std::string_view::npos)return E_FAIL;
    auto prepareRoot=[this](string& shell){
        const auto root=shell.find("<html>");
        if(root!=string::npos)shell.insert(root+5,utf(appearance.attributes()));
    };
    if(auxiliary){
        const auto library=embeddedText(112);
        if(library.empty())return E_FAIL;
        string shell(doc.substr(0,at));
        shell.append("<script>\n").append(library).append("\n</script>").append(doc.substr(at));
        prepareRoot(shell);
        return web->NavigateToString(wide(shell).c_str());
    }
    // A data URI also appears in WebView2 navigation and message metadata.
    // Send only the inert shell there. Keep bundled code out of the URI,
    // execute once for this exact navigation, then release the source buffer.
    constexpr std::string_view beginScript="<script>",endScript="</script>";
    const auto first=doc.find(beginScript),last=doc.rfind(endScript);
    if(first==std::string_view::npos||last==std::string_view::npos||last<=first+beginScript.size())return E_FAIL;
    const auto style=doc.find("<style>"),styleEnd=doc.find("</style>");
    if(style==std::string_view::npos||styleEnd==std::string_view::npos||styleEnd<style+7||styleEnd>=first)return E_FAIL;
    const auto sharedStyle=embeddedText(108),feed=embeddedText(112),lookup=embeddedText(114);
    if(sharedStyle.empty()||feed.empty()||lookup.empty())return E_FAIL;
    auto bundle=std::make_shared<wstring>();
    {
        string theme(sharedStyle);
        theme.append("\n").append(doc.substr(style+7,styleEnd-style-7));
        string js;
        js.reserve(doc.size()+sharedStyle.size()+feed.size()+lookup.size()+4096);
        js+="document.querySelector('style').textContent=";
        js+=J(std::move(theme)).dump(-1,' ',false,J::error_handler_t::replace);
        js+=";\nglobalThis.airStudioPack=true;\n";
        js.append(feed).append("\n;\n").append(lookup).append("\n;\n");
        js.append(doc.substr(first+beginScript.size(),last-first-beginScript.size())).append("\n;true");
        *bundle=wide(js);
    }
    string shell(doc.substr(0,style+7));
    if(!appearance.contrast)shell+=appearance.light()?"html{background:#eaf3fb}":"html{background:#131b25}";
    shell.append(doc.substr(styleEnd,first-styleEnd)).append(doc.substr(last+endScript.size()));
    prepareRoot(shell);
    auto html=wide(shell);
    auto failure=[this,h,birth]{
        if(window==h&&incarnation==birth)
            PostMessageW(h,WM_APP+90,birth,COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED);
    };
    if(FAILED(web->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
        [this,h,birth,navigation,bundle,failure](ICoreWebView2* sender,ICoreWebView2NavigationCompletedEventArgs* event)->HRESULT{
            if(h!=window||birth!=incarnation||sender!=web.Get()||bundle->empty())return S_OK;
            UINT64 id{};
            if(!event||FAILED(event->get_NavigationId(&id))){failure();return S_OK;}
            if(initialUrl.empty()||id!=*navigation)return S_OK;
            wstring source;
            source.swap(*bundle);
            BOOL success=FALSE;
            if(FAILED(event->get_IsSuccess(&success))||!success){failure();return S_OK;}
            // All bytes are from this executable's embedded resources.
            // No settings, command arguments, URLs or user strings are code.
            if(FAILED(sender->ExecuteScript(source.c_str(),Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
                [failure](HRESULT result,LPCWSTR json)->HRESULT{
                    if(FAILED(result)||!json||wcscmp(json,L"true"))failure();
                    return S_OK;
                }).Get())))failure();
            return S_OK;
        }).Get(),&t)))return E_FAIL;
    return web->NavigateToString(html.c_str());
}
// A taskbar request is a one-shot destination. A fresh controller receives
// it only after initialization. Later navigation cancels a stale request.
void Surface::chart(int channel){
    if(channel<0||channel>1||auxiliary||!show(ready?-1:1))return;
    if(ready)send({{"barChart",channel}});
    else pendingChart=channel;
}
bool Surface::show(int target){
    if(IsUserAnAdmin())return false;
    pendingChart=-1;
    targetPage=target<0&&(idle.parked||idle.restoring)?0:target;
    if(window){
        if(!IsWindowVisible(window))ShowWindow(window,SW_SHOW);
        if(IsIconic(window))ShowWindow(window,SW_RESTORE);
        if(!IsIconic(window))wakeDisplay();
        SetForegroundWindow(window);if(target>=0)send({{"page",target},{"scope",utf(focus)},{"startupPage",target==3}});return true;
    }
    auto instance=GetModuleHandleW(nullptr);
    WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=proc;cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    cls.lpszClassName=L"WslPulseMain";cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    static auto brush=CreateSolidBrush(RGB(30,30,31));cls.hbrBackground=brush;RegisterClassW(&cls);
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int w=std::min<int>(setting(L"DeskWidth",MulDiv(1080,dpi,96)),work.right-work.left);
    int h=std::min<int>(setting(L"DeskHeight",MulDiv(850,dpi,96)),work.bottom-work.top);
    window=CreateWindowExW(0,cls.lpszClassName,L"Airkeep",WS_POPUP|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_CLIPCHILDREN,
        (work.left+work.right-w)/2,(work.top+work.bottom-h)/2,w,h,nullptr,nullptr,instance,this);
    if(!window)return false;
    appearance.frame(window);
    constexpr COLORREF noBorder=0xfffffffe; // DWMWA_COLOR_NONE
    DwmSetWindowAttribute(window,34,&noBorder,sizeof(noBorder));
    SetWindowPos(window,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
    if(pinned)SetWindowPos(window,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    ShowWindow(window,SW_SHOW);SetForegroundWindow(window);
    if(!connect())offerRetry(false);
    return true;
}
bool Surface::connect(){
    const auto birth=++incarnation;
    beginOpening();
    PWSTR folder{};
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&folder)))return false;
    wstring data=wstring(folder)+L"\\WSL Pulse\\WebView";
#ifdef PULSE_TEST
    data+=L"-Test";
    if(!persistView)data=std::filesystem::absolute(L"build/fixtures/PackagedWeb").wstring();
#endif
    CoTaskMemFree(folder);
    auto hr=CreateCoreWebView2EnvironmentWithOptions(nullptr,data.c_str(),nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
        [this,h=window,birth](HRESULT result,ICoreWebView2Environment* env)->HRESULT{
            if(h!=window||birth!=incarnation)return S_OK;
            webRuntime.clear();
            PWSTR version{};
            if(SUCCEEDED(result)&&env&&SUCCEEDED(env->get_BrowserVersionString(&version))&&version)
                webRuntime=utf(version);
            CoTaskMemFree(version);
            if(FAILED(result)||!env||FAILED(env->CreateCoreWebView2Controller(h,
                Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                [this,h,birth](HRESULT status,ICoreWebView2Controller* c)->HRESULT{
                    if(h==window&&birth==incarnation){
                        if(FAILED(status)||!c||FAILED(attach(h,c)))PostMessageW(h,WM_APP+88,birth,0);
                    }else if(c)c->Close();
                    return S_OK;
                }).Get())))PostMessageW(h,WM_APP+88,birth,0);
            return S_OK;
        }).Get());
    return SUCCEEDED(hr);
}
bool show(int target){return primary.show(target);}
void openMail(){
    if(!show(-1))return;
    if(primary.ready)mail::publish(true);else mail::requested=true;
}
void requestControl(int id){
    if(id==Status){startOperation(id);return;}
    if(!primary.window)return;
    primary.inbox.push_back({{"cmd","control"},{"machine",utf(stored(L"ManagedDistribution"))},{"index",id-StartProfile}});
    if(ready)PostMessageW(window,WM_APP+89,0,0);
}
void shutdown(){pulse::interactive::endAutomationRuntime();housekeeping::shutdown();if(diagnosis::trial.priority)inspector::finishPriority(false);mail::flush();chronicle::flush();diagnosis::disconnect();archive::detach();archive::file.reset();timeline::flush();primary.shutdown();}
}
