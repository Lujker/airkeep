#include "transport.hpp"
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib,"winhttp.lib")
#include <algorithm>
#include <cwctype>
#include <array>
#include <memory>

namespace pulse::http {
std::wstring Endpoint::origin()const{
    std::wstring base=secure?L"https://":L"http://";
    base+=host;
    if(port!=(secure?443:80))base+=L":"+std::to_wstring(port);
    return base;
}
bool parse(const std::wstring& address,Endpoint& e){
    e={};
    if(address.size()>4096||address.find_first_of(L"#\\")!=std::wstring::npos||
       std::any_of(address.begin(),address.end(),[](auto c){return c<=32||c==127;}))return false;
    URL_COMPONENTS parts{sizeof(URL_COMPONENTS)};
    parts.dwHostNameLength=parts.dwUrlPathLength=parts.dwExtraInfoLength=parts.dwUserNameLength=parts.dwPasswordLength=DWORD(-1);
    if(!WinHttpCrackUrl(address.c_str(),DWORD(address.size()),0,&parts)||!parts.dwHostNameLength||
       !parts.nPort||parts.dwUserNameLength||parts.dwPasswordLength||
       (parts.nScheme!=INTERNET_SCHEME_HTTPS&&parts.nScheme!=INTERNET_SCHEME_HTTP))return false;
    e.host.assign(parts.lpszHostName,parts.dwHostNameLength);
    std::transform(e.host.begin(),e.host.end(),e.host.begin(),[](wchar_t c){return wchar_t(towlower(c));});
    if(e.host.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789-.")!=std::wstring::npos)return false;
    e.secure=parts.nScheme==INTERNET_SCHEME_HTTPS;e.port=parts.nPort;
    if(!e.secure&&e.host!=L"127.0.0.1"&&e.host!=L"localhost")return false;
    const auto start=address.find(L"://");
    if(start==std::wstring::npos)return false;
    auto authority=address.substr(start+3,address.find_first_of(L"/?",start+3)-(start+3));
    if(_wcsicmp(authority.c_str(),(e.host+L":"+std::to_wstring(e.port)).c_str())&&_wcsicmp(authority.c_str(),e.host.c_str()))return false;
    if(parts.dwUrlPathLength)e.path.assign(parts.lpszUrlPath,parts.dwUrlPathLength);
    if(e.path.empty())e.path=L"/";
    if(parts.dwExtraInfoLength)e.path.append(parts.lpszExtraInfo,parts.dwExtraInfoLength);
    return e.path.front()==L'/';
}
struct Internet {
    HINTERNET handle;
    ~Internet(){if(handle)WinHttpCloseHandle(handle);}
};
// Closing an asynchronous handle cancels the I/O. WinHTTP can finish a callback
// after the caller has returned, so all buffers live until HANDLE_CLOSING.
struct Async {
    HANDLE event=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    DWORD status{},length{};
    std::array<char,8192> buffer;
    std::string payload;
    std::wstring headers;
    ~Async(){
        if(event)CloseHandle(event);
        SecureZeroMemory(headers.data(),sizeof(wchar_t)*headers.size());
        SecureZeroMemory(payload.data(),payload.size());
    }
    static void CALLBACK completed(HINTERNET,DWORD_PTR context,DWORD status,LPVOID,DWORD size){
        auto io=reinterpret_cast<Async*>(context);
        if(!io)return;
        if(status==WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING){delete io;return;}
        if(status==WINHTTP_CALLBACK_STATUS_HANDLE_CREATED)return;
        io->length=size;io->status=status;
        SetEvent(io->event);
    }
    bool wait(DWORD expected,const std::function<bool()>& alive,ULONGLONG until){
        while(alive()&&GetTickCount64()<until){
            DWORD rc=WaitForSingleObject(event,40);
            if(rc!=WAIT_TIMEOUT)return rc==WAIT_OBJECT_0&&status==expected&&alive()&&GetTickCount64()<until;
        }
        return false;
    }
};
Response call(const Endpoint& e,const std::wstring& method,const std::wstring& headers,
              const std::string& data,unsigned timeout,const std::function<bool()>& alive){
    Response res;
    if(!alive()||data.size()>16384||headers.size()>8192)return res;
    Internet session{WinHttpOpen(L"WSL-Airkeep/1",WINHTTP_ACCESS_TYPE_NO_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,WINHTTP_FLAG_ASYNC)};
    const int wait=int(std::clamp(timeout,100u,6000u));
    if(!session.handle||!WinHttpSetTimeouts(session.handle,wait,wait,wait,wait))return res;
    Internet server{WinHttpConnect(session.handle,e.host.c_str(),e.port,0)};
    if(!server.handle)return res;
    Internet request{WinHttpOpenRequest(server.handle,method.c_str(),e.path.c_str(),nullptr,
        WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,e.secure?WINHTTP_FLAG_SECURE:0)};
    DWORD deny=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_AUTHENTICATION|WINHTTP_DISABLE_COOKIES;
    DWORD retries=1,policy=WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH;
    if(!request.handle||!WinHttpSetOption(request.handle,WINHTTP_OPTION_DISABLE_FEATURE,&deny,sizeof(deny))||
       !WinHttpSetOption(request.handle,WINHTTP_OPTION_AUTOLOGON_POLICY,&policy,sizeof(policy))||
       !WinHttpSetOption(request.handle,WINHTTP_OPTION_CONNECT_RETRIES,&retries,sizeof(retries))||!alive())return res;
    auto state=std::make_unique<Async>();
    auto context=reinterpret_cast<DWORD_PTR>(state.get());
    constexpr DWORD flags=WINHTTP_CALLBACK_FLAG_HANDLES|WINHTTP_CALLBACK_FLAG_SENDREQUEST_COMPLETE|
        WINHTTP_CALLBACK_FLAG_HEADERS_AVAILABLE|WINHTTP_CALLBACK_FLAG_READ_COMPLETE|WINHTTP_CALLBACK_FLAG_REQUEST_ERROR;
    if(!state->event||!WinHttpSetOption(request.handle,WINHTTP_OPTION_CONTEXT_VALUE,&context,sizeof(context))||
        WinHttpSetStatusCallback(request.handle,Async::completed,flags,0)==WINHTTP_INVALID_STATUS_CALLBACK)return res;
    auto io=state.release();
    io->headers=headers;io->payload=data;
    auto until=GetTickCount64()+timeout;
    auto ready=[&](DWORD expected){return io->wait(expected,alive,until);};
    if(!WinHttpSendRequest(request.handle,io->headers.c_str(),DWORD(headers.size()),
        data.empty()?nullptr:io->payload.data(),DWORD(data.size()),DWORD(data.size()),context)||
       !ready(WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE)||!WinHttpReceiveResponse(request.handle,nullptr)||
       !ready(WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE))return res;
    DWORD size=sizeof(res.status);
    if(!WinHttpQueryHeaders(request.handle,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,&res.status,&size,WINHTTP_NO_HEADER_INDEX))return {};
    while(alive()){
        if(!WinHttpReadData(request.handle,io->buffer.data(),DWORD(io->buffer.size()),nullptr)||
            !ready(WINHTTP_CALLBACK_STATUS_READ_COMPLETE))return res;
        DWORD received=io->length;
        if(!received){res.complete=true;break;}
        if(res.body.size()+received>256*1024)return res;
        res.body.append(io->buffer.data(),received);
    }
    return res;
}
}
