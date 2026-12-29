#pragma once
#include "core.hpp"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winternl.h>
#include <iphlpapi.h>
#include <psapi.h>
#pragma comment(lib,"psapi.lib")
#include <array>
#include <cstring>
#include <map>
#include <string_view>
#include <unordered_map>
#include <memory>
#include <utility>
#include <atomic>
#include <mutex>
#include <functional>

namespace pulse {
struct Handle {
    HANDLE value{};
    explicit Handle(HANDLE h = nullptr) : value(h) {}
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    ~Handle() { reset(); }
    void reset() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); value = nullptr; }
};

inline std::wstring systemFile(const wchar_t* name) {
    wchar_t path[MAX_PATH]{};
    auto n = GetSystemDirectoryW(path, MAX_PATH);
    if (!n || n >= MAX_PATH) return {};
    return std::wstring(path) + L"\\" + name;
}

using Output = std::optional<std::vector<std::wstring>>;
struct ScanPipe {
    std::mutex guard;
    std::string latest;
    std::atomic_bool cancel{};
};
// Registered by the desktop runtime. Recheck immediately before spawning a
// guest command, including probes that were queued before a manual stop.
inline bool (*allowGuest)(const std::wstring&)=nullptr;
inline Output capture(const std::wstring& exe, std::wstring cmd, bool bounded, bool utf8=false, DWORD timeout=6000,ScanPipe* progress=nullptr) {
    if (exe.empty()) return {};
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    Handle reader, writer;
    if (!CreatePipe(&reader.value, &writer.value, &sa, 65536) ||
        !SetHandleInformation(reader.value, HANDLE_FLAG_INHERIT, 0)) return {};
    Handle nullDevice(CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr));
    if (nullDevice.value == INVALID_HANDLE_VALUE) return {};
    STARTUPINFOEXW launch{};
    auto& si=launch.StartupInfo;
    si.cb=sizeof(launch);
    si.dwFlags=STARTF_USESTDHANDLES;
    si.hStdError=si.hStdInput=nullDevice.value;
    Handle signalRead,signalWrite;
    if(progress){
        if(!CreatePipe(&signalRead.value,&signalWrite.value,&sa,0)||!SetHandleInformation(signalWrite.value,HANDLE_FLAG_INHERIT,0))return {};
        si.hStdInput=signalRead.value;
    }
    si.hStdOutput=writer.value;
    // Sampling, catalog and terminal commands may overlap. Only pass this
    // command's standard streams. The default inheritance set is process-wide.
    HANDLE streams[]={writer.value,nullDevice.value,signalRead.value};
    SIZE_T size{};
    InitializeProcThreadAttributeList(nullptr,1,0,&size);
    if(!size)return {};
    std::vector<unsigned char> attributes(size);
    launch.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributes.data());
    if(!InitializeProcThreadAttributeList(launch.lpAttributeList,1,0,&size))return {};
    struct Cleanup {
        LPPROC_THREAD_ATTRIBUTE_LIST list;
        ~Cleanup(){DeleteProcThreadAttributeList(list);}
    } cleanup{launch.lpAttributeList};
    if(!UpdateProcThreadAttribute(launch.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
        streams,(progress?3:2)*sizeof(HANDLE),nullptr,nullptr))return {};
    PROCESS_INFORMATION process{};
    if(allowGuest && cmd.starts_with(L"wsl.exe -d ")){
        auto end=cmd.find(L' ',11);
        if(!allowGuest(cmd.substr(11,end-11)))return {};
    }
    if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,
        CREATE_NO_WINDOW|EXTENDED_STARTUPINFO_PRESENT,nullptr,nullptr,&si,&process))return {};
    Handle child(process.hProcess), thread(process.hThread);
    writer.reset();signalRead.reset();
    std::wstring output;
    std::string raw;
    auto stopAt = GetTickCount64() + timeout;
    // Do not wait for an exit while the producer is waiting for us to
    // drain its pipe. Keep the low idle polling rate for silent commands.
    std::array<char,16384> buf;
    const size_t limit=utf8?2097152u:65536u*sizeof(wchar_t);
    for (;;) {
        if(progress&&signalWrite.value&&progress->cancel.load()){
            DWORD sent{};WriteFile(signalWrite.value,"cancel\n",7,&sent,nullptr);
            signalWrite.reset();stopAt=GetTickCount64()+10000;
        }
        DWORD bytes{};
        if(!PeekNamedPipe(reader.value,nullptr,0,nullptr,&bytes,nullptr)||!bytes){
            auto wait=WaitForSingleObject(child.value,25);
            if(wait==WAIT_FAILED)return {};
            // The producer can finish and close the handle during the wait.
            if(!PeekNamedPipe(reader.value,nullptr,0,nullptr,&bytes,nullptr))bytes=0;
            if(wait==WAIT_OBJECT_0&&!bytes)break;
        }
        if(bytes){
            DWORD n{};
            if(!ReadFile(reader.value,buf.data(),std::min(bytes,DWORD(buf.size())),&n,nullptr)||
               !n||raw.size()+n>limit)return {};
            raw.append(buf.data(),n);
            if(utf8&&progress)while(raw.starts_with("~")){
                auto newline=raw.find('\n');if(newline==std::string::npos)break;
                std::lock_guard lock(progress->guard);
                progress->latest=raw.substr(1,newline-1);
                raw.erase(0,newline+1);
            }
        }
        if ((bounded||(progress&&!signalWrite.value)) && GetTickCount64() > stopAt) {
            // Stop waiting for the client. A submitted systemd job can still complete.
            TerminateProcess(child.value, 1);
            return {};
        }
    }
    DWORD code{};
    if (!GetExitCodeProcess(child.value, &code) || code) return {};
    if(!utf8){
        if(raw.size()%sizeof(wchar_t))return {};
        output.resize(raw.size()/sizeof(wchar_t));
        if(!raw.empty())std::memcpy(output.data(),raw.data(),raw.size());
    }else if(!raw.empty()) {
        auto n=MultiByteToWideChar(CP_UTF8,0,raw.data(),int(raw.size()),nullptr,0);
        if(n<=0) return {};
        output.resize(n);
        MultiByteToWideChar(CP_UTF8,0,raw.data(),int(raw.size()),output.data(),n);
    }
    return lines(output);
}

