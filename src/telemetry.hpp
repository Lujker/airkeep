#pragma once
#include "runtime.hpp"
#include "engine_time.hpp"
#pragma warning(push)
#pragma warning(disable:4459)
#include <json.hpp>
#pragma warning(pop)
#include <tcpestats.h>
#include <pdh.h>
#include <psapi.h>
#pragma comment(lib,"psapi.lib")
#include <winioctl.h>
#include <gdiplus.h>
#include <tlhelp32.h>
#include <wincrypt.h>
#include <charconv>
#include <cmath>
#include <deque>
#include <functional>
#include <filesystem>

namespace dashboard {
using namespace pulse;
using std::wstring;
using std::string;
using std::to_wstring;
using J=nlohmann::json;
inline string utf(const wstring& x) {
    string s(WideCharToMultiByte(CP_UTF8,0,x.data(),int(x.size()),nullptr,0,nullptr,nullptr),0);
    WideCharToMultiByte(CP_UTF8,0,x.data(),int(x.size()),s.data(),int(s.size()),nullptr,nullptr);
    return s;
}
inline wstring wide(const string& s) {
    wstring w(MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0),0);
    MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),w.data(),int(w.size()));return w;
}
inline wstring dump(const J& j) {return wide(j.dump(-1,' ',false,J::error_handler_t::replace));}
inline J load(const wchar_t* keyName,J fallback) {
    auto j=J::parse(utf(stored(keyName)),nullptr,false);
    return j.type()==fallback.type()?j:fallback;
}
inline J linesJson(const Output& o) {
    J a=J::array();if(o) for(auto& x:*o) a.push_back(utf(x));return a;
}
inline wstring pathOf(HANDLE h) {
    wchar_t file[32768];DWORD len=32768;
    if(!QueryFullProcessImageNameW(h,0,file,&len)) return {};
    return {file,len};
}
inline string appName(const wstring& path,const wchar_t* field=L"FileDescription") {
    DWORD unused{},len=GetFileVersionInfoSizeW(path.c_str(),&unused);
    if(!len||len>4*1024*1024) return {};
    std::vector<BYTE> data(len);
    if(!GetFileVersionInfoW(path.c_str(),0,len,data.data()))return {};
    struct Translation { WORD lang,code; };
    Translation* t{};UINT n{};wchar_t* name{};
    if(!VerQueryValueW(data.data(),L"\\VarFileInfo\\Translation",reinterpret_cast<void**>(&t),&n)||n<sizeof(*t))return {};
    auto tag=std::format(L"\\StringFileInfo\\{:04x}{:04x}\\{}",t->lang,t->code,field);
    if(VerQueryValueW(data.data(),tag.c_str(),reinterpret_cast<void**>(&name),&n)&&n>1&&n<256)return utf(name);
    return {};
}
inline string encodePng(int w,int h,BYTE* pixels,DWORD limit=32768) {
    Gdiplus::Bitmap icon(w,h,w*4,PixelFormat32bppPARGB,pixels);
    ComPtr<IStream> stream;
    CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    if(FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&stream))||icon.Save(stream.Get(),&png)!=Gdiplus::Ok)return {};
    STATSTG stat{};
    if(FAILED(stream->Stat(&stat,STATFLAG_NONAME))||stat.cbSize.QuadPart>limit)return {};
    DWORD n=stat.cbSize.LowPart,len{};
    std::vector<BYTE> b(n);ULONG got{};
    if(FAILED(stream->Seek({},STREAM_SEEK_SET,nullptr))||FAILED(stream->Read(b.data(),n,&got))||got!=n)return {};
    auto flags=CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF;
    if(!CryptBinaryToStringA(b.data(),n,flags,nullptr,&len)||!len)return {};
    string data(len,0);if(!CryptBinaryToStringA(b.data(),n,flags,data.data(),&len))return {};
    data.resize(len);return data;
}
inline string appIcon(const wstring& path) {
    ComPtr<IShellItemImageFactory> item;
    HBITMAP image{};
    if(FAILED(SHCreateItemFromParsingName(path.c_str(),nullptr,IID_PPV_ARGS(&item)))||
       FAILED(item->GetImage({64,64},SIIGBF_ICONONLY,&image)))return {};
    BITMAP bm{};
    GetObjectW(image,sizeof(bm),&bm);
    int w=bm.bmWidth,h=bm.bmHeight;
    if(w<1||w>256||h<1||h>256){DeleteObject(image);return {};}
    BITMAPINFO dib{};auto& header=dib.bmiHeader;
    header.biSize=sizeof(header);header.biWidth=w;header.biHeight=-h;
    header.biPlanes=1;header.biBitCount=32;header.biCompression=BI_RGB;
    std::vector<BYTE> pixels(w*h*4);
    auto dc=GetDC(nullptr);
    int copied=GetDIBits(dc,image,0,h,pixels.data(),&dib,DIB_RGB_COLORS);
    ReleaseDC(nullptr,dc);DeleteObject(image);
    if(copied!=h)return {};
    return encodePng(w,h,pixels.data());
}
// Optional NVML backend. Load only the copy installed in the Windows system directory.
#include "counters.hpp"
// Format 1. One program table per complete frame, shared only within that
// frame. A dropped frame or a return from the tray cannot alias a new process
// to an old path. Keep PID + full birth identity as a string (FILETIME exceeds
// JS safe integers). Icons keep their own acknowledged token dictionary.
#include "process_rows.hpp"
struct ProcessTable {
    std::map<std::pair<string,string>,size_t> slots;
    J programs=J::array();
    ProcessRows local;
    ProcessRows& rows;
    explicit ProcessTable(size_t count,ProcessRows* stream=nullptr):rows(stream?*stream:local){rows.start(count);}
    ProcessTable(const ProcessTable&)=delete;
    ProcessTable& operator=(const ProcessTable&)=delete;
    size_t program(string exe,const string& name,const string& path){
        auto [it,fresh]=slots.try_emplace({path,std::move(exe)},programs.size());
        if(fresh)programs.push_back(J::array({it->first.second,name,it->first.first}));
        return it->second;
    }
    void add(string id,DWORD pid,size_t slot,double ram,double cpu,double disk=-1,double net=-1,
             DWORD parent=0,DWORD threads=0,bool vm=false){
        // Keep the order in sync with receiveProcesses in dashboard.html.
        // Missing counters are distinct from measured zero. Trailing parent,
        // thread and VM fields are optional for short samples.
        rows.append(std::move(id),pid,slot,ram,cpu,disk,net,parent,threads,vm);
    }
    void finish(J& out){
        out["processFormat"]=1;
        out["programs"]=std::move(programs);
        rows.finish();
        // Synchronous JSON consumers have no outgoing frame.
        if(&rows==&local)out["rows"]=rows.snapshot();
        else out.erase("rows"); // replace the sampler’s initial empty array in the envelope
    }
};
struct Sampler {
    Processes processes;
    Monitor monitor;
    std::unique_ptr<Counters> counters;
    // Tokens are scoped to this sampler, never to a PID. Only an acknowledged
    // Resources frame can make the next frame omit an unchanged PNG.
    using IconKeys=std::set<uint64_t>;
    struct Meta{string name,icon;uint64_t token{};};
    uint64_t nextToken{};
    ULONGLONG detailUsed{};
    void releaseDetails(ULONGLONG now){
        if(!detailUsed||now<detailUsed||now-detailUsed<60000)return;
        detailUsed=0;meta.clear();extra.clear();lastIO.clear();lastBytes.clear();
        if(!processes.summary)processes={};
    }
    static void attachIcon(J& out,IconKeys& visible,const IconKeys& known,const string& path,const Meta& item){
        if(item.icon.empty()||!visible.insert(item.token).second||known.contains(item.token))return;
        out["icons"][path]=item.icon;
    }
    struct Extra {
        Number birth{};
        wstring path;
        std::optional<Number> io;
    };
    // Only the most recent process set is eligible for path reuse.
    std::map<DWORD,Extra> extra;
    size_t handleReads{},pathReads{};
    void enrich(std::map<DWORD,Extra>& next,DWORD pid,Number birth,HANDLE h){
        ++handleReads;
        auto& current=next[pid];current.birth=birth;
        auto old=extra.find(pid);
        if(birth&&old!=extra.end()&&old->second.birth==birth&&!old->second.path.empty())
            current.path=old->second.path;
        else{
            ++pathReads;
            auto path=pathOf(h);
            if(path.size()>3&&path[1]==L':'&&GetDriveTypeW(path.substr(0,3).c_str())==DRIVE_FIXED)
                current.path=std::move(path);
        }
        IO_COUNTERS c{};
        if(GetProcessIoCounters(h,&c))current.io=c.ReadTransferCount+c.WriteTransferCount;
    }
    static constexpr size_t maxImages=600;
    std::map<wstring,Meta> meta;
    void trimImages(){
        // Keep artwork for live programs when there is churn. Clearing the
        // whole cache forced all visible PNGs through the WebView again.
        if(meta.size()<maxImages)return;
        std::set<std::wstring_view> used;
        for(const auto& [pid,entry]:extra)if(!entry.path.empty())used.insert(entry.path);
        std::erase_if(meta,[&](const auto& entry){return !used.contains(entry.first);});
    }
    std::map<string,Number> lastIO;
    using Connection=std::array<DWORD,5>;
    std::map<Connection,Number> lastBytes;
    // Read existing TCP counters only. Never enable tracing or elevate Airkeep.
    std::map<DWORD,double> tcpRates(ULONGLONG ms){
        std::map<DWORD,double> rates;
        DWORD length{};
        GetExtendedTcpTable(nullptr,&length,FALSE,AF_INET,TCP_TABLE_OWNER_PID_CONNECTIONS,0);
        if(!length||length>16777216)return rates;
        std::vector<BYTE> buffer(length);
        if(GetExtendedTcpTable(buffer.data(),&length,FALSE,AF_INET,TCP_TABLE_OWNER_PID_CONNECTIONS,0))return rates;
        auto table=reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(buffer.data());
        std::map<Connection,Number> current;
        for(DWORD i=0;i<table->dwNumEntries;++i){
            const auto& c=table->table[i];
            if(c.dwState!=MIB_TCP_STATE_ESTAB)continue;
            MIB_TCPROW row{};
            row.dwState=c.dwState;row.dwLocalAddr=c.dwLocalAddr;row.dwLocalPort=c.dwLocalPort;
            row.dwRemoteAddr=c.dwRemoteAddr;row.dwRemotePort=c.dwRemotePort;
            TCP_ESTATS_DATA_RW_v0 flags{};TCP_ESTATS_DATA_ROD_v0 data{};
            auto result=GetPerTcpConnectionEStats(&row,TcpConnectionEstatsData,
                reinterpret_cast<PUCHAR>(&flags),0,sizeof(flags),nullptr,0,0,reinterpret_cast<PUCHAR>(&data),0,sizeof(data));
            if(result==ERROR_ACCESS_DENIED)break;
            if(result||!flags.EnableCollection)continue;
            Connection id{c.dwOwningPid,c.dwLocalAddr,c.dwLocalPort,c.dwRemoteAddr,c.dwRemotePort};
            auto bytes=data.DataBytesIn+data.DataBytesOut;
            current[id]=bytes;
            if(ms&&lastBytes.contains(id)&&bytes>=lastBytes.at(id))
                rates[c.dwOwningPid]+=double(bytes-lastBytes.at(id))*1000./double(ms)/1048576.;
        }
        lastBytes.swap(current);return rates;
    }
    ULONGLONG stamp{};
    ULONGLONG ioSample{},volumesDue{};
    std::map<std::pair<DWORD,Number>,Number> overviewIO;
    J busiestIO;
    J volumes=J::array();
    J read(bool details,int widgets=0,const IconKeys& known={},bool extended=false,ProcessRows* stream=nullptr) {
        Apartment apartment;
        processes.summary=!details&&(widgets&1);
        handleReads=pathReads=0;
        decltype(extra) currentExtra;
        ProcessVisitor visit;
        if(details)visit=[&](DWORD pid,Number birth,HANDLE h){enrich(currentExtra,pid,birth,h);};
        auto m=monitor.read(details||processes.summary?&processes:nullptr,nullptr,visit);
        if(details&&m.vm)extra.swap(currentExtra);
        J out={{"total",m.total/1073741824.},{"memory",(m.total-m.available)/1073741824.},{"cpu",m.cpu},{"rows",J::array()}};
        out["logical"]=GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
        if(m.vm)out["vmGB"]=*m.vm/1073741824.;
        if(m.network){out["down"]=m.network->down/1048576.;out["up"]=m.network->up/1048576.;}
        if(!counters)counters=std::make_unique<Counters>();
        counters->read(out,processes.summary,extended);
        auto now=GetTickCount64();
        // Overview never requests command lines, executable paths, icons or TCP tables.
        if(details&&!m.vm){out["processScanFailed"]=true;return out;}
        if(processes.summary&&m.vm){
            J top=J::array();
            auto leaders=processes.leaders(3,true);
            for(bool byCpu:{false,true}){
                for(auto& app:leaders[byCpu?1:0]){
                    if(byCpu?app.cpu<=0:app.ram==0)break;
                    top.push_back({{"exe",utf(app.name)},{"count",app.count},{"key",byCpu?"cpu":"mem"},
                        {"value",byCpu?app.cpu:app.ram/1048576.}});
                }
            }
            for(auto& app:processes.items)if(app.pid==counters->peakProcess){
                top.push_back({{"exe",utf(app.name)},{"key","gpu"},{"value",counters->peakEngine}});
                break;
            }
            // Read I/O less frequently. Process I/O includes cached and device traffic.
            if(now-ioSample>=5000||!ioSample){
                decltype(overviewIO) current;
                double best=0;
                busiestIO=nullptr;
                for(auto& app:processes.items){
                    auto birth=processes.times.find(app.pid);
                    if(birth==processes.times.end())continue;
                    Handle h(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,app.pid));
                    IO_COUNTERS c{};
                    FILETIME start{},end{},kernel{},user{};
                    if(!h.value||!GetProcessTimes(h.value,&start,&end,&kernel,&user)||
                       value(start)!=birth->second.first||!GetProcessIoCounters(h.value,&c))continue;
                    auto identity=std::make_pair(app.pid,value(start));
                    auto bytes=c.ReadTransferCount+c.WriteTransferCount;
                    current[identity]=bytes;
                    auto previous=overviewIO.find(identity);
                    if(previous==overviewIO.end()||bytes<=previous->second||now-ioSample>30000)continue;
                    auto rate=(bytes-previous->second)*1000./double(now-ioSample)/1048576.;
                    if(rate>best){
                        best=rate;
                        busiestIO={{"exe",utf(app.name)},{"key","io"},{"value",best}};
                    }
                }
                ioSample=now;overviewIO.swap(current);
            }
            if(!busiestIO.is_null())top.push_back(busiestIO);
            out["leaders"]=std::move(top);
        }
        if(widgets&2){
            if(now>=volumesDue){
                volumes=J::array();volumesDue=now+30000;
                auto drives=GetLogicalDrives();
                for(int i=0;i<26;++i)if(drives&(1u<<i)){
                    wstring root=L"A:\\";root[0]=wchar_t(L'A'+i);
                    ULARGE_INTEGER freeBytes{},total{};
                    if(GetDriveTypeW(root.c_str())==DRIVE_FIXED&&GetDiskFreeSpaceExW(root.c_str(),&freeBytes,&total,nullptr)&&total.QuadPart)
                        volumes.push_back({{"drive",utf(root.substr(0,2))},{"free",freeBytes.QuadPart/1048576.},{"total",total.QuadPart/1048576.}});
                }
            }
            out["volumes"]=volumes;
        }
        auto tcp=details?tcpRates(now-stamp):std::map<DWORD,double>{};
        std::map<string,Number> io;
        int budget=24;
        IconKeys visible;
        if(!details)releaseDetails(now);
        else detailUsed=now;
        if(details)trimImages();
        std::map<DWORD,DWORD> parents,threadCounts;
        if(details){
            Handle snap(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));
            PROCESSENTRY32W pe{sizeof(pe)};
            if(Process32FirstW(snap.value,&pe))do{
                parents[pe.th32ProcessID]=pe.th32ParentProcessID;threadCounts[pe.th32ProcessID]=pe.cntThreads;
            }while(Process32NextW(snap.value,&pe));
        }
        if(details){
            ProcessTable table(processes.items.size(),stream);
            for(auto& p:processes.items){
                const bool vm=!_wcsicmp(p.name.c_str(),L"vmmemWSL")||!_wcsicmp(p.name.c_str(),L"vmmem");
                Number birth=processes.times.contains(p.pid)?processes.times.at(p.pid).first:0;
                auto id=std::format("p{}-{}",p.pid,birth);
                DWORD parent=0;
                if(auto it=parents.find(p.pid);it!=parents.end()&&processes.times.contains(it->second)&&
                   processes.times.at(it->second).first<=birth)parent=it->second;
                string label,file;
                double rate=-1;
                if(auto found=extra.find(p.pid);birth&&found!=extra.end()&&found->second.birth==birth){
                    auto& info=found->second;
                    auto& path=info.path;
                    if(!path.empty()){
                        if(meta.size()<maxImages&&!meta.contains(path)&&budget-->0)meta[path]={appName(path),appIcon(path),++nextToken};
                        file=utf(path);
                        if(auto it=meta.find(path);it!=meta.end()){
                            label=it->second.name;attachIcon(out,visible,known,file,it->second);
                        }
                    }
                    if(info.io){
                        auto bytes=*info.io;io[id]=bytes;
                        if(auto old=lastIO.find(id);old!=lastIO.end()&&bytes>=old->second&&now>stamp&&now-stamp<=30000)
                            rate=(bytes-old->second)*1000./double(now-stamp)/1048576.;
                    }
                }
                const auto slot=table.program(utf(p.name),label,file);
                table.add(std::move(id),p.pid,slot,p.ram/1048576.,p.cpu,rate,
                          tcp.contains(p.pid)?tcp.at(p.pid):-1.,parent,threadCounts.contains(p.pid)?threadCounts.at(p.pid):0,vm);
            }
            table.finish(out);
            out["iconKeys"]=visible;out["iconDelta"]=!known.empty();
        }
        lastIO.swap(io);stamp=now;return out;
    }
};
// Fixed read-only probes, never pass process names or UI strings to a Linux shell.
inline bool mayReadGuest(const wstring& name){
    // Recheck the hold after the potentially slow WSL inventory command.
    return eligible(name)&&!guestBlocked(name)&&runningNow(name)&&!guestBlocked(name);
}
inline J startupUnits(const wstring& name){
    J result={{"machine",utf(name)}};
    if(!eligible(name)||guestBlocked(name))return result;
    auto c=readCatalog(name,guestBlocked);
    if(c.running&&(c.userOk||c.systemOk)){
        auto& units=result["units"];units=J::array();
        for(auto& u:c.units)if(addressable(u))
            units.push_back({{"id",utf(u.id())},{"state",utf(u.active)},{"start",utf(u.startup)}});
    }
    return result;
}
inline void setDiskUsage(J& out,const Output& usage){
    if(usage&&usage->size()>1){
        std::wistringstream in(usage->back());wstring dev;double total{},used{};
        if(in>>dev>>total>>used){out["usedMB"]=used/1024.;out["totalMB"]=total/1024.;}
    }
}
inline J diskUsage(const wstring& name){
    J out={{"machine",utf(name)},{"diskOnly",true}};
    if(mayReadGuest(name))
        setDiskUsage(out,capture(systemFile(L"wsl.exe"),prefix(name)+L"df -Pk /",true,true,5500));
    return out;
}
inline void parseCounters(J& out,const std::vector<wstring>& lines){
    double total=0;
    for(auto& line:lines){
        std::wistringstream in(line);wstring nic;double rx{},tx{},ignore{};
        if(!(in>>nic>>rx))continue;
        if(!nic.empty()&&nic.front()>=L'0'&&nic.front()<=L'9'&&nic.find(L':')==wstring::npos){
            out["uptime"]=wcstoul(nic.c_str(),nullptr,10);continue;
        }
        if(nic==L"lo:"||!nic.ends_with(L":"))continue;
        for(int i=0;i<7;i++)in>>ignore;
        if(in>>tx)total+=rx+tx;
    }
    out["bytes"]=total;
}
// Overview and Diagnostics need only totals. One read-only guest call
// replaces the PID/cgroup, ps and counter scans. Keep process identities
// and usernames out of these frames; actions always use the detailed path.
inline void guestMemory(J& out,const std::vector<wstring>& lines){
    J stats=J::object();
    for(auto& line:lines){
        std::wistringstream in(line);wstring field,unit;double amount{};
        if(!(in>>field>>amount>>unit)||unit!=L"kB"||!std::isfinite(amount)||amount<0||amount>1.e13)continue;
        if(field==L"MemTotal:"||field==L"MemAvailable:"||field==L"Cached:"||field==L"Buffers:"||
           field==L"SReclaimable:"||field==L"Shmem:"||field==L"SwapTotal:"||field==L"SwapFree:")
            stats[utf(field.substr(0,field.size()-1))]=amount/1024.;
    }
    if(stats.contains("MemAvailable")&&stats.contains("MemTotal"))out["guestMemory"]=stats;
}
inline J summarizeGuest(const Output& reading,bool includeLeader){
    J result={{"brief",true}};
    if(!reading){result["processScanFailed"]=true;return result;}
    std::vector<wstring> counters,memoryLines,usageLines;
    bool kernel=false,system=false,readingMem=false,readingDisk=false;
    int count=0;
    double sum=0,cpu=0,peak=-1;
    wstring leader;
    for(auto& line:*reading){
        if(line==L"::system::"){system=true;continue;}
        if(system&&line==L"::memory::"){readingMem=true;continue;}
        if(system&&line==L"::disk::"){readingDisk=true;continue;}
        if(readingDisk){usageLines.push_back(line);continue;}
        if(readingMem){memoryLines.push_back(line);continue;}
        if(system){counters.push_back(line);continue;}
        if(line==L"::pages::"){kernel=true;count=0;sum=cpu=0;peak=-1;leader.clear();continue;}
        std::wistringstream in(line);
        double rss{},percent{};
        if(!(in>>rss)||rss<0||!std::isfinite(rss)||rss>1e14)continue;
        if(!kernel&&(!(in>>percent)||!std::isfinite(percent)||percent<0||percent>1e6))continue;
        double memory=kernel?rss/256.:rss/1024.;
        sum+=memory;cpu+=percent;++count;
        if(includeLeader&&memory>peak&&!kernel){
            peak=memory;std::getline(in>>std::ws,leader);
            if(leader.size()>128)leader.resize(128);
        }
    }
    if(!counters.empty())parseCounters(result,counters);
    if(!count||!system){result["processScanFailed"]=true;return result;}
    J brief={{"count",count},{"mem",sum},{"cpu",kernel?J(nullptr):J(cpu)}};
    if(includeLeader&&!leader.empty())brief["leader"]={{"exe",utf(leader)},{"mem",peak}};
    result["totals"]=std::move(brief);
    if(!memoryLines.empty())guestMemory(result,memoryLines);
    if(!usageLines.empty())setDiskUsage(result,usageLines);
    return result;
}
inline constexpr wchar_t summaryProbe[]=
    L"export LC_ALL=C; /usr/bin/ps -eo rss=,pcpu=,comm= 2>/dev/null || { echo ::pages::; "
    L"for f in /proc/[0-9]*/stat; do read -r x < $f || continue; x=${x##*) }; set -- $x; echo ${22}; done; }; "
    L"echo ::system::; cat /proc/net/dev /proc/uptime 2>/dev/null || :";
