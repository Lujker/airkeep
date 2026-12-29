#pragma once
#include <windows.h>
#include <wrl.h>
#include <WebView2.h>
#include <algorithm>
#include <atomic>
#include <map>
#include <mutex>
#include <vector>

// The action browser lives on its own STA and in a separate environment.
// Publish only process IDs with a sampling timestamp. COM objects, profile
// names, window titles, URLs and page data never leave the owning thread.
namespace pulse::webcost {
inline std::vector<DWORD> enumerate(ICoreWebView2* view,bool& complete){
    using Microsoft::WRL::ComPtr;
    std::vector<DWORD> ids;
    ComPtr<ICoreWebView2_2> browser;
    ComPtr<ICoreWebView2Environment> env;
    ComPtr<ICoreWebView2Environment8> provider;
    ComPtr<ICoreWebView2ProcessInfoCollection> list;
    UINT count{};
    complete=false;
    if(!view||FAILED(view->QueryInterface(IID_PPV_ARGS(&browser)))||
       FAILED(browser->get_Environment(&env))||!env||FAILED(env.As(&provider))||
       FAILED(provider->GetProcessInfos(&list))||!list||
       FAILED(list->get_Count(&count))||!count||count>256)return ids;
    ids.reserve(count);
    for(UINT i=0;i<count;++i){
        ComPtr<ICoreWebView2ProcessInfo> item;
        INT32 id{};
        if(SUCCEEDED(list->GetValueAtIndex(i,&item))&&item&&SUCCEEDED(item->get_ProcessId(&id))&&id>0)
            ids.push_back(DWORD(id));
    }
    complete=ids.size()==count;
    std::sort(ids.begin(),ids.end());
    ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
    return ids;
}
struct Record {
    std::vector<DWORD> ids;
    ULONGLONG sampled{};
    bool complete{};
};
struct Budget {
    std::map<DWORD,ULONGLONG> ids;
    unsigned sessions{};
    bool complete=true;
};
class Registration {
    // A guide and a run can share a browser process. Count it once, even
    // when the process-change event reaches different apartments in sequence.
    static inline std::mutex guard;
    static inline std::map<const Registration*,Record> sessions;
    static inline std::atomic<unsigned> live{};
    Microsoft::WRL::ComPtr<ICoreWebView2Environment8> provider;
    EventRegistrationToken changed{};
    bool joined=false;
public:
    Registration()=default;
    Registration(const Registration&)=delete;
    Registration& operator=(const Registration&)=delete;
    ~Registration(){close();}
    void refresh(ICoreWebView2* view){
        Record next;
        FILETIME when{};GetSystemTimeAsFileTime(&when);
        next.sampled=(ULONGLONG(when.dwHighDateTime)<<32)|when.dwLowDateTime;
        next.ids=enumerate(view,next.complete);
        next.complete=next.complete&&provider;
        std::lock_guard lock(guard);
        sessions[this]=std::move(next);
        if(!joined){joined=true;++live;}
    }
    void open(ICoreWebView2Environment* environment,ICoreWebView2* view,ICoreWebView2ProcessInfosChangedEventHandler* handler){
        if(!environment||FAILED(environment->QueryInterface(IID_PPV_ARGS(&provider)))||
            FAILED(provider->add_ProcessInfosChanged(handler,&changed)))provider.Reset();
        refresh(view);
    }
    void close(){
        if(provider){provider->remove_ProcessInfosChanged(changed);provider.Reset();}
        if(!joined)return;
        std::lock_guard lock(guard);
        sessions.erase(this);joined=false;--live;
    }
    static Budget snapshot(){
        Budget out;
        if(!live.load())return out;
        std::lock_guard lock(guard);
        out.sessions=unsigned(sessions.size());
        for(const auto& item:sessions){
            const auto& row=item.second;
            if(!row.complete)out.complete=false;
            for(auto id:row.ids){
                auto& stamp=out.ids[id];stamp=std::max(stamp,row.sampled);
            }
        }
        return out;
    }
};
}
