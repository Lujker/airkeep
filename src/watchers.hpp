// Read-only activation sources for workflows. A sample is not an event until
// two consecutive known readings establish the requested transition.
namespace scene {
using Reading=std::optional<ULONGLONG>;
bool fileName(const wstring& target){
    if(target.size()<4||target.size()>240||target[1]!=L':'||target[2]!=L'\\'||!iswalpha(target[0])||
       target.find_first_of(L":/\"*?|<>",2)!=wstring::npos||target.find(L"\\\\")!=wstring::npos||
       target.find_first_of(L"\t\r\n")!=wstring::npos||target.find(L'\0')!=wstring::npos)return false;
    for(const auto& part:std::filesystem::path(target).relative_path()){
        auto leaf=part.wstring();
        if(leaf.empty()||leaf.ends_with(L".")||leaf.ends_with(L" "))return false;
    }
    return true;
}
bool valid(const J& d){
    try{
        if(!d.is_object()||d.size()!=3)return false;
        auto kind=d.at("kind").get<string>(),subject=d.at("subject").get<string>();
        const auto& n=d.at("value");
        if(!n.is_number_integer()||n<0||n>1048576||subject.find('\0')!=string::npos)return false;
        if(kind=="file")return n==0&&fileName(wide(subject));
        if(kind=="foreground"||kind=="game"||kind=="exit"){
            if(n!=0||subject.size()>250||subject.size()<=4||subject.find_first_of("\\/:*?\"<>|\t\r\n")!=string::npos)return false;
            return !_wcsicmp(std::filesystem::path(wide(subject)).extension().c_str(),L".exe");
        }
        if(!subject.empty())return false;
        if(kind=="cpu"||kind=="battery")return n>0&&n<=100;
        if(kind=="free")return n>0;
        return n==0&&(kind=="removable"||kind=="ac"||kind=="batteryPower"||kind=="fullscreen"||kind=="online");
    }catch(...){return false;}
}
Reading foreground(const wstring& app,bool full){
    auto h=GetForegroundWindow();DWORD pid{};
    if(!h||!GetWindowThreadProcessId(h,&pid)||!pid)return {};
    if(!app.empty()){
        Handle p(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid));
        if(!p.value)return {};
        auto path=pathOf(p.value);if(path.empty())return {};
        if(_wcsicmp(std::filesystem::path(path).filename().c_str(),app.c_str()))return 0;
    }
    if(!full)return 1;
    if(h==GetShellWindow()||h==GetDesktopWindow()||IsIconic(h))return 0;
    RECT rect{};MONITORINFO info{sizeof(info)};
    if(!GetWindowRect(h,&rect)||!GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&info))return {};
    auto& screen=info.rcMonitor;
    return rect.left<=screen.left&&rect.top<=screen.top&&rect.right>=screen.right&&rect.bottom>=screen.bottom;
}
Reading fileStamp(const wstring& path){
    if(!fileName(path)||GetDriveTypeW(path.substr(0,3).c_str())!=DRIVE_FIXED)return {};
    std::filesystem::path parent=std::filesystem::path(path).root_path();
    for(auto& part:std::filesystem::path(path).relative_path()){
        parent/=part;
        auto attr=GetFileAttributesW(parent.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES){
            auto code=GetLastError();
            if(code==ERROR_FILE_NOT_FOUND||code==ERROR_PATH_NOT_FOUND)return 0;
            return {};
        }
        if(attr&FILE_ATTRIBUTE_REPARSE_POINT)return {};
    }
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&data)||(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))return {};
    return (ULONGLONG(data.ftLastWriteTime.dwHighDateTime)<<32)|data.ftLastWriteTime.dwLowDateTime;
}
Reading removable(){
    auto drives=GetLogicalDrives();if(!drives)return {};
    DWORD mask=0;wchar_t root[]=L"A:\\";
    for(unsigned i=0;i<26;i++)if(drives&(1u<<i)){
        root[0]=wchar_t(L'A'+i);if(GetDriveTypeW(root)==DRIVE_REMOVABLE)mask|=1u<<i;
    }
    return mask;
}
struct Edge {
    Reading last;
    ULONGLONG stamp=0;
    bool transition(const string& kind,Reading next,ULONGLONG at){
        if(!at||stamp>=at)return false;
        auto previous=std::exchange(last,next);auto old=std::exchange(stamp,at);
        if(!previous||!next||at-old>15000)return false;
        if(kind=="removable")return (*next&~*previous)!=0;
        if(kind=="file")return *next!=0&&*next!=*previous;
        if(kind=="exit")return *previous!=0&&!*next;
        return !*previous&&*next!=0;
    }
};
}