inline Output query(bool running) {
    return capture(systemFile(L"wsl.exe"),
        running ? L"wsl.exe --list --running --quiet" : L"wsl.exe --list --quiet", true);
}

struct Inventory {
    bool known = false;
    std::vector<Distribution> entries;
    int count() const {
        return int(std::count_if(entries.begin(), entries.end(), [](const auto& d){return d.running;}));
    }
};

inline Inventory inspect() {
    auto all = query(false);
    if (!all) return {};
    auto up = query(true);
    if (!up) return {};
    return {true, combine(*all, *up)};
}

inline Number value(FILETIME t) {
    return (Number(t.dwHighDateTime) << 32) | t.dwLowDateTime;
}

inline std::optional<Ticks> readCpu() {
    FILETIME i{}, k{}, u{};
    if (!GetSystemTimes(&i, &k, &u)) return {};
    return Ticks{value(i), value(k), value(u)};
}

// Use the process snapshot because protected VMs may deny OpenProcess.
// Collect per-process details only for a visible resource view.
struct App {
    std::wstring name;
    DWORD pid=0;
    int count=1;
    Number ram=0;
    double cpu=-1;
};
// A detailed sample can read I/O and metadata while the same verified
// process handle is open. The callback never owns or retains the handle.
using ProcessVisitor=std::function<void(DWORD,Number,HANDLE)>;
struct Processes {
    bool summary=false;
    std::map<DWORD,std::pair<Number,Number>> times;
    std::vector<App> items;
    Number last=0;
    void add(const SYSTEM_PROCESS_INFORMATION& p,const Processes& before,Number elapsed,const ProcessVisitor& visit={}) {
        DWORD pid=DWORD(ULONG_PTR(p.UniqueProcessId));
        App row{std::wstring(p.ImageName.Buffer,p.ImageName.Length/sizeof(wchar_t)),pid,1,p.WorkingSetSize};
        Handle h(before.summary?nullptr:OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid));
        FILETIME birth{},end{},kernel{},user{};
        bool read=h.value && GetProcessTimes(h.value,&birth,&end,&kernel,&user);
        if(read&&visit){
            // A PID can be reused between the snapshot and OpenProcess.
            // Discard the mixed row; the next snapshot will show the new app.
            static_assert(offsetof(SYSTEM_PROCESS_INFORMATION,ImageName)==56);
            Number capturedBirth{};
            memcpy(&capturedBirth,reinterpret_cast<const BYTE*>(&p)+32,8);
            if(capturedBirth&&capturedBirth!=value(birth))return;
            visit(pid,value(birth),h.value);
        }
        if(!read&&(before.summary||!_wcsicmp(row.name.c_str(),L"vmmemWSL")||!_wcsicmp(row.name.c_str(),L"vmmem"))){
            // The x64 NT process snapshot includes creation/user/kernel times immediately before ImageName.
            static_assert(offsetof(SYSTEM_PROCESS_INFORMATION,ImageName)==56);
            auto bytes=reinterpret_cast<const BYTE*>(&p);
            memcpy(&birth,bytes+32,8);memcpy(&user,bytes+40,8);memcpy(&kernel,bytes+48,8);
            FILETIME now{};GetSystemTimeAsFileTime(&now);
            read=value(birth)>0&&value(birth)<=value(now);
        }
        if(read){
            auto sum=value(kernel)+value(user);
            auto it=before.times.find(pid);
            if(elapsed && it!=before.times.end() && it->second.first==value(birth) && sum>=it->second.second)
                row.cpu=std::min(100.,100.*double(sum-it->second.second)/double(elapsed));
            times[pid]={value(birth),sum};
        }
        items.push_back(std::move(row));
    }
    std::vector<App> groupedItems()const{
        // Keys borrow the original snapshot only for the duration of this call.
        std::unordered_map<std::wstring_view,size_t> index;
        std::vector<App> result;
        for(const auto& row:items){
            auto [it,first]=index.try_emplace(row.name,result.size());
            if(first){result.push_back(row);continue;}
            auto& app=result[it->second];
            ++app.count;
            app.ram+=row.ram;
            if(row.cpu>=0)app.cpu=std::max(0.,app.cpu)+row.cpu;
        }
        return result;
    }
    static bool precedes(const App& a,const App& b,bool cpu){
        return cpu&&a.cpu!=b.cpu?a.cpu>b.cpu:a.ram>b.ram;
    }
    std::vector<App> ranked(bool grouped,bool cpu) const {
        auto result=grouped?groupedItems():items;
        std::stable_sort(result.begin(),result.end(),[cpu](const App& a,const App& b){return precedes(a,b,cpu);});
        return result;
    }
    // Dashboard, history and diagnostics all need both short lists.
    // Group once, then keep the first K in stable order without two full sorts.
    auto leaders(size_t limit,bool omitVm)const{
        std::array<std::vector<App>,2> result;
        if(!limit)return result;
        auto grouped=groupedItems();
        for(size_t k=0;k<2;++k){
            std::vector<const App*> best;
            best.reserve(std::min(limit,grouped.size())+1);
            for(const auto& app:grouped){
                if(omitVm&&(app.name.empty()||!_wcsicmp(app.name.c_str(),L"vmmemWSL")||!_wcsicmp(app.name.c_str(),L"vmmem")))continue;
                if(best.size()==limit&&!precedes(app,*best.back(),k!=0))continue;
                auto pos=best.begin();
                while(pos!=best.end()&&!precedes(app,**pos,k!=0))++pos;
                best.insert(pos,&app);
                if(best.size()>limit)best.pop_back();
            }
            for(const auto* item:best)result[k].push_back(*item);
        }
        return result;
    }
};
#include "process_budget.hpp"
inline std::optional<Number> resident(Processes* detail=nullptr,PulseCosts* costs=nullptr,ULONG* hint=nullptr,const ProcessVisitor& visit={}) {
    // Reuse the last successful size, not the snapshot itself. On a busy PC
    // a fixed 512 KiB allocation often needs an immediate second NT query.
    // Sampling the monitor inside this allocation would charge the NT query
    // buffer to its steady usage. Read its own counters before that allocation.
    PROCESS_MEMORY_COUNTERS_EX own{};
    const bool captured=costs&&costs->client==GetCurrentProcessId()&&
        GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&own),sizeof(own));
    std::vector<unsigned char> data(hint&&*hint?*hint:512 * 1024);
    for (;;) {
        ULONG required{};
        auto rc = NtQuerySystemInformation(SystemProcessInformation,
            data.data(), ULONG(data.size()), &required);
        if (rc >= 0) {
            if(hint&&required)*hint=std::clamp<ULONG>(required+131072,524288,8388608);
            break;
        }
        if (required <= data.size() || required > 64 * 1024 * 1024) return {};
        data.resize(required + 65536);
    }
    Processes current;
    if(detail) {
        current.summary=detail->summary;
        if(auto t=readCpu()) current.last=t->kernel+t->user;
    }
    Number elapsed=detail && current.last>detail->last?current.last-detail->last:0;
    Number specific{}, legacy{};
    for (size_t pos=0; pos+sizeof(SYSTEM_PROCESS_INFORMATION)<=data.size();) {
        auto p = reinterpret_cast<const SYSTEM_PROCESS_INFORMATION*>(data.data()+pos);
        auto& n = p->ImageName;
        if(costs)costs->observe(*p);
        if(detail && n.Buffer && n.Length && p->UniqueProcessId) current.add(*p,*detail,elapsed,visit);
        if (n.Buffer && p->SessionId == 0) {
            if (n.Length == 16 && !_wcsnicmp(n.Buffer,L"vmmemWSL",8)) specific += p->WorkingSetSize;
            if (n.Length == 10 && !_wcsnicmp(n.Buffer,L"vmmem",5)) legacy += p->WorkingSetSize;
        }
        if (!p->NextEntryOffset) break;
        pos += p->NextEntryOffset;
    }
    if(detail) *detail=std::move(current);
    if(costs){
        auto& self=costs->parts[PulseCosts::MonitorApp];
        if(captured&&self.count==1){self.privateBytes=own.PrivateUsage;self.working=own.WorkingSetSize;}
        costs->finish(!specific&&legacy);
    }
    return specific ? specific : legacy;
}

