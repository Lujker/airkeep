#pragma once
#include <windows.h>
#include <compressapi.h>
#include <string>
#include <string_view>
#pragma comment(lib,"cabinet.lib")

// Only the embedded guide is compressed. Do not retain decoded JavaScript
// after WebView has loaded it, or let a size field trigger a large allocation.
namespace airkeep::editor {
inline constexpr size_t limit=224*1024;
inline constexpr size_t packedLimit=96*1024;
inline bool append(std::string& script,std::string_view packed){
    if(packed.empty()||packed.size()>packedLimit)return false;
    const auto at=script.size();
    script.resize(at+limit);
    DECOMPRESSOR_HANDLE handle{};SIZE_T length{};
    bool ok=CreateDecompressor(COMPRESS_ALGORITHM_XPRESS_HUFF,nullptr,&handle)!=FALSE;
    if(ok){
        ok=Decompress(handle,packed.data(),packed.size(),script.data()+at,limit,&length)&&length&&length<=limit;
        CloseDecompressor(handle);
    }
    script.resize(at+(ok?length:0));
    return ok;
}
}
