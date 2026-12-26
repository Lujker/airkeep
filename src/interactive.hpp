#pragma once
#include <windows.h>
#include <functional>
#include <atomic>
#include <memory>
#include <string>
#include <vector>

// These objects never cross the dashboard or MCP bridge. They are assembled
// locally from a DPAPI-protected allowlist, once per execution.
namespace pulse::interactive {
struct Action {
    std::string op,selector,input;
    int type=0;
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
struct Recorded {
    size_t index;
    unsigned delay;
};
struct Recording {
    std::atomic<bool> pause=false,stop=false,cancel=false,ready=false;
    std::atomic<unsigned> count=0;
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

}
