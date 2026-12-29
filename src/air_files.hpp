#pragma once
// Local, bounded file inspection. No command lines, registry edits or recursive delete.
// An analysis never returns objects accepted by the deletion path.
#include <windows.h>
#include <winioctl.h>
#include <shlobj.h>
#include <algorithm>
#include <array>
#include <functional>
#include <future>
#include <string_view>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <compare>
#include <cwctype>
#include <tuple>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <utility>
#include <chrono>
#include <json.hpp>

namespace airfiles {
using J=nlohmann::json;
using std::wstring;
using std::string;
using U64=std::uint64_t;
struct File {
    HANDLE value=INVALID_HANDLE_VALUE;
    explicit File(HANDLE h=INVALID_HANDLE_VALUE):value(h){}
    File(File&& from) noexcept:value(std::exchange(from.value,INVALID_HANDLE_VALUE)){}
    File(const File&)=delete;
    ~File(){if(*this)CloseHandle(value);}
    explicit operator bool() const{return value&&value!=INVALID_HANDLE_VALUE;}
    bool close(){return !*this||CloseHandle(std::exchange(value,INVALID_HANDLE_VALUE));}
};
inline string utf8(const wstring& s){
    if(s.empty())return {};
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);
    if(!n)return {};
    string result(size_t(n),'\0');
    return WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),result.data(),n,nullptr,nullptr)==n?result:string();
}
inline bool equal(const wstring& a,const wstring& b){
    return a.size()==b.size()&&CompareStringOrdinal(a.data(),int(a.size()),b.data(),int(b.size()),TRUE)==CSTR_EQUAL;
}
inline bool component(const wstring& name){
    if(name.empty()||name.size()>255||name.back()==L'.'||name.back()==L' '||name.find_first_of(L"/\\:<>\"?*|")!=wstring::npos)return false;
    for(auto c:name)if(c<32||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069))return false;
    return !utf8(name).empty();
}
inline wstring join(const wstring& root,const wstring& leaf){return root+(root.ends_with(L'\\')?L"":L"\\")+leaf;}
inline wstring widePath(const wstring& p){return L"\\\\?\\"+p;}
inline bool sameObjectName(HANDLE h,const wstring& requested){
    wchar_t result[2048]{};
    auto n=GetFinalPathNameByHandleW(h,result,DWORD(std::size(result)),FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    return n&&n<std::size(result)&&equal(result,widePath(requested));
}
struct Identity {
    U64 volume{};
    std::array<unsigned char,16> key{};
    auto operator<=>(const Identity&)const=default;
};
struct Stamp {
    Identity id{};
    U64 created{},changed{},written{},bytes{};
    DWORD links{},attributes{};
    bool operator==(const Stamp&) const=default;
    bool sameFile(const Stamp& fresh)const{
        auto other=fresh;
        if(!links)other.links=0; // Extended directory rows do not expose link counts.
        return *this==other;
    }
    bool sameFolder(const Stamp& other)const{return id==other.id&&created==other.created;}
};
constexpr DWORD special=FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_DEVICE|
    FILE_ATTRIBUTE_RECALL_ON_OPEN|FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS;
constexpr DWORD invisible=special|FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM;
constexpr DWORD protectedAttributes=invisible|FILE_ATTRIBUTE_READONLY|FILE_ATTRIBUTE_ENCRYPTED|FILE_ATTRIBUTE_SPARSE_FILE;
inline bool inspect(HANDLE f,Stamp& out){
    FILE_BASIC_INFO basic{};FILE_STANDARD_INFO standard{};FILE_ID_INFO id{};
    if(!GetFileInformationByHandleEx(f,FileBasicInfo,&basic,sizeof(basic))||
       !GetFileInformationByHandleEx(f,FileStandardInfo,&standard,sizeof(standard))||
       !GetFileInformationByHandleEx(f,FileIdInfo,&id,sizeof(id))||standard.DeletePending||
       (basic.FileAttributes&special)||standard.EndOfFile.QuadPart<0)return false;
    out.id.volume=id.VolumeSerialNumber;
    std::copy_n(id.FileId.Identifier,16,out.id.key.begin());
    if(out.id.key==Identity{}.key)return false;
    out.created=U64(basic.CreationTime.QuadPart);out.changed=U64(basic.ChangeTime.QuadPart);
    out.written=U64(basic.LastWriteTime.QuadPart);out.bytes=U64(standard.EndOfFile.QuadPart);
    out.links=standard.NumberOfLinks;out.attributes=basic.FileAttributes;
    return true;
}
inline bool folder(const wstring& path,std::vector<File>& lock,Stamp& out){
    // No share-delete. Hold every ancestor until the final handle is closed.
    File dir(CreateFileW(widePath(path).c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,
        nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
    if(!dir||!inspect(dir.value,out)||!(out.attributes&FILE_ATTRIBUTE_DIRECTORY)||!sameObjectName(dir.value,path))return false;
    lock.push_back(std::move(dir));return true;
}
inline bool anchor(wstring path,std::vector<File>& lock,Stamp& out){
    if(path.size()<3||path.size()>1450||!iswalpha(path[0])||path[1]!=L':'||path[2]!=L'\\')return false;
    wstring base=path.substr(0,3);
    if(GetDriveTypeW(base.c_str())!=DRIVE_FIXED||!folder(base,lock,out))return false;
    for(size_t start=3;start<path.size();){
        auto end=path.find(L'\\',start);
        auto piece=path.substr(start,end-start);
        if(!component(piece)||lock.size()>=96)return false;
        base=join(base,piece);
        if(!folder(base,lock,out))return false;
        if(end==wstring::npos)break;
        start=end+1;
    }
    return true;
}
inline File openFile(const wstring& path,DWORD flags,DWORD share){
    return File(CreateFileW(widePath(path).c_str(),flags,share,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr));
}
struct Find {
    HANDLE h{};
    ~Find(){if(h!=INVALID_HANDLE_VALUE)FindClose(h);}
};
struct Progress {
    std::atomic<bool> cancel{},comparing{};
    std::atomic<int> count{},ignored{},compared{};
    std::atomic<U64> readBytes{};
    bool partial=false;
    void finish(J& j)const{
        j["count"]=count.load();j["ignored"]=ignored.load();j["partial"]=partial;
        if(cancel)j["cancelled"]=true;
    }
};
template<class Item>
bool entries(const wstring& dir,Progress& meter,Item visit){
    WIN32_FIND_DATAW f{};
    Find it{FindFirstFileExW(widePath(join(dir,L"*")).c_str(),FindExInfoBasic,&f,FindExSearchNameMatch,nullptr,FIND_FIRST_EX_LARGE_FETCH)};
    if(it.h==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
    do{
        if(meter.cancel)return true;
        if(!wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L".."))continue;
        if(++meter.count>80000){meter.partial=true;return true;}
        if(!component(f.cFileName)){++meter.ignored;continue;}
        if(!visit(f))return true;
    }while(FindNextFileW(it.h,&f));
    return GetLastError()==ERROR_NO_MORE_FILES;
}
inline U64 clockTicks(){
    FILETIME now{};GetSystemTimeAsFileTime(&now);
    return (U64(now.dwHighDateTime)<<32)|now.dwLowDateTime;
}
constexpr U64 week=7ull*24*3600*10000000;
constexpr U64 monthOld=30ull*24*3600*10000000;
enum Group : unsigned { Tmp=1, Log=2, Nested=4, Trace=8, Crash=16, Basic=Tmp|Log, All=Basic|Nested|Trace|Crash };
inline unsigned groups(const J& input){
    if(!input.is_array()||input.empty()||input.size()>5)return 0;
    unsigned flags=0;
    for(const auto& item:input){
        unsigned bit=item=="tmp"?Tmp:item=="log"?Log:item=="nested"?Nested:item=="trace"?Trace:item=="crash"?Crash:0u;
        if(!bit||(flags&bit))return 0;
        flags|=bit;
    }
    return flags;
}
inline bool protectedName(wstring& name){
    if(!component(name)||name.front()==L'.')return true;
    CharLowerBuffW(name.data(),DWORD(name.size()));
    for(const auto& tag:{L"t3",L"codex",L"openai",L"airkeep",L"wslpulse",L"wsl pulse",L"wsl-pulse"})
        if(name.find(tag)!=wstring::npos)return true;
    return false;
}
inline bool safeChild(wstring name){
    if(protectedName(name))return false;
    for(const auto& tag:{L"profile",L"userdata",L"user data",L"browser",L"setup",L"install",L"update",L"backup",L"recover",L"onedrive"})
        if(name.find(tag)!=wstring::npos)return false;
    return true;
}
inline string tempType(wstring name,unsigned flags=Basic,bool nested=false,bool dumps=false){
    if(name.size()<=4||protectedName(name))return {};
    if(dumps){
        if(!(flags&Crash)||!name.ends_with(L".dmp"))return {};
        auto pos=name.rfind(L".exe.");
        if(pos==wstring::npos||!pos||pos+5>=name.size()-4||name.size()-4-(pos+5)>10)return {};
        for(auto i=pos+5;i<name.size()-4;++i)if(name[i]<L'0'||name[i]>L'9')return {};
        return "crash";
    }
    if(nested)return (flags&Nested)&&(name.ends_with(L".log")||name.ends_with(L".tmp"))?"nested":"";
    if((flags&Tmp)&&name.ends_with(L".tmp"))return "tmp";
    if((flags&Log)&&name.ends_with(L".log"))return "log";
    if((flags&Trace)&&(name.ends_with(L".etl")||name.ends_with(L".blg")))return "trace";
    return {};
}
inline U64 ageLimit(const string& kind){return kind=="tmp"||kind=="log"?week:monthOld;}
inline bool eligible(const Stamp& s,U64 now,U64 age=week){
    return now>=age&&!(s.attributes&(protectedAttributes|FILE_ATTRIBUTE_DIRECTORY))&&s.created&&s.written&&
        s.links==1&&s.bytes&&s.bytes<9007199254740991ull&&s.created<=now-age&&s.written<=now-age;
}
struct Child {wstring name;Stamp stamp;};
struct TempFile {
    wstring name;
    Stamp stamp;
    string kind;
    std::vector<Child> parents;
    bool packable{};
    wstring relative()const{
        wstring s;
        for(auto& d:parents)s+=d.name+L"\\";
        return s+name;
    }
};
struct Inventory {
    wstring root,dumps;
    Stamp rootIdentity,dumpIdentity;
    std::vector<TempFile> files;
    U64 issued{};
    unsigned flags{};
    bool live(U64 now)const{return issued&&now>=issued&&now-issued<15*60000;}
};
inline wstring tempRoot(){
    // Don't trust an arbitrary TEMP/TMP environment setting for deletion.
    PWSTR path{};
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,KF_FLAG_DONT_VERIFY,nullptr,&path)))return {};
    wstring root=join(path,L"Temp");CoTaskMemFree(path);return root;
}
inline bool fileCompression(const wstring& path){
    wchar_t fs[40]{};DWORD flags{};
    return GetVolumeInformationW(path.substr(0,3).c_str(),nullptr,0,nullptr,nullptr,&flags,fs,DWORD(std::size(fs)))&&
        (flags&FILE_FILE_COMPRESSION)&&equal(fs,L"NTFS");
}
inline bool allocated(HANDLE h,U64& result){
    FILE_STANDARD_INFO info{};
    if(!GetFileInformationByHandleEx(h,FileStandardInfo,&info,sizeof(info))||info.AllocationSize.QuadPart<0)return false;
    result=U64(info.AllocationSize.QuadPart);
    return result<=9007199254740991ull;
}
inline J scanTemp(const wstring& dir,Inventory& inv,Progress& meter,unsigned flags=Basic,const wstring& dumps={}){
    inv={};
    if(flags==0||(flags&~All)||dir.size()<8||dir.size()>750)return {{"error","denied"}};
    inv.flags=flags;inv.root=dir;
    J rows=J::array(),missing=J::array();
    const auto now=clockTicks();
    bool ntfs=false;
    int dirs=0;
    size_t names=0;
    bool full=false;
    std::vector<Child> parents;
    auto visit=[&](auto& self,const wstring& base,bool crash)->bool{
        return entries(base,meter,[&](const WIN32_FIND_DATAW& row){
            if(full||meter.count>80000)return false;
            if(row.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){
                if(crash||!(flags&Nested))return true;
                if((row.dwFileAttributes&protectedAttributes)||!safeChild(row.cFileName)){++meter.ignored;return true;}
                if(parents.size()==2||dirs>=256){meter.partial=true;return true;}
                ++dirs;
                auto child=join(base,row.cFileName);
                std::vector<File> held;
                Stamp stamp;
                if(!folder(child,held,stamp)||(stamp.attributes&protectedAttributes)||stamp.id.volume!=inv.rootIdentity.id.volume){
                    ++meter.ignored;return true;
                }
                parents.push_back({row.cFileName,stamp});
                if(!self(self,child,false)){meter.partial=true;++meter.ignored;}
                parents.pop_back();
                return !full&&!meter.cancel;
            }
            auto type=tempType(row.cFileName,flags,!parents.empty(),crash);
            if(type.empty())return true;
            if(row.dwFileAttributes&protectedAttributes){++meter.ignored;return true;}
            // The directory row can only rule a file out. Recheck the exclusive handle here and on apply.
            auto ticks=[](FILETIME t){return U64(t.dwHighDateTime)<<32|t.dwLowDateTime;};
            auto age=ageLimit(type);
            if(!(row.nFileSizeHigh||row.nFileSizeLow)||ticks(row.ftCreationTime)>now-age||
               ticks(row.ftLastWriteTime)>now-age)return true;
            auto path=join(base,row.cFileName);
            auto file=openFile(path,FILE_READ_ATTRIBUTES|FILE_READ_DATA,0);
            Stamp stamp;
            if(!file||!inspect(file.value,stamp)||!sameObjectName(file.value,path)){++meter.ignored;return true;}
            if(!eligible(stamp,now,age)){++meter.ignored;return true;}
            TempFile record{row.cFileName,stamp,type,parents};
            auto name=utf8(record.relative());
            names+=name.size();
            if(rows.size()>=1024||names>256*1024){meter.partial=full=true;return false;}
            U64 onDisk{};
            bool measured=allocated(file.value,onDisk);
            record.packable=ntfs&&measured&&stamp.bytes>=65536&&stamp.bytes<=256ull*1024*1024;
            J item={{"id",inv.files.size()+1},{"name",name},{"kind",type},{"bytes",stamp.bytes},
                    {"modified",stamp.written/10000-11644473600000ull},{"packable",record.packable},
                    {"compressed",bool(stamp.attributes&FILE_ATTRIBUTE_COMPRESSED)}};
            if(measured)item["allocated"]=onDisk;
            rows.push_back(std::move(item));
            inv.files.push_back(std::move(record));
            return true;
        });
    };
    bool any=false;
    if(flags&~Crash){
        std::vector<File> held;
        if(anchor(dir,held,inv.rootIdentity)){
            ntfs=fileCompression(dir);
            any=visit(visit,dir,false);
        }
        if(!any)missing.push_back("temp");
    }
    if((flags&Crash)&&!meter.cancel){
        std::vector<File> held;
        if(full||meter.count>80000)meter.partial=true;
        else if(dumps.size()>=8&&dumps.size()<=750&&equal(dir.substr(0,3),dumps.substr(0,3))&&
            anchor(dumps,held,inv.dumpIdentity)&&!(inv.dumpIdentity.attributes&protectedAttributes)){
            ntfs=fileCompression(dumps);
            inv.dumps=dumps;
            if(visit(visit,dumps,true))any=true;
            else missing.push_back("crash");
        }else missing.push_back("crash");
    }
    if(meter.cancel){inv={};return {{"cancelled",true}};}
    if(!any&&!(flags&Crash)){inv={};return {{"error","denied"}};}
    if(!missing.empty())meter.partial=true;
    inv.issued=GetTickCount64();
    return {{"root",utf8(dir)},{"dumps",utf8(inv.dumps)},{"missing",std::move(missing)},{"rows",std::move(rows)}};
}
struct Review {
    std::vector<size_t> selection;
    U64 total{};
    string mode="delete";
};
inline bool select(const Inventory& inv,const J& ids,Review& out,const string& mode="delete"){
    out={};
    if(mode!="delete"&&mode!="compress"&&mode!="expand")return false;
    if(!inv.live(GetTickCount64())||!ids.is_array()||ids.empty()||ids.size()>inv.files.size())return false;
    Review checked;checked.mode=mode;
    std::set<size_t> used;
    for(const auto& id:ids){
        if(!id.is_number_integer()||id<1||id>inv.files.size())return false;
        const size_t j=id.get<size_t>()-1;
        if(!used.insert(j).second)return false;
        const auto& file=inv.files[j];
        if(mode!="delete"&&(!file.packable||bool(file.stamp.attributes&FILE_ATTRIBUTE_COMPRESSED)!=(mode=="expand")))return false;
        checked.total+=file.stamp.bytes;
        if(checked.total>9007199254740991ull||(mode!="delete"&&checked.total>1024ull*1024*1024))return false;
        checked.selection.push_back(j);
    }
    out=std::move(checked);return true;
}
inline bool pinRoot(const Inventory& inv,bool crash,std::vector<File>& held){
    const auto& root=crash?inv.dumps:inv.root;
    Stamp current;
    return anchor(root,held,current)&&(crash?inv.dumpIdentity:inv.rootIdentity).sameFolder(current)&&
        (!crash||!(current.attributes&protectedAttributes));
}
inline bool pinParents(const Inventory& inv,const TempFile& x,wstring& path,std::vector<File>& locks){
    const bool crash=x.kind=="crash";
    if(x.kind.empty()||x.parents.size()>2||(crash&&!x.parents.empty())||
       x.kind!=tempType(x.name,inv.flags,!x.parents.empty(),crash))return false;
    path=crash?inv.dumps:inv.root;
    for(const auto& child:x.parents){
        path=join(path,child.name);
        Stamp checked;
        if(!safeChild(child.name)||!folder(path,locks,checked)||!child.stamp.sameFolder(checked)||
           (checked.attributes&protectedAttributes))return false;
    }
    path=join(path,x.name);
    return true;
}
inline bool stillEligible(const TempFile& x,HANDLE h,const wstring& path){
    Stamp s;
    return inspect(h,s)&&s==x.stamp&&eligible(s,clockTicks(),ageLimit(x.kind))&&sameObjectName(h,path);
}
inline bool locate(const Inventory& inv,size_t id,wstring& path,std::vector<File>& locks){
    if(!inv.live(GetTickCount64())||!id||id>inv.files.size())return false;
    auto& x=inv.files[id-1];
    if(!pinRoot(inv,x.kind=="crash",locks)||!pinParents(inv,x,path,locks))return false;
    auto h=openFile(path,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE);
    if(!h||!stillEligible(x,h.value,path))return false;
    locks.push_back(std::move(h));return true;
}
inline string applyOne(const Inventory& inv,const TempFile& x,const string& mode,Progress& meter,U64& was,U64& now){
    std::vector<File> locks;wstring path;
    if(!pinParents(inv,x,path,locks))return "changed";
    const bool deleting=mode=="delete";
    auto h=openFile(path,deleting?FILE_READ_ATTRIBUTES|DELETE:GENERIC_READ|GENERIC_WRITE,0);
    if(!h)return GetLastError()==ERROR_FILE_NOT_FOUND?"changed":"busy";
    if(!stillEligible(x,h.value,path))return "changed";
    if(meter.cancel)return "cancel";
    if(deleting){
        FILE_DISPOSITION_INFO change{TRUE};
        if(!SetFileInformationByHandle(h.value,FileDispositionInfo,&change,sizeof(change))||!h.close())return "busy";
        if(GetFileAttributesW(widePath(path).c_str())!=INVALID_FILE_ATTRIBUTES||GetLastError()!=ERROR_FILE_NOT_FOUND)return "changed";
        return {};
    }
    bool expand=mode=="expand";
    if(!x.packable||(!expand&&mode!="compress")||bool(x.stamp.attributes&FILE_ATTRIBUTE_COMPRESSED)!=expand||
       !allocated(h.value,was)||!fileCompression(path))return "changed";
    // The operation may temporarily need additional allocation. No partial fallback to deletion.
    ULARGE_INTEGER space{};
    if(!GetDiskFreeSpaceExW(path.substr(0,3).c_str(),&space,nullptr,nullptr)||
       space.QuadPart<x.stamp.bytes+16ull*1024*1024)return "space";
    if(meter.cancel)return "cancel";
    USHORT format=expand?COMPRESSION_FORMAT_NONE:COMPRESSION_FORMAT_DEFAULT;
    DWORD returned{};
    if(!DeviceIoControl(h.value,FSCTL_SET_COMPRESSION,&format,sizeof(format),nullptr,0,&returned,nullptr))return "unknown";
    Stamp result;
    if(!inspect(h.value,result)||x.stamp.id!=result.id||result.bytes!=x.stamp.bytes||
       bool(result.attributes&FILE_ATTRIBUTE_COMPRESSED)==expand||!allocated(h.value,now))return "unknown";
    return {};
}
inline J applySelection(const Inventory& inv,const Review& review,Progress& meter){
    if(!inv.live(GetTickCount64())||review.selection.empty())return {{"error","expired"}};
    std::vector<File> primary,dumpLocks;
    bool ok=(inv.flags&~Crash)&&pinRoot(inv,false,primary);
    bool crash=(inv.flags&Crash)&&pinRoot(inv,true,dumpLocks);
    // Compare the pinned volume and allocated file bytes separately. Other applications can change volume space.
    auto available=[&]()->J{
        ULARGE_INTEGER count{};
        if((!ok&&!crash)||!GetDiskFreeSpaceExW((ok?inv.root:inv.dumps).c_str(),&count,nullptr,nullptr)||
           count.QuadPart>9007199254740991ull)return nullptr;
        return count.QuadPart;
    };
    auto before=available();
    U64 bytes=0,allocatedBefore=0,allocatedAfter=0;
    int changed=0;
    J issues=J::array();
    const bool deleting=review.mode=="delete";
    for(auto pos:review.selection){
        const auto& file=inv.files.at(pos);
        bool pinned=file.kind=="crash"?crash:ok;
        U64 was{},now{};
        string error=meter.cancel?"cancel":!pinned?"changed":applyOne(inv,file,review.mode,meter,was,now);
        if(error.empty()){bytes+=file.stamp.bytes;++changed;allocatedBefore+=was;allocatedAfter+=now;}
        else{++meter.ignored;issues.push_back({{"name",utf8(file.relative())},{"kind",file.kind},{"reason",error}});}
        ++meter.count;
    }
    J report={{"availableBefore",before},{"availableAfter",available()},{"planned",review.total},{"bytes",bytes},
              {"mode",review.mode},{"changed",changed},{"removed",deleting?changed:0},{"skipped",meter.ignored.load()},
              {"cancelled",meter.cancel.load()},{"issues",std::move(issues)}};
    if(!deleting){report["allocatedBefore"]=allocatedBefore;report["allocatedAfter"]=allocatedAfter;}
    return {{"report",std::move(report)}};
}