inline J guestSummary(const wstring& name,bool wantUnits,bool wantLeader,bool resources=false){
    J out={{"machine",utf(name)},{"brief",true}};
    if(!mayReadGuest(name)){out["processScanFailed"]=true;return out;}
    const auto extra=resources?L"; echo ::memory::; cat /proc/meminfo 2>/dev/null; echo ::disk::; df -Pk / 2>/dev/null || :":L"";
    auto cmd=L"wsl.exe -d "+name+L" --exec /bin/sh -c \""+summaryProbe+extra+L"\"";
    out.update(summarizeGuest(capture(systemFile(L"wsl.exe"),cmd,true,true,5500),wantLeader));
    if(wantUnits&&out.contains("totals")&&!guestBlocked(name))out.update(startupUnits(name));
    return out;
}
inline Output guestProbe(const wstring& name,const wstring& args){
    if(!mayReadGuest(name))return {};
    return capture(systemFile(L"wsl.exe"),prefix(name)+args,true,true,5500);
}
inline void guestFacts(J& out,const wstring& name,int panel){
    auto probe=[&](const wstring& args){return guestProbe(name,args);};
    if(panel==0||panel<0){
        setDiskUsage(out,probe(L"df -Pk /"));
        out["kernel"]=linesJson(probe(L"uname -r"));
    }
    if(panel==0||panel==3||panel<0)out["ip"]=linesJson(probe(L"hostname -I"));
    if(panel==3||panel<0)out["ports"]=linesJson(probe(L"ss -H -lntu"));
    if(panel==5||panel<0)out["logs"]=linesJson(probe(L"journalctl --no-pager -n 40 -p warning -o short-iso"));
}
inline Output processTicks(const wstring& name){
    if(!mayReadGuest(name))return {};
    return capture(systemFile(L"wsl.exe"),L"wsl.exe -d "+name+L" --exec /bin/sh -c \"for f in /proc/[0-9]*/stat; do read -r x < $f || continue; p=${x%% *}; x=${x##*) }; set -- $x; u=-; if read -r g < /proc/$p/cgroup; then case $g in *.service) u=${g##*/};; esac; fi; echo $p ${20} $2 ${22} $u; done\"",true,true,5500);
}
inline void readIdentities(const Output& ticks,std::map<unsigned,string>& born,std::map<unsigned,string>& units){
    if(ticks)for(auto& line:*ticks){
        unsigned pid{};unsigned long long time{};std::wistringstream in(line);
        if(in>>pid>>time){
            born[pid]=std::to_string(time);
            unsigned ppid{},pages{};wstring svc;
            if(in>>ppid>>pages>>svc&&svc.ends_with(L".service"))units[pid]=utf(svc);
        }
    }
}
inline void addUnitPids(J& out,const std::map<unsigned,string>& units){
    if(out.contains("units")){
        std::map<string,unsigned> first;
        for(auto& [pid,id]:units)if(!id.empty()&&!first.contains(id))first[id]=pid;
        for(auto& item:out["units"]){
            auto nameOfUnit=item.at("id").get<string>();nameOfUnit.erase(0,nameOfUnit.find('/')+1);
            if(first.contains(nameOfUnit))item["pid"]=first[nameOfUnit];
        }
    }
}
inline void guestServices(J& out,const wstring& name){
    std::map<unsigned,string> born,units;
    readIdentities(processTicks(name),born,units);
    out.update(startupUnits(name));
    addUnitPids(out,units);
}
inline J linuxData(const wstring& name,bool wantUnits,bool wantInfo,int panel=-1) {
    J out={{"machine",utf(name)},{"procs",J::array()}};
    if(!eligible(name)||guestBlocked(name))return out;
    auto probe=[&](const wstring& args){return guestProbe(name,args);};
    // Read the kernel start tick before ps. A PID reused during sampling
    // will fail the independent check immediately before the action.
    auto ticks=processTicks(name);
    std::map<unsigned,string> born,units;
    readIdentities(ticks,born,units);
    auto data=probe(L"env LC_ALL=C /usr/bin/ps -eo pid=,ppid=,user:32=,rss=,pcpu=,lstart=,comm= --sort=-rss");
    if(data)for(auto& line:*data){
        std::wistringstream in(line);unsigned pid{},ppid{};double rss{},cpu{};wstring comm,owner;
        if(!(in>>pid>>ppid>>owner>>rss>>cpu))continue;
        wstring token,part;
        for(int i=0;i<5&&in>>part;i++)token+=part;
        std::getline(in>>std::ws,comm);
        if(comm.empty())continue;
        out["procs"].push_back({{"pid",pid},{"ppid",ppid},{"user",utf(owner)},{"unit",units[pid]},{"token",born.contains(pid)?born[pid]:utf(token)},{"exe",utf(comm)},{"mem",rss/1024.},{"cpu",cpu}});
    }
    // Minimal distributions often ship BusyBox ps without GNU columns.
    if(out["procs"].empty()&&ticks&&mayReadGuest(name)){
        auto names=capture(systemFile(L"wsl.exe"),L"wsl.exe -d "+name+L" --exec /bin/sh -c \"for f in /proc/[0-9]*/comm; do read -r c < $f || continue; x=${f%/*}; echo ${x##*/} $c; done\"",true,true);
        std::map<unsigned,string> commands;
        if(names)for(auto& line:*names){
            unsigned pid{};wstring comm;std::wistringstream in(line);
            if(in>>pid&&std::getline(in>>std::ws,comm))commands[pid]=utf(comm);
        }
        for(auto& line:*ticks){
            unsigned pid{},ppid{};double pages{};wstring token;std::wistringstream in(line);
            if(in>>pid>>token>>ppid>>pages&&commands.contains(pid))
                out["procs"].push_back({{"pid",pid},{"ppid",ppid},{"user",""},{"token",utf(token)},{"exe",commands[pid]},{"mem",pages/256.},{"cpu",nullptr}});
        }
    }
    // A live Linux distribution always has PID 1. Do not report a probe failure as a mass exit.
    if(out["procs"].empty())out["processScanFailed"]=true;
    if(auto counters=probe(L"cat /proc/net/dev /proc/uptime"))parseCounters(out,*counters);
    if(wantUnits){
        out.update(startupUnits(name));
        addUnitPids(out,units);
    }
    if(wantInfo)guestFacts(out,name,panel);
    return out;
}
}
