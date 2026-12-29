#pragma once
#include <windows.h>
#include <functional>
#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

// These objects never cross the dashboard or MCP bridge. They are assembled
// locally from a DPAPI-protected allowlist, once per execution.
namespace pulse::interactive {
struct Action {
    std::string op,selector,input;
    int type=0;
    unsigned delay=0; // Pre-action wait inside the same private page, in seconds.
    std::string route,match; // Local destinations and accessible captions, never accepted over MCP.
    std::string condition;
    unsigned waitSeconds=0;
    bool repaired=false;
    // Older connections may have a custom step name but no captured caption.
    // It may be used for a repair suggestion only, never as target identity.
    std::string repairHint;
    bool skipInput=false; // Explicitly omitted an optional input in this run.
};
// The worker requests a place for a manual browser step. The dashboard thread
// alone creates or reveals the main window. No COM pointer crosses apartments.
struct BrowserHost {
    std::atomic<bool> requested=false,cancelled=false;
    std::atomic<HWND> parent=nullptr;
};
struct Request {
    std::wstring target;
    std::vector<Action> actions;
    bool write=false;
    bool ru=false;
    std::wstring windowClass;
    std::shared_ptr<BrowserHost> host;
};
struct Result {
    bool ok=false;
    std::string code="blocked";
    int value=0;
};
using Alive=std::function<bool()>;
using Trace=std::function<void(int,const std::string&)>;
Result browser(const Request&,const Alive&,const Trace&);
// Undo the optional process-level MTA reference before monitor shutdown.
void endAutomationRuntime();

// The survey worker owns its private browser, controllers and HWNDs. Only
// bounds, explicit probe requests and bounded descriptions cross apartments.
struct WebTarget {
    std::string kind,selector,stability,hint,column,table,route,caption;
    bool beyond=false;
};
enum class GuideQuery { Probe, Locate, Options, Survey, Visit, Repair };
struct Checklist {
    unsigned revision=0;
    std::vector<Action> actions;
    GuideQuery query=GuideQuery::Probe;
    unsigned pageEpoch{};
    Alive consent;
};
struct Update {
    std::string code;
    WebTarget target;
    unsigned revision=0;
    std::vector<std::string> results;
    std::string status;
    std::vector<std::string> options;
    std::vector<WebTarget> survey;
    unsigned pageEpoch{};
    std::string startRoute;
};
struct WebGuide {
    std::mutex guard;
    RECT slot{};
    bool light=false;
    std::optional<Checklist> next;
    std::vector<Update> updates;
    std::atomic<bool> finish=false;
    std::atomic<bool> journey=false;
    std::wstring origin;
    // Changes on navigation (including fragments) and manual interaction.
    std::atomic<unsigned> epoch{1};
    void publish(Update value){
        std::lock_guard lock(guard);
        if(updates.size()<64)updates.push_back(std::move(value));
    }
};
Result guideBrowser(const Request&,const std::shared_ptr<WebGuide>&,const Alive&);

struct App {
    HWND window{};
    DWORD pid=0;
    std::wstring path,windowClass;
};
struct Pick {
    Action control;
    std::string code="blocked";
    RECT bounds{};
};
struct Element {
    Action control;
    std::string hint; // Optional local button caption. Never field values.
};
struct Inventory {
    std::string code="blocked";
    std::vector<Element> items;
    bool limited=false;
    unsigned ambiguous=0;
    std::vector<std::string> currentTabs;
};
// Private inspection of a saved connection. No command, field value or
// navigation address supplied by the editor is executed during repair.
struct Finding {
    std::string status,selector,caption;
    bool operator==(const Finding&)const=default;
};
struct Audit {
    std::string code="blocked";
    std::vector<Finding> steps;
    App window;
};
Audit auditSite(const Request&,const Alive&);
Audit auditWindow(const Request&,const Alive&);
struct Recorded {
    size_t index;
    unsigned delay;
    Element learned;
};
struct Recording {
    std::atomic<bool> pause=false,stop=false,cancel=false,ready=false,focused=false;
    bool light=false;
    std::atomic<unsigned> count=0;
    std::mutex stripLock;
    std::vector<std::pair<unsigned,std::string>> strip; // Local captions only. No UIA selectors or input.
};
struct Tape {
    std::string code="blocked";
    std::vector<Recorded> actions;
};
bool unlocked();
std::vector<App> windows();
Pick pick(const App&,const Alive&);
Result desktop(const Request&,const Alive&,const Trace&);
Tape record(const Request&,const std::shared_ptr<Recording>&);
Inventory inspect(const App&,const Alive&);
Inventory visitTab(const App&,const Action&,const Alive&,const Alive&);
inline bool sectionPath(const std::string& path){
    if(path.empty()||path.size()>180||path.front()!='/'||path.find("//")!=std::string::npos||
        path.find_first_not_of("/abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos)return false;
    auto text=path;int digits=0;
    for(char& c:text){
        if(c>='A'&&c<='Z')c+='a'-'A';
        if(c>='0'&&c<='9'){if(++digits>3)return false;}else digits=0;
    }
    std::erase_if(text,[](char c){return c=='-'||c=='_'||c=='/';});
    for(auto word:{"delete","remove","destroy","reset","purge","logout","signout","log-out","sign-out","token","verify","auth","password",
                   "download","upload","export","confirm","payment","purchase","checkout","approve","connect","request","subscribe","send","submit","disable","enable","revoke","cancel","install","execute","update","erase","signoff","unsubscribe","deactivate","paynow","outbound","redirect"})
        if(text.find(word)!=std::string::npos)return false;
    return true;
}
Result outlineWindow(const App&,const Alive&,bool draw=true);
Result reveal(const App&,const Action&,const Alive&,bool draw=true);
Update checkDesktop(const App&,const Checklist&,const Alive&);
Tape learn(const App&,bool,const std::shared_ptr<Recording>&);

}