// Only inventory numbers can be used to prepare an action. The reviewed selection
// is bound to the scan, kept outside the renderer and consumed exactly once.
inline string nonce(){
    GUID g{};wchar_t text[40]{};
    if(CoCreateGuid(&g)!=S_OK||!StringFromGUID2(g,text,int(std::size(text))))return {};
    return utf8(text);
}
struct Confirmation {
    string proof;
    U64 at{};
    Review agreed;
    J prepare(const Inventory& inv,const J& ids,const string& mode="delete"){
        *this={};
        if(!select(inv,ids,agreed,mode)||(proof=nonce()).empty())return {{"error","expired"}};
        at=GetTickCount64();
        return {{"mode",mode},{"proof",proof},{"count",agreed.selection.size()},{"total",agreed.total}};
    }
    bool take(const Inventory& inv,const J& ids,const string& key,Review& out,const string& mode="delete"){
        out={};
        Confirmation once=std::move(*this);*this={};
        Review actual;
        auto now=GetTickCount64();
        if(key.empty()||key!=once.proof||now<once.at||now-once.at>=180000||mode!=once.agreed.mode||!select(inv,ids,actual,mode)||
            actual.selection!=once.agreed.selection||actual.total!=once.agreed.total)return false;
        out=std::move(actual);return true;
    }
};
struct Entry {
    wstring path;
    Stamp stamp;
    int parent{};
    U64 total{};
    size_t files{};
    bool directory()const{return (stamp.attributes&FILE_ATTRIBUTE_DIRECTORY)!=0;}
};
struct Locations {
    std::map<int,Entry> items;
    wstring root;
    Stamp rootIdentity;
    U64 issued{};
    bool live(U64 now)const{return issued&&now>=issued&&now-issued<15*60000;}
    bool validate(int id,wstring& path,std::vector<File>& held)const{
        auto i=items.find(id);
        if(i==items.end()||!live(GetTickCount64()))return false;
        const Entry& x=i->second;
        Stamp current;path=x.path;
        if(x.directory())return anchor(path,held,current)&&x.stamp.sameFolder(current);
        auto parent=path.substr(0,path.find_last_of(L'\\'));
        if(parent.size()==2)parent+=L'\\';
        if(!anchor(parent,held,current))return false;
        File h=openFile(path,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE);
        if(!h||!inspect(h.value,current)||!x.stamp.sameFile(current)||!sameObjectName(h.value,path))return false;
        held.push_back(std::move(h));return true;
    }
};
inline wstring leaf(const wstring& path){return path.substr(path.find_last_of(L'\\')+1);}
// Read directory records in batches. Opening every file here would turn a size
// breakdown into a content scan (and could activate on-access virus scanning).
template<class Visit>
bool records(const wstring& path,const Stamp& parent,Progress& meter,Visit visit){
    File h(CreateFileW(widePath(path).c_str(),FILE_LIST_DIRECTORY|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,
        nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
    Stamp check;
    if(!h||!inspect(h.value,check)||!parent.sameFolder(check)||!sameObjectName(h.value,path))return false;
    auto buffer=std::make_unique<unsigned char[]>(65536);
    bool first=true;
    for(;;){
        if(!GetFileInformationByHandleEx(h.value,first?FileIdExtdDirectoryRestartInfo:FileIdExtdDirectoryInfo,buffer.get(),65536)){
            if(GetLastError()==ERROR_NO_MORE_FILES)return true;
            if(!first)return false;
            // A local file system may lack the extended directory information class.
            return entries(path,meter,[&](const WIN32_FIND_DATAW& row){
                Stamp s;
                if(row.dwFileAttributes&invisible){++meter.ignored;return true;}
                if(row.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)s.attributes=row.dwFileAttributes;
                else{
                    auto full=join(path,row.cFileName);
                    auto f=openFile(full,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE);
                    if(!f||!inspect(f.value,s)||!sameObjectName(f.value,full)){++meter.ignored;return true;}
                }
                return visit(row.cFileName,s);
            });
        }
        first=false;
        for(size_t recordPos=0;;){
            if(meter.cancel)return true;
            constexpr auto base=offsetof(FILE_ID_EXTD_DIR_INFO,FileName);
            if(recordPos+base>65536)return false;
            auto& e=*reinterpret_cast<const FILE_ID_EXTD_DIR_INFO*>(buffer.get()+recordPos);
            if(e.FileNameLength%sizeof(wchar_t)||e.FileNameLength>65536-recordPos-base)return false;
            wstring name(e.FileName,e.FileNameLength/sizeof(wchar_t));
            if(name!=L"."&&name!=L".."){
                if(++meter.count>80000){meter.partial=true;return true;}
                Stamp s;
                s.id.volume=parent.id.volume;
                std::copy_n(e.FileId.Identifier,16,s.id.key.begin());
                s.created=U64(e.CreationTime.QuadPart);s.changed=U64(e.ChangeTime.QuadPart);
                s.written=U64(e.LastWriteTime.QuadPart);s.bytes=U64(e.EndOfFile.QuadPart);
                s.attributes=e.FileAttributes;
                if(!component(name)||s.id.key==Identity{}.key)++meter.ignored;
                else if(!visit(name,s))return true;
            }
            if(!e.NextEntryOffset)break;
            if(e.NextEntryOffset<base+e.FileNameLength||e.NextEntryOffset%8||e.NextEntryOffset>65536-recordPos)return false;
            recordPos+=e.NextEntryOffset;
        }
    }
}
class Survey {
    Progress& meter;
    Locations& index;
    std::vector<Entry> folders,files;
    std::set<Identity> counted;
    U64 pathUnits=0,bytesRead=0,comparisons=0;
    int hardlinks=0;
    J rows=J::array();
    size_t textBytes=0;
    // Keep result transport and recursive work bounded. No data leaves this machine.
    static constexpr U64 textLimit=1500000,maximumRead=2ull*1024*1024*1024;
    const U64 readLimit;
    size_t beyondBudget{};
    std::array<char,65536> left{},right{};
    bool limit=false,rootFailed=false;
    void walk(size_t which,std::vector<File>& held,unsigned depth){
        auto path=folders.at(which).path;
        auto parent=folders.at(which).stamp;
        if(!records(path,parent,meter,[&](const wstring& name,Stamp s){
            if(meter.cancel||meter.count>80000||pathUnits>10000000){meter.partial=true;return false;}
            if(s.attributes&invisible){++meter.ignored;return true;}
            wstring full=join(path,name);
            if(full.size()>1450){++meter.ignored;meter.partial=true;return true;}
            if(s.attributes&FILE_ATTRIBUTE_DIRECTORY){
                if(depth>=48||folders.size()>12000){meter.partial=true;++meter.ignored;return true;}
                if(!folder(full,held,s)){++meter.ignored;return true;}
                if(s.attributes&invisible){held.pop_back();++meter.ignored;return true;}
                auto sub=folders.size();pathUnits+=full.size();
                folders.push_back({std::move(full),s,int(which)});
                walk(sub,held,depth+1);
                held.pop_back();
                folders[which].total+=folders[sub].total;
                folders[which].files+=folders[sub].files;
            }else{
                if(s.bytes>9007199254740991ull){
                    ++meter.ignored;return true;
                }
                if(!counted.insert(s.id).second){++hardlinks;return true;}
                pathUnits+=full.size();
                folders[which].total+=s.bytes;
                ++folders[which].files;
                files.push_back({std::move(full),s,int(which),s.bytes,1});
            }
            return !meter.cancel;
        })){
            if(!which&&!meter.count)rootFailed=true;
            ++meter.ignored;
        }
    }
    bool ready(const File& h,const Entry& entry){
        Stamp s;
        if(!h||!inspect(h.value,s)||!entry.stamp.sameFile(s)||!sameObjectName(h.value,entry.path)){
            ++meter.ignored;return false;
        }
        return true;
    }
    // Parent paths can change after enumeration. Pin the path again before
    // opening a candidate so a replacement junction cannot redirect the read.
    struct Directory {
        wstring path;
        std::vector<File> locks;
    };
    Directory anchors[2];
    bool pin(const Entry& file,Directory& guard){
        const auto& parent=folders.at(file.parent);
        if(guard.path==parent.path)return true;
        guard={};
        Stamp current;
        if(!anchor(parent.path,guard.locks,current)||!parent.stamp.sameFolder(current)){
            ++meter.ignored;guard={};return false;
        }
        guard.path=parent.path;return true;
    }
    // Both files stay open without write or delete sharing while we compare.
    bool identical(const Entry& a,const Entry& b){
        if(a.total!=b.total||a.stamp.id==b.stamp.id)return false;
        if(++comparisons>30000){meter.partial=true;limit=true;return false;}
        if(a.total>(readLimit-bytesRead)/2){meter.partial=true;return false;}
        if(!pin(a,anchors[0]))return false;
        auto x=openFile(a.path,GENERIC_READ,FILE_SHARE_READ);
        if(!pin(b,anchors[1]))return false;
        auto y=openFile(b.path,GENERIC_READ,FILE_SHARE_READ);
        if(!ready(x,a)||!ready(y,b))return false;
        U64 remaining=a.total;
        while(remaining&&!meter.cancel){
            auto need=DWORD(std::min<U64>(left.size(),remaining));
            auto read=[&](HANDLE h,char* buffer){
                DWORD n{};
                auto ok=ReadFile(h,buffer,need,&n,nullptr);
                bytesRead+=n;meter.readBytes=bytesRead;
                return ok&&n==need;
            };
            if(!read(x.value,left.data())||!read(y.value,right.data())){++meter.ignored;return false;}
            if(std::memcmp(left.data(),right.data(),need))return false;
            remaining-=need;
        }
        return !remaining&&!meter.cancel&&ready(x,a)&&ready(y,b);
    }
    bool add(const Entry& entry,int id,const char* kind,int group=0){
        auto path=utf8(entry.path),name=utf8(leaf(entry.path));
        size_t cost=path.size()+name.size()+entry.path.size()/2+196;
        if(textBytes+cost>textLimit){meter.partial=true;return false;}
        textBytes+=cost;
        rows.push_back({{"id",id},{"parent",entry.parent},{"name",std::move(name)},{"path",std::move(path)},
                        {"bytes",entry.total},{"kind",kind},{"group",group},{"files",entry.files}});
        constexpr U64 epoch=116444736000000000ull;
        if(!entry.directory()&&entry.stamp.written>epoch)
            rows.back()["modified"]=(entry.stamp.written-epoch)/10000;
        index.items.emplace(id,entry);return true;
    }
    // The sample is only a way to reject non-matches. Every positive result
    // still goes through identical() with both handles pinned. Read both ends
    // so equal headers do not force a quadratic number of full comparisons.
    struct Sample {size_t key{};bool valid=false;};
    using Samples=std::vector<Sample>;
    void sampleRange(size_t start,size_t end,Samples& result,size_t first){
        Directory guard;
        std::array<char,4096> buf{};
        for(size_t i=start;i<end&&!meter.cancel;++i){
            const auto& file=files[i];
            ++meter.compared;
            if(!pin(file,guard))continue;
            auto f=openFile(file.path,GENERIC_READ,FILE_SHARE_READ);
            if(!ready(f,file)||meter.cancel)continue;
            const auto total=DWORD(std::min<U64>(file.total,buf.size()));
            const auto part=file.total>buf.size()?total/2:total;
            auto readPart=[&](char* dest){
                DWORD n{};
                auto ok=ReadFile(f.value,dest,part,&n,nullptr);
                meter.readBytes+=n;
                return ok&&n==part;
            };
            if(!readPart(buf.data())){++meter.ignored;continue;}
            if(part!=total){
                if(meter.cancel)break;
                LARGE_INTEGER offset{};offset.QuadPart=-LONGLONG(part);
                if(!SetFilePointerEx(f.value,offset,nullptr,FILE_END)||!readPart(buf.data()+part)){
                    ++meter.ignored;continue;
                }
            }
            result[i-first]={std::hash<std::string_view>{}(std::string_view(buf.data(),total)),true};
        }
    }
    void samples(size_t start,size_t end,Samples& output){
        const auto n=end-start;
        output.assign(n,{});
        // Each worker owns its buffer, ancestor locks and disjoint slots. Use
        // at most one extra reader and reserve the byte budget before launch.
        auto middle=start;
        std::future<void> worker;
        if(n>=96&&GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)>=4){
            middle=start+n/2;
            try{
                worker=std::async(std::launch::async,[&,start,middle,end]{sampleRange(middle,end,output,start);});
            }catch(const std::system_error&){middle=start;}
        }
        sampleRange(start,middle==start?end:middle,output,start);
        if(worker.valid())worker.get();
        bytesRead=meter.readBytes.load();
    }
    void duplicates(){
        meter.comparing=true;
        int group=0,id=30000;
        Samples sampleKeys;
        for(size_t start=0;start<files.size()&&!meter.cancel&&!limit;){
            auto size=files[start].total;
            if(size==0)break;
            size_t end=start+1;
            while(end<files.size()&&files[end].total==size)++end;
            if(end>start+1){
                const bool filter=end-start>8;
                std::map<size_t,std::vector<std::pair<size_t,int>>> bySample;
                // A pair of disk images may exceed the cap on its own. Leave
                // the unread budget available for smaller equal-size groups.
                bool over=false;
                auto room=[&](size_t i){
                    if(size<=(readLimit-bytesRead)/2)return true;
                    beyondBudget+=end-i;meter.partial=true;over=true;
                    return false;
                };
                for(size_t base=start;base<end&&!meter.cancel&&!limit;){
                    if(!room(base))break;
                    size_t stop=end;
                    if(filter){
                        const auto allowance=(readLimit-bytesRead-2*size)/std::min<U64>(size,4096);
                        if(allowance<std::min<size_t>(2,end-base)){beyondBudget+=end-base;meter.partial=true;break;}
                        stop=base+std::min<size_t>({size_t(allowance),end-base,256});
                        samples(base,stop,sampleKeys);
                    }
                    for(size_t i=base;i<stop&&!meter.cancel&&!limit;++i){
                        if(!filter)++meter.compared;
                        else if(!sampleKeys[i-base].valid)continue;
                        if(!room(i))break;
                        auto& reps=bySample[filter?sampleKeys[i-base].key:0];
                        bool found=false;
                        for(auto& [pos,number]:reps){
                            if(limit||meter.cancel)break;
                            if(!room(i))break;
                            if(!identical(files[pos],files[i]))continue;
                            // Keep space for a complete pair. Do not truncate
                            // the second member of a newly displayed group.
                            if(id+(number?1:2)>30400||textBytes+2*5*1450+2000>textLimit){meter.partial=true;return;}
                            if(!number){
                                number=++group;
                                if(!add(files[pos],++id,"dup",number))return;
                            }
                            if(!add(files[i],++id,"dup",number))return;
                            found=true;break;
                        }
                        if(over)break;
                        if(!found)reps.push_back({i,0});
                    }
                    if(over)break;
                    base=stop;
                }
            }
            start=end;
        }
    }
public:
    Survey(Progress& p,Locations& result,U64 budget=maximumRead):meter(p),index(result),
        readLimit(std::min(budget,maximumRead)){}
    J run(wstring root,const Stamp* expected){
        index={};
        std::vector<File> held;
        Stamp identity;
        while(root.size()>3&&root.back()==L'\\')root.pop_back();
        if(!anchor(root,held,identity))return {{"error","unsupported"}};
        if(expected&&!expected->sameFolder(identity))return {{"error","changed"}};
        folders.push_back({root,identity});
        walk(0,held,0);
        if(meter.cancel)return {{"cancelled",true}};
        if(rootFailed)return {{"error","denied"}};
        std::sort(files.begin(),files.end(),[](const auto& a,const auto& b){
            return a.total==b.total?a.path<b.path:a.total>b.total;
        });
        for(size_t i=0;i<std::min<size_t>(files.size(),200);++i)
            if(!add(files[i],20000+int(i),"large"))break;
        // The size limit must not favor the first enumerated directory.
        // Equal sizes keep their traversal order, so ancestors always precede
        // their children and every published folder has a working way back.
        std::vector<size_t> ranking;
        for(size_t i=1;i<folders.size();++i)ranking.push_back(i);
        std::stable_sort(ranking.begin(),ranking.end(),[&](size_t a,size_t b){
            return folders[a].total>folders[b].total;
        });
        size_t published=0;
        for(auto i:ranking){
            if(++published>1600||textBytes>textLimit*2/3||!add(folders[i],int(i),"folders")){meter.partial=true;break;}
        }
        // The metadata timestamp describes modification, never last use.
        // Entries may overlap the top 200, but count each file once per view.
        const U64 now=clockTicks(),halfYear=180ull*24*3600*10000000;
        size_t older=0,shown=0;
        U64 olderBytes=0;
        for(auto& file:files){
            if(file.stamp.written<=116444736000000000ull||file.stamp.written>now-halfYear||file.total==0)continue;
            ++older;olderBytes+=file.total;
            if(shown>=200)continue;
            // Keep at least 1/5 of the text budget for comparison groups.
            if(textBytes>textLimit*4/5||!add(file,21000+int(shown),"older")){
                meter.partial=true;continue;
            }
            ++shown;
        }
        if(expected)duplicates();
        if(meter.cancel){index={};return {{"cancelled",true}};}
        std::stable_sort(rows.begin(),rows.end(),[](const J& a,const J& b){
            if(a["kind"]!=b["kind"])return a["kind"]<b["kind"];
            return a["kind"]=="dup"?a["group"]<b["group"]:a["bytes"]>b["bytes"];
        });
        if(folders[0].total>9007199254740991ull){index={};return {{"error","unsupported"}};}
        index.issued=GetTickCount64();index.root=root;index.rootIdentity=identity;
        return {{"root",utf8(root)},{"bytes",folders[0].total},{"files",files.size()},
                {"older",older},{"olderBytes",olderBytes},{"links",hardlinks},{"read",bytesRead},{"beyondBudget",beyondBudget},{"compared",expected!=nullptr},{"rows",std::move(rows)}};
    }
};
inline J analyze(const wstring& dir,Locations& locations,Progress& meter,const Stamp* expected=nullptr){
    return std::make_unique<Survey>(meter,locations)->run(dir,expected);
}

struct Reg {
    HKEY key{};
    Reg()=default;
    Reg(const Reg&)=delete;
    ~Reg(){if(key)RegCloseKey(key);}
    DWORD number(const wchar_t* name)const{
        DWORD value{},len=sizeof(value);
        return RegGetValueW(key,nullptr,name,RRF_RT_REG_DWORD,nullptr,&value,&len)==ERROR_SUCCESS?value:0;
    }
    string label(const wchar_t* name)const{
        wchar_t value[240]{};
        DWORD len=sizeof(value);
        if(RegGetValueW(key,nullptr,name,RRF_RT_REG_SZ,nullptr,value,&len)!=ERROR_SUCCESS)return {};
        wstring s=value;
        for(auto c:s)if(c<32||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069))return {};
        return utf8(s);
    }
};
inline string reportedDate(const string& raw){
    // Strict yyyyMMdd. This is installer metadata, not a usage timestamp.
    if(raw.size()!=8||raw.find_first_not_of("0123456789")!=raw.npos)return {};
    int yyyy=std::stoi(raw.substr(0,4)),mm=std::stoi(raw.substr(4,2)),dd=std::stoi(raw.substr(6,2));
    constexpr int days[]{0,31,28,31,30,31,30,31,31,30,31,30,31};
    if(yyyy<1970||mm<1||mm>12||dd<1)return {};
    const int leap=(mm==2&&yyyy%4==0&&(yyyy%100!=0||yyyy%400==0))?1:0;
    if(dd>days[mm]+leap)return {};
    return raw.substr(0,4)+"-"+raw.substr(4,2)+"-"+raw.substr(6,2);
}
inline J applications(Progress& meter){
    J rows=J::array();
    std::set<std::tuple<bool,wstring,string,string,string,DWORD>> seen;
    size_t chars=0;
    for(HKEY hive:{HKEY_LOCAL_MACHINE,HKEY_CURRENT_USER})for(REGSAM view:{KEY_WOW64_64KEY,KEY_WOW64_32KEY}){
        Reg list;
        if(RegOpenKeyExW(hive,L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall",0,
            KEY_ENUMERATE_SUB_KEYS|view,&list.key)!=ERROR_SUCCESS)continue;
        for(DWORD i=0;i<8000&&!meter.cancel&&!meter.partial;++i){
            wchar_t name[270]{};DWORD len=DWORD(std::size(name));
            auto status=RegEnumKeyExW(list.key,i,name,&len,nullptr,nullptr,nullptr,nullptr);
            if(status==ERROR_NO_MORE_ITEMS)break;
            if(status!=ERROR_SUCCESS){++meter.ignored;break;}
            ++meter.count;
            Reg item;
            if(RegOpenKeyExW(list.key,name,0,KEY_QUERY_VALUE|view,&item.key)!=ERROR_SUCCESS){++meter.ignored;continue;}
            if(item.number(L"SystemComponent"))continue;
            auto title=item.label(L"DisplayName"),version=item.label(L"DisplayVersion"),vendor=item.label(L"Publisher");
            if(title.empty())continue;
            DWORD size=item.number(L"EstimatedSize");
            if(!seen.emplace(hive==HKEY_LOCAL_MACHINE,name,title,vendor,version,size).second)continue;
            chars+=title.size()+version.size()+vendor.size()+155;
            if(rows.size()>=3000||chars>1300000){meter.partial=true;break;}
            rows.push_back({{"id",rows.size()+1},{"name",title},{"version",version},{"publisher",vendor},
                {"reportedDate",reportedDate(item.label(L"InstallDate"))},{"scope",hive==HKEY_LOCAL_MACHINE?"system":"user"},{"kind","apps"},{"bytes",U64(size)*1024}});
        }
    }
    if(meter.cancel)return {{"cancelled",true}};
    std::stable_sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a["bytes"]>b["bytes"];});
    return {{"rows",std::move(rows)}};
}
} // namespace airfiles
