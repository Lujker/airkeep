// Standalone process-capture regression. Only this fixture is ever launched.
#include <cassert>
#include <chrono>
#include <iostream>
#include <future>
#include "../src/metrics.hpp"

namespace {
bool writeBytes(const void* ptr,DWORD bytes){
    DWORD sent{};
    return WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),ptr,bytes,&sent,nullptr)&&sent==bytes;
}
int child(const std::string& kind){
    if(kind=="unicode"){
        std::wstring data=L"\ufeffПрогресс\r\nДиск\n";
        return writeBytes(data.data(),DWORD(data.size()*sizeof(wchar_t)))?0:3;
    }
    if(kind=="split16"){
        constexpr wchar_t data[]=L"Два";
        auto p=reinterpret_cast<const char*>(data);
        if(!writeBytes(p,3))return 16;
        Sleep(35);
        return writeBytes(p+3,3)?0:17;
    }
    if(kind=="stop"){
        if(!writeBytes("~phase\n",7))return 4;
        char buf[64]{};DWORD n{};
        if(!ReadFile(GetStdHandle(STD_INPUT_HANDLE),buf,DWORD(sizeof(buf)),&n,nullptr))return 5;
        if(std::string(buf,n)!="cancel\n")return 6;
        return writeBytes("stopped\n",8)?0:7;
    }
    if(kind.starts_with("check-")){
        // Only stdin, stdout and stderr should arrive from the test parent.
        auto fromParent=reinterpret_cast<HANDLE>(std::stoull(kind.substr(6)));
        if(SetEvent(fromParent))return 8;
        return writeBytes("isolated",8)?0:9;
    }
    if(kind=="failure")return 10;
    if(kind=="empty")return 0;
    if(kind=="wait"){Sleep(900);return 11;}
    if(kind=="split"){
        // Split a multibyte character between writes to a UTF-8 stream.
        constexpr char data[]="one\nтест\n";
        if(!writeBytes(data,5))return 12;
        Sleep(35);
        return writeBytes(data+5,DWORD(sizeof(data)-6))?0:13;
    }
    const auto size=std::stoul(kind);
    if(size>4*1048576)return 14;
    std::string data(size,'x');
    return writeBytes(data.data(),DWORD(data.size()))?0:15;
}
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="--child")return child(argv[2]);
    if(argc>2)return 18;
    wchar_t file[MAX_PATH]{};
    auto len=GetModuleFileNameW(nullptr,file,MAX_PATH);assert(len&&len<MAX_PATH);
    auto run=[&](std::wstring op,bool utf=true,pulse::ScanPipe* progress=nullptr,DWORD timeout=20000){
        return pulse::capture(file,L"pipe-fixture.exe --child "+op,true,utf,timeout,progress);
    };
    if(argc==2&&std::string(argv[1])=="--measure"){
        for(auto n:{8192,262144,1048576}){
            const auto t=std::chrono::steady_clock::now();
            auto result=run(std::to_wstring(n));
            const auto dt=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
            assert(result&&result->size()==1&&result->at(0)==std::wstring(n,L'x'));
            std::cout<<n<<" "<<dt<<std::endl;
        }
        return 0;
    }
    assert(run(L"empty")==std::vector<std::wstring>{});
    assert(!run(L"failure"));
    assert(!run(L"wait",true,nullptr,50));
    assert(run(L"unicode",false)==std::vector<std::wstring>({L"Прогресс",L"Диск"}));
    assert(run(L"split")==std::vector<std::wstring>({L"one",L"тест"}));
    assert(run(L"split16",false)==std::vector<std::wstring>{L"Два"});
    auto exact=run(L"2097152");
    assert(exact&&exact->size()==1&&exact->front().size()==2097152);
    assert(!run(L"2097153"));
    pulse::ScanPipe progress;
    auto stopped=std::async(std::launch::async,[&]{return run(L"stop",true,&progress);});
    auto end=GetTickCount64()+4000;
    for(;;){
        {std::lock_guard lock(progress.guard);if(progress.latest=="phase")break;}
        assert(GetTickCount64()<end);
        Sleep(5);
    }
    progress.cancel.store(true);
    assert(stopped.get()==std::vector<std::wstring>({L"stopped"}));
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    pulse::Handle extra(CreateEventW(&sa,TRUE,FALSE,nullptr));
    assert(extra.value);
    const auto tag=L"check-"+std::to_wstring(reinterpret_cast<uintptr_t>(extra.value));
    auto other=std::async(std::launch::async,[&]{return run(tag);});
    assert(run(tag)==std::vector<std::wstring>({L"isolated"}));
    assert(other.get()==std::vector<std::wstring>({L"isolated"}));
    assert(WaitForSingleObject(extra.value,0)==WAIT_TIMEOUT);
    pulse::allowGuest=[](const std::wstring& name){return name!=L"Offline";};
    assert(!pulse::capture(file,L"wsl.exe -d Offline",true));
    pulse::allowGuest=nullptr;
    std::cout<<"Command output, exact byte limits, silent failure, cancellation, timeout, hold and handle isolation passed."<<std::endl;
}
