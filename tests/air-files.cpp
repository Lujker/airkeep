// Isolated NTFS test. No calls to tempRoot, user folders, registry or the shell.
#include "../src/air_files.hpp"
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <psapi.h>
#include <filesystem>
using namespace airfiles;
#define REQUIRE(c) do{if(!(c)){std::fprintf(stderr,"check failed at %d: %s (%lu)\n",__LINE__,#c,GetLastError());std::exit(2);}}while(false)
struct Tree {
    wstring base;
    std::vector<wstring> names,dirs;
    Tree(){
        const auto token=nonce();
        REQUIRE(!token.empty());
        auto root=std::filesystem::absolute(L"build\\airkeep").wstring();
        std::vector<File> locks;Stamp stamp;
        REQUIRE(anchor(root,locks,stamp));
        base=join(root,L"tree-"+wstring(token.begin(),token.end()));
        REQUIRE(CreateDirectoryW(base.c_str(),nullptr));
        dirs.push_back(base);
    }
    wstring dir(const wstring& sub){
        auto path=join(base,sub);
        REQUIRE(CreateDirectoryW(path.c_str(),nullptr));
        dirs.push_back(path);
        return path;
    }
    wstring make(const wstring& name,string data="abcd",bool old=true,bool replace=false,int weeks=2){
        auto path=join(base,name);
        auto h=File(CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,replace?TRUNCATE_EXISTING:CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        REQUIRE(h);
        DWORD n{};REQUIRE(WriteFile(h.value,data.c_str(),DWORD(data.size()),&n,nullptr)&&n==data.size());
        if(old){
            auto time=clockTicks()-weeks*week;
            FILETIME t{DWORD(time),DWORD(time>>32)};REQUIRE(SetFileTime(h.value,&t,nullptr,&t));
        }
        if(!replace)names.push_back(path);
        return path;
    }
    void alias(const wstring& path,const wstring& name){
        auto to=join(base,name);
        REQUIRE(CreateHardLinkW(to.c_str(),path.c_str(),nullptr));names.push_back(to);
    }
    bool link(const wstring& path,const wstring& name,bool dir){
        auto to=join(base,name);
        if(!CreateSymbolicLinkW(to.c_str(),path.c_str(),(dir?SYMBOLIC_LINK_FLAG_DIRECTORY:0)|SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE))return false;
        (dir?dirs:names).push_back(to);return true;
    }
    ~Tree(){
        for(auto& path:names){
            REQUIRE(path.starts_with(base+L"\\"));
            if(!DeleteFileW(path.c_str()))REQUIRE(GetLastError()==ERROR_FILE_NOT_FOUND||GetLastError()==ERROR_PATH_NOT_FOUND);
        }
        for(auto it=dirs.rbegin();it!=dirs.rend();++it)REQUIRE(RemoveDirectoryW(it->c_str()));
    }
};
static void tempCheck(){
    Tree t;
    t.dir(L"nested");
    t.make(L"nested\\a.tmp");
    t.make(L"new.tmp","fresh",false);
    auto a=t.make(L"old.tmp");
    auto b=t.make(L"setup.log","123456");
    auto c=t.make(L"change.LOG","old");
    auto d=t.make(L"link.tmp","first");
    t.make(L"t3code.tmp");t.make(L".log");t.make(L"string.txt");t.make(L"empty.tmp","");
    t.alias(t.make(L"link2.tmp"),L"link3.tmp");
    bool sym=t.link(a,L"reparse.tmp",false);
    bool symdir=t.link(join(t.base,L"nested"),L"unsafe",true);
    if(symdir){
        Progress p;Inventory inv;
        REQUIRE(scanTemp(join(t.base,L"unsafe"),inv,p).contains("error"));
    }
    auto hidden=t.make(L"hidden.tmp");REQUIRE(SetFileAttributesW(hidden.c_str(),FILE_ATTRIBUTE_HIDDEN));
    {
        auto held=openFile(a,GENERIC_READ,0);REQUIRE(held);
        Inventory inv;Progress p;auto r=scanTemp(t.base,inv,p);REQUIRE(r.at("rows").size()==3);
    }
    Inventory inv;Progress p;
    auto r=scanTemp(t.base,inv,p);
    REQUIRE(inv.files.size()==4&&r.at("root")==utf8(t.base));
    REQUIRE(!tempType(L"openai.log").size()&&!tempType(L"..\\outside.tmp").size()&&!tempType(L"one:tmp.log").size());
    Review plan;
    REQUIRE(!airfiles::select(inv,J::array(),plan));
    REQUIRE(!airfiles::select(inv,J{1,1},plan));
    REQUIRE(!airfiles::select(inv,J{0},plan));
    REQUIRE(!airfiles::select(inv,J{-1},plan));
    REQUIRE(!airfiles::select(inv,J{1.0},plan));
    REQUIRE(!airfiles::select(inv,J{"old.tmp"},plan));
    REQUIRE(!airfiles::select(inv,J{5},plan));
    J ids{1,2,3,4};
    Confirmation review;
    auto key=review.prepare(inv,ids).at("proof").get<string>();
    REQUIRE(!review.take(inv,J{2},key,plan));
    REQUIRE(!review.take(inv,ids,key,plan));
    key=review.prepare(inv,ids).at("proof").get<string>();
    review.at=GetTickCount64()+1'000'000;
    REQUIRE(!review.take(inv,ids,key,plan));
    key=review.prepare(inv,ids).at("proof").get<string>();
    REQUIRE(review.take(inv,ids,key,plan));REQUIRE(plan.total==18);
    {
        Progress done;done.cancel=true;
        auto x=applySelection(inv,plan,done).at("report");
        REQUIRE(x.at("cancelled")==true&&x.at("removed")==0&&x.at("skipped")==4);
        Review other;REQUIRE(!review.take(inv,ids,key,other));
    }
    auto locked=openFile(b,GENERIC_READ,0);REQUIRE(locked);
    t.make(L"change.LOG","NEW",true,true); // Same length, reused name and old mtime.
    t.alias(d,L"added-link.tmp");
    Progress op;auto report=applySelection(inv,plan,op).at("report");
    REQUIRE(report.at("availableBefore").is_number_unsigned()&&report.at("availableAfter").is_number_unsigned());
    REQUIRE(report.at("removed")==1&&report.at("bytes")==4&&report.at("skipped")==3);
    REQUIRE(GetFileAttributesW(a.c_str())==INVALID_FILE_ATTRIBUTES);
    REQUIRE(GetFileAttributesW(c.c_str())!=INVALID_FILE_ATTRIBUTES);
    REQUIRE(GetFileAttributesW(d.c_str())!=INVALID_FILE_ATTRIBUTES);
    inv.issued=0;
    REQUIRE(applySelection(inv,plan,op).at("error")=="expired");
    std::printf("Temp inventory, locks, changes, links, cancellation, single use and expiry passed. symlink(file=%d,dir=%d)\n",sym,symdir);
}
static void replaced(){
    Tree t;
    auto dir=t.dir(L"folder");
    auto file=t.make(L"folder\\one.tmp");
    Inventory inv;Progress p;Review plan;
    auto r=scanTemp(dir,inv,p);REQUIRE(r.at("rows").size()==1);REQUIRE(airfiles::select(inv,J{1},plan));
    REQUIRE(MoveFileW(dir.c_str(),join(t.base,L"old").c_str()));
    t.dirs.back()=join(t.base,L"old");t.names[0]=join(t.dirs.back(),L"one.tmp");
    t.dir(L"folder");t.make(L"folder\\one.tmp");
    Progress op;
    auto report=applySelection(inv,plan,op).at("report");
    REQUIRE(report.at("removed")==0&&report.at("availableBefore").is_null()&&report.at("availableAfter").is_null());
    REQUIRE(GetFileAttributesW(file.c_str())!=INVALID_FILE_ATTRIBUTES);
    REQUIRE(GetFileAttributesW(t.names.front().c_str())!=INVALID_FILE_ATTRIBUTES);
    Progress cn;cn.cancel=true;
    REQUIRE(scanTemp(dir,inv,cn).at("cancelled")==true&&!inv.issued);
}
static void policy(){
    Tree t;
    auto first=t.make(L"blocked.tmp");auto second=t.make(L"other.tmp");
    Inventory inv;Progress p;Review plan;
    REQUIRE(scanTemp(t.base,inv,p).at("rows").size()==2&&airfiles::select(inv,J{1,2},plan));
    REQUIRE(SetFileAttributesW(first.c_str(),FILE_ATTRIBUTE_READONLY));
    REQUIRE(SetFileAttributesW(second.c_str(),FILE_ATTRIBUTE_READONLY));
    // An OS refusal must leave both targets present, with no attempt to relax protection.
    auto op=applySelection(inv,plan,p).at("report");
    REQUIRE(op.at("removed")==0&&op.at("skipped")==2);
    for(const auto& item:{first,second}){
        REQUIRE(GetFileAttributesW(item.c_str())==FILE_ATTRIBUTE_READONLY);
        REQUIRE(SetFileAttributesW(item.c_str(),FILE_ATTRIBUTE_NORMAL));
    }
    REQUIRE(scanTemp(t.base+L"\\..",inv,p).at("error")=="denied");
    REQUIRE(scanTemp(t.base+L"\\missing",inv,p).at("error")=="denied");
    std::puts("Changed protection, unsupported or unavailable source passed.");
}
static void storageTools(){
    REQUIRE(groups(J{"tmp","log"})==Basic&&groups(J{"trace","nested","crash"})==(Trace|Nested|Crash));
    for(auto invalid:{J{},J::array(),J{"tmp","tmp"},J{1},J{"C:\\Temp"},J{"log","*"},J{"crash","log",0}})REQUIRE(!groups(invalid));
    Tree t;
    auto temp=t.dir(L"Temp"),dump=t.dir(L"CrashDumps");
    t.dir(L"Temp\\logs");t.dir(L"Temp\\logs\\old");t.dir(L"Temp\\logs\\old\\deeper");
    t.dir(L"Temp\\App Profile");t.dir(L"Temp\\T3");t.dir(L"Temp\\codex-tools");
    auto seed=[&](const wstring& name){return t.make(name,"ok",true,false,6);};
    t.make(L"Temp\\logs\\two.tmp");t.make(L"Temp\\fresh.etl");t.make(L"CrashDumps\\stale.exe.32.dmp");
    seed(L"Temp\\App Profile\\app.log");seed(L"Temp\\T3\\nothing.log");seed(L"Temp\\codex-tools\\test.tmp");
    seed(L"Temp\\logs\\old\\deeper\\too-old.log");seed(L"Temp\\logs\\task.etl");seed(L"Temp\\report.dmp");
    seed(L"CrashDumps\\report.dmp");seed(L"CrashDumps\\task.exe.other.dmp");seed(L"CrashDumps\\codex.exe.11.dmp");
    seed(L"CrashDumps\\test.exe..dmp");seed(L"CrashDumps\\test.exe.12345678901.dmp");
    auto first=seed(L"Temp\\logs\\item.tmp");
    seed(L"Temp\\logs\\old\\second.LOG");seed(L"Temp\\stats.etl");seed(L"Temp\\sample.blg");
    auto crash=seed(L"CrashDumps\\test.EXE.123.dmp");
    t.link(join(temp,L"logs"),L"Temp\\shadow",true);
    t.link(first,L"Temp\\logs\\sym.log",false);
    Inventory inv;Progress p1,p2,p3,p4,p5;
    REQUIRE(scanTemp(temp,inv,p1).at("rows").empty());
    auto r=scanTemp(temp,inv,p2,Nested);
    REQUIRE(p2.partial&&r.at("rows").size()==2&&inv.files[0].kind=="nested");
    REQUIRE(scanTemp(temp,inv,p3,Trace).at("rows").size()==2);
    r=scanTemp(temp,inv,p4,Crash,join(t.base,L"unavailable"));
    REQUIRE(p4.partial&&!r.at("missing").empty()&&r.at("rows").empty());
    r=scanTemp(temp,inv,p5,All,dump);
    REQUIRE(r.at("rows").size()==5&&r.at("dumps")==utf8(dump)&&r.at("missing").empty());
    J ids=J::array();
    {
        std::vector<File> held;
        wstring checked;
        REQUIRE(!locate(inv,0,checked,held)&&!locate(inv,6,checked,held));
        for(auto& row:r.at("rows")){
            auto n=row.at("id").get<size_t>();
            REQUIRE(!row.at("packable").get<bool>()&&locate(inv,n,checked,held));
            REQUIRE(checked==join(row.at("kind")=="crash"?dump:temp,inv.files[n-1].relative()));
            ids.push_back(n);
        }
    }
    Confirmation c; Review plan;
    REQUIRE(c.prepare(inv,ids,"expand").contains("error")&&c.prepare(inv,ids,"other").contains("error"));
    REQUIRE(airfiles::select(inv,ids,plan));
    // Swap out just the parent. The application must refuse this even with an otherwise valid target.
    for(auto& f:inv.files)if(f.kind=="nested")++f.parents[0].stamp.created;
    t.alias(crash,L"CrashDumps\\alias");
    Progress op;
    auto result=applySelection(inv,plan,op).at("report");
    REQUIRE(result.at("removed")==2&&result.at("skipped")==3);
    REQUIRE(GetFileAttributesW(first.c_str())!=INVALID_FILE_ATTRIBUTES);
    REQUIRE(GetFileAttributesW(crash.c_str())!=INVALID_FILE_ATTRIBUTES);
    std::puts("Five explicit groups, age, bounded traversal, unavailable root, reveal, protected folders and changed parents passed.");
}
static void ntfs(){
    Tree t;
    string raw(384*1024,'x');
    raw[17]='\0';raw[11224]='Y';
    auto target=t.make(L"retained.log",raw);
    Inventory inv;Confirmation c;Review plan;
    Progress scan;
    auto r=scanTemp(t.base,inv,scan);
    REQUIRE(r.at("rows").size()==1);
    if(!fileCompression(t.base)){
        REQUIRE(!inv.files.at(0).packable);
        std::puts("SKIP compression round trip (unsupported filesystem)");return;
    }
    REQUIRE(inv.files.at(0).packable);
    auto id=inv.files[0].stamp.id;
    auto ready=[&](const string& mode){return c.prepare(inv,J{1},mode).at("proof").get<string>();};
    REQUIRE(!c.take(inv,J{1},ready("compress"),plan,"delete")&&!c.take(inv,J{1},ready("delete"),plan,"compress"));
    REQUIRE(c.prepare(inv,J{1},"expand").contains("error"));
    Progress cn;cn.cancel=true;
    REQUIRE(c.take(inv,J{1},ready("compress"),plan,"compress"));
    REQUIRE(applySelection(inv,plan,cn).at("report").at("changed")==0);
    {
        auto held=openFile(target,GENERIC_READ,0);REQUIRE(held);
        Progress busy;
        REQUIRE(applySelection(inv,plan,busy).at("report").at("changed")==0);
    }
    for(string action:{"compress","expand"}){
        REQUIRE(c.take(inv,J{1},ready(action),plan,action));
        Progress apply;
        auto y=applySelection(inv,plan,apply).at("report");
        auto a=y.at("allocatedBefore").get<U64>(),b=y.at("allocatedAfter").get<U64>();
        std::printf("NTFS %s allocated %llu -> %llu bytes, %d changed, %d skipped.\n",action.c_str(),a,b,y.at("changed").get<int>(),y.at("skipped").get<int>());
        REQUIRE(y.at("changed")==1&&y.at("removed")==0&&y.at("mode")==action&&y.at("bytes")==raw.size());
        REQUIRE(action=="compress"?b<a:a<b);
        {
            auto h=openFile(target,GENERIC_READ,0);REQUIRE(h);
            string copy(raw.size(),'\0');DWORD n{};
            REQUIRE(ReadFile(h.value,copy.data(),DWORD(copy.size()),&n,nullptr)&&n==copy.size()&&copy==raw);
        }
        Progress again;
        auto next=scanTemp(t.base,inv,again);
        REQUIRE(next.at("rows").size()==1&&inv.files[0].stamp.id==id&&next.at("rows").at(0).at("compressed")==bool(action=="compress"));
        REQUIRE(c.prepare(inv,J{1},action).contains("error"));
    }
    REQUIRE(c.take(inv,J{1},ready("compress"),plan,"compress"));
    t.make(L"retained.log",raw,true,true);
    Progress replaced;
    REQUIRE(applySelection(inv,plan,replaced).at("report").at("changed")==0);
    std::puts("Verified NTFS selection, direction proof, skip, compression, re-scan, decompression, unchanged bytes and same ID.");
}
static void limitedCleanup(){
    Tree t;
    for(size_t i=0;i<1027;++i)t.make(L"file-"+std::to_wstring(i)+L".tmp");
    Progress scan;Inventory inv;Review plan;
    auto r=scanTemp(t.base,inv,scan,Tmp);
    REQUIRE(scan.partial&&inv.files.size()==1024&&r.at("rows").size()==1024);
    J ids=J::array();
    for(size_t n=1;n<=inv.files.size();++n)ids.push_back(n);
    REQUIRE(airfiles::select(inv,ids,plan));
    Progress op;
    std::atomic<bool> wait=true;
    std::thread stop([&]{
        wait=false;
        while(op.count<4)std::this_thread::yield();
        op.cancel=true;
    });
    while(wait)std::this_thread::yield();
    auto report=applySelection(inv,plan,op).at("report");stop.join();
    size_t n=report.at("removed").get<size_t>();
    REQUIRE(n>=4&&n<1024&&report.at("cancelled")==true&&report.at("skipped")==1024-n);
    for(size_t j=0;j<inv.files.size();++j){
        const auto path=join(t.base,inv.files[j].name);
        REQUIRE((GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES)==(j>=n));
    }
    Progress left;
    REQUIRE(scanTemp(t.base,inv,left).at("rows").size()==1027-n);
    std::puts("1024-entry preview cap, partial result and cancellation between files passed.");
}
static void metadata(){
    REQUIRE(reportedDate("20240229")=="2024-02-29"&&reportedDate("20000229")=="2000-02-29");
    for(auto raw:{"20250229","21000229","20241301","20240100","00000000","2024123!","2024-01-03",""})
        REQUIRE(reportedDate(raw).empty());
    Tree t;
    t.make(L"new.txt","1234");
    auto old=t.make(L"archive.txt","123");
    {
        auto h=openFile(old,FILE_WRITE_ATTRIBUTES,0);
        auto then=clockTicks()-30*week;
        FILETIME when{DWORD(then),DWORD(then>>32)};
        REQUIRE(h&&SetFileTime(h.value,nullptr,nullptr,&when));
    }
    t.alias(old,L"also");
    Progress p;Locations loc;
    auto r=analyze(t.base,loc,p);
    REQUIRE(r.at("older")==1&&r.at("olderBytes")==3&&r.at("bytes")==7);
    REQUIRE(r.at("read")==0&&r.at("files")==2);
    int seen=0;
    for(const auto& row:r.at("rows")){
        REQUIRE(row.at("modified")>0);
        if(row.at("kind")!="older")continue;
        REQUIRE(row.at("bytes")==3&&row.at("id")>=21000);
        wstring path;std::vector<File> held;
        REQUIRE(loc.validate(row.at("id").get<int>(),path,held));++seen;
    }
    REQUIRE(seen==1);
    std::puts("Age, hard links and installer date metadata passed.");
}
static void sizes(){
    Tree t;
    auto first=t.make(L"first",string(70000,'z'));
    t.alias(first,L"extra");
    t.dir(L"A");t.dir(L"B");t.dir(L"A\\one");
    t.make(L"A\\one\\second",string(70000,'z'));
    auto third=string(70000,'z');third.back()='Q';
    t.make(L"B\\third",third);
    t.make(L"A\\sub","123456789");
    t.make(L"B\\small","123456789");
    t.link(first,L"symlink",false);
    t.link(t.base,L"A\\loop",true);
    Progress meter;Locations locations;
    Progress initial;
    auto firstScan=analyze(t.base,locations,initial);
    REQUIRE(firstScan.at("compared")==false&&firstScan.at("read")==0);
    auto identity=locations.rootIdentity;
    auto result=analyze(t.base,locations,meter,&identity);
    REQUIRE(result.at("links")==1&&result.at("files")==5&&result.at("bytes")==210018);
    int large=0,folders=0,dupes=0;
    for(const auto& row:result.at("rows")){
        if(row.at("kind")=="large")++large;
        if(row.at("kind")=="folders")++folders;
        if(row.at("kind")=="dup"){++dupes;REQUIRE(row.at("name")!="third");}
        if(row.at("name")=="A")REQUIRE(row.at("bytes")==70009);
        wstring path;std::vector<File> held;
        REQUIRE(locations.validate(row.at("id").get<int>(),path,held)&&row.at("path")==utf8(path));
    }
    REQUIRE(large==5&&folders==3&&dupes==4&&!meter.partial);
    // A scaled-down budget cannot hold even one large pair. The two
    // nine-byte files must still be compared, using the last byte.
    Progress capped;
    auto minimalScan=std::make_unique<Survey>(capped,locations,18)->run(t.base,&identity);
    REQUIRE(capped.partial&&minimalScan.at("beyondBudget")==3&&minimalScan.at("read")==18);
    int matched=0;
    for(const auto& row:minimalScan.at("rows")){
        if(row.at("kind")!="dup")continue;
        REQUIRE(row.at("bytes")==9);
        ++matched;
    }
    REQUIRE(matched==2);
    Progress empty;
    auto zero=std::make_unique<Survey>(empty,locations,0)->run(t.base,&identity);
    REQUIRE(empty.partial&&zero.at("beyondBudget")==5&&zero.at("read")==0);
    std::puts("Oversized pairs do not mask smaller duplicates. Zero and exact byte caps passed.");
    Progress cancel;cancel.cancel=true;
    REQUIRE(analyze(t.base,locations,cancel).at("cancelled")==true&&locations.items.empty());
    std::puts("Read-only analysis, root replacement, hard link accounting and duplicate content passed.");
}
static void cappedTree(){
    Tree t;
    for(int i=0;i<1603;++i)t.dir(L"A"+std::to_wstring(1000+i));
    t.dir(L"Z");t.dir(L"Z\\large");
    t.make(L"Z\\large\\keep.dat",string(32100,'b'));
    Locations locations;Progress progress;
    auto data=analyze(t.base,locations,progress);
    REQUIRE(progress.partial&&data.at("bytes")==32100&&data.at("files")==1&&data.at("read")==0);
    int top=0,child=0;
    for(const auto& row:data.at("rows")){
        if(row.at("kind")!="folders")continue;
        if(row.at("name")=="Z"){REQUIRE(row.at("parent")==0);top=row.at("id").get<int>();}
        if(row.at("name")=="large"){REQUIRE(top&&row.at("parent")==top);++child;}
    }
    REQUIRE(top&&child==1);
    std::puts("Largest folder and ancestors survive a truncated directory listing.");
}
static void sampledComparison(){
    Tree t;
    t.dir(L"a");t.dir(L"b");
    std::wstring busy;
    for(int i=0;i<300;++i){
        auto name=(i<150?L"a\\":L"b\\")+std::to_wstring(1000+i);
        string content(10000,'a');
        // Three equal samples straddle different batches. One of them
        // differs in the middle and must fail the exact comparison.
        const int signature=i==152||i==294?0:i;
        std::memcpy(content.data()+content.size()-4,&signature,4);
        if(i==152)content[5000]='x';
        auto file=t.make(name,content);
        if(i==50)busy=file;
    }
    auto held=openFile(busy,GENERIC_READ,0);REQUIRE(held);
    Locations loc;Progress first;
    REQUIRE(analyze(t.base,loc,first).at("files")==300);
    auto root=loc.rootIdentity;
    Progress progress;
    auto output=analyze(t.base,loc,progress,&root);
    REQUIRE(!progress.partial&&progress.compared==300&&progress.ignored==1);
    std::vector<string> names;
    for(const auto& row:output.at("rows"))
        if(row.at("kind")=="dup")names.push_back(row.at("name").get<string>());
    REQUIRE(names==std::vector<string>({"1000","1294"}));
    REQUIRE(output.at("read").get<U64>()<300*4096+100000);
    // Early cancellation must join both readers and release the handles.
    Progress early;
    auto work=std::async(std::launch::async,[&]{return analyze(t.base,loc,early,&root);});
    while(!early.compared.load()&&work.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)std::this_thread::yield();
    early.cancel=true;
    const auto cancelled=work.get();
    REQUIRE(cancelled.value("cancelled",false)&&loc.items.empty());
    std::puts("Duplicate sampling, same ends with different middle, locked files, cancellation and cross-batch matches passed.");
}
static void bench(int n){
    Tree t;
    for(int i=0;i<n;++i){
        if(i%100==0)t.dir(std::to_wstring(i/100));
        string content(128,'a');
        std::memcpy(content.data(),&i,sizeof(i));
        t.make(std::to_wstring(i/100)+L"\\"+std::to_wstring(i)+L".dat",content);
    }
    auto ticks=[](){return std::chrono::steady_clock::now();};
    auto then=ticks();
    Progress p;Locations loc;
    auto result=analyze(t.base,loc,p);
    REQUIRE(result.at("compared")==false&&result.at("read")==0);
    auto initial=std::chrono::duration<double,std::milli>(ticks()-then).count();
    auto identity=loc.rootIdentity;
    then=ticks();
    Progress extra;
    result=analyze(t.base,loc,extra,&identity);
    REQUIRE(!extra.partial&&result.at("compared")==true);
    REQUIRE(result.at("files")==n&&result.at("bytes")==n*128);
    PROCESS_MEMORY_COUNTERS_EX info{};
    GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&info),sizeof(info));
    std::printf("survey %d files: %.2f ms metadata, %.2f ms with comparison, peak WS %.2f MiB, private %.2f MiB, partial %d, read %llu bytes\n",
       n,initial,std::chrono::duration<double,std::milli>(ticks()-then).count(),double(info.PeakWorkingSetSize)/1048576,double(info.PrivateUsage)/1048576,
       extra.partial,result.at("read").get<U64>());
}
int main(int argc,char** argv){
    if(argc>1){bench(std::atoi(argv[1]));return 0;}
    tempCheck();replaced();policy();storageTools();ntfs();limitedCleanup();metadata();sizes();cappedTree();sampledComparison();return 0;
}