struct Traffic { Number down, up; };
class Network {
    std::map<Number,Traffic> previous;
    ULONGLONG stamp = 0;
public:
    std::optional<Traffic> sample() {
        MIB_IF_TABLE2* raw{};
        if (GetIfTable2(&raw) != NO_ERROR) return {};
        std::unique_ptr<MIB_IF_TABLE2, decltype(&FreeMibTable)> table(raw, FreeMibTable);
        auto now = GetTickCount64();
        std::map<Number,Traffic> current;
        Traffic delta{};
        for (ULONG i=0; i<table->NumEntries; ++i) {
            const auto& row = table->Table[i];
            if (row.OperStatus != IfOperStatusUp || !row.InterfaceAndOperStatusFlags.HardwareInterface)
                continue;
            auto id = row.InterfaceLuid.Value;
            current[id] = {row.InOctets, row.OutOctets};
            if (auto it=previous.find(id); it!=previous.end()) {
                auto old = it->second;
                if (row.InOctets >= old.down) delta.down += row.InOctets - old.down;
                if (row.OutOctets >= old.up) delta.up += row.OutOctets - old.up;
            }
        }
        previous.swap(current);
        auto before = std::exchange(stamp, now);
        if (!before || now == before || previous.empty()) return {};
        auto ms = now - before;
        return Traffic{delta.down * 1000 / ms, delta.up * 1000 / ms};
    }
};

struct Sample {
    int cpu = -1, memory = -1;
    Number available = 0, total = 0;
    std::optional<Number> vm;
    std::optional<Traffic> network;
    Advice advice = Advice::Unknown;
};

class Monitor {
    Network network;
    Pressure pressure;
    std::optional<Ticks> previous;
    ULONG hint{};
public:
    Sample read(Processes* detail=nullptr,PulseCosts* costs=nullptr,const ProcessVisitor& visit={}) {
        Sample s;
        auto t = readCpu();
        if (previous && t) s.cpu = utilization(*previous,*t).value_or(-1);
        previous = t;
        MEMORYSTATUSEX m{};
        m.dwLength = sizeof(m);
        if (GlobalMemoryStatusEx(&m)) {
            s.memory = int(m.dwMemoryLoad);
            s.available = m.ullAvailPhys;
            s.total = m.ullTotalPhys;
        }
        s.vm = resident(detail,costs,&hint,visit);
        s.network = network.sample();
        s.advice = pressure.update(s.cpu, s.memory);
        return s;
    }
};
}
