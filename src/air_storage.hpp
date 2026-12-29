// Included in desk. All work is started from the primary, trusted desktop UI.
// The shell picker yields a read-only source. Cleanup never accepts a path.
namespace housekeeping {
using airfiles::Inventory;
using airfiles::Locations;
using airfiles::Progress;
struct Outcome {
    Inventory inventory;
    Locations locations;
    J result;
};
std::unique_ptr<Progress> progress;
std::future<Outcome> worker;
string currentOp,inventoryKey,locationsKey;
airfiles::Confirmation confirmation;
Inventory inventory;
Locations locations;
ULONGLONG nextSignal{};
bool discard=false,picking=false;

void reply(const string& op,J data){
    data["op"]=op;
    send({{"housekeeping",std::move(data)}});
}
void clear(){
    discard=true;
    if(progress)progress->cancel=true;
    inventory={};locations={};confirmation={};
    inventoryKey.clear();locationsKey.clear();
}
void shutdown(){
    clear();
    if(worker.valid())worker.wait();
}
void poll(){
    auto now=GetTickCount64();
    if(!inventoryKey.empty()&&!inventory.live(now)){inventory={};inventoryKey.clear();confirmation={};}
    if(!locationsKey.empty()&&!locations.live(now)){locations={};locationsKey.clear();}
    if(!worker.valid())return;
    if(!done(worker)){
        if(!discard&&progress&&now>=nextSignal){
            reply(currentOp,{{"progress",true},{"stage",progress->comparing?"compare":"scan"},
                             {"count",progress->count.load()},{"ignored",progress->ignored.load()},
                             {"comparedCount",progress->compared.load()},{"read",progress->readBytes.load()}});
            nextSignal=now+160;
        }
        return;
    }
    try{
        auto data=worker.get();
        progress.reset();
        if(discard)return;
        if(data.inventory.issued||data.locations.issued){
            auto token=airfiles::nonce();
            if(token.empty())return reply(currentOp,{{"error","expired"}});
            data.result["token"]=token;
            if(data.inventory.issued){inventory=std::move(data.inventory);inventoryKey=token;}
            else{locations=std::move(data.locations);locationsKey=token;}
        }
        reply(currentOp,std::move(data.result));
    }catch(...){
        progress.reset();
        if(!discard)reply(currentOp,{{"error",currentOp=="remove"||currentOp=="compress"||currentOp=="expand"?"unknownResult":"denied"}});
    }
}
HRESULT choose(HWND owner,wstring& path){
    ComPtr<IFileOpenDialog> dialog;
    auto hr=CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog));
    if(FAILED(hr))return hr;
    DWORD flags{};
    if(FAILED(hr=dialog->GetOptions(&flags))||
       FAILED(hr=dialog->SetOptions(flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_NOCHANGEDIR|
           FOS_DONTADDTORECENT|FOS_PATHMUSTEXIST|FOS_NODEREFERENCELINKS)))return hr;
    dialog->SetTitle(tr(L"Choose a local folder to inspect",L"Выберите локальную папку для анализа"));
    if(FAILED(hr=dialog->Show(owner)))return hr;
    ComPtr<IShellItem> item;
    if(FAILED(hr=dialog->GetResult(&item)))return hr;
    PWSTR dir{};
    if(FAILED(hr=item->GetDisplayName(SIGDN_FILESYSPATH,&dir)))return hr;
    if(dir){path=dir;CoTaskMemFree(dir);}
    return path.empty()?E_FAIL:S_OK;
}
void locate(const J& j){
    wstring path;std::vector<airfiles::File> directoryLocks;
    const auto token=j.value("token","");
    bool cleanup=!token.empty()&&token==inventoryKey;
    if(!j.at("id").is_number_integer()||j.at("id")<1||j.at("id")>32000||
        !(cleanup?inventory.live(GetTickCount64()):!token.empty()&&token==locationsKey&&locations.live(GetTickCount64())))
        return reply("locate",{{"error","expired"}});
    const auto id=j.at("id").get<int>();
    if(!(cleanup?airfiles::locate(inventory,id,path,directoryLocks):locations.validate(id,path,directoryLocks)))
        return reply("locate",{{"error","changed"}});
    // Select the item in Explorer. Never invoke a file or its default handler.
    auto pidl=ILCreateFromPathW(path.c_str());
    if(!pidl)return reply("locate",{{"error","denied"}});
    auto hr=SHOpenFolderAndSelectItems(pidl,0,nullptr,0);
    ILFree(pidl);
    if(FAILED(hr))reply("locate",{{"error","denied"}});
}
void handle(const J& j,HWND owner){
    string op;
    try{
        op=j.at("op").get<string>();
        if(op=="cancel"){if(progress)progress->cancel=true;return;}
        if(op=="locate")return locate(j);
        if(worker.valid()||picking)return reply(op,{{"error","busy"}});
        wstring dir,dumps;
        unsigned flags=airfiles::Basic;
        airfiles::Review reviewed;
        airfiles::Stamp previous;
        Inventory approved;
        if(op=="prepare"||op=="remove"||op=="compress"||op=="expand"){
            if(inventoryKey.empty()||j.at("token")!=inventoryKey)return reply(op,{{"error","expired"}});
            if(IsUserAnAdmin())return reply(op,{{"error","elevated"}});
            if(op=="prepare")return reply(op,confirmation.prepare(inventory,j.at("ids"),j.value("mode","delete")));
            if(!confirmation.take(inventory,j.at("ids"),j.value("proof",""),reviewed,op=="remove"?"delete":op))
                return reply(op,{{"error","expired"}});
            inventoryKey.clear();
            approved=std::move(inventory);inventory={};
        }else if(op=="scan"){
            inventoryKey.clear();inventory={};confirmation={};
            if(j.contains("groups")&&!(flags=airfiles::groups(j.at("groups"))))return reply(op,{{"error","unsupported"}});
            dir=airfiles::tempRoot();
            if(dir.empty())return reply(op,{{"error","denied"}});
            if(flags&airfiles::Crash)dumps=airfiles::join(dir.substr(0,dir.find_last_of(L'\\')),L"CrashDumps");
        }else if(op=="compare"){
            if(locationsKey.empty()||j.at("token")!=locationsKey||!locations.live(GetTickCount64()))
                return reply(op,{{"error","expired"}});
            dir=locations.root;previous=locations.rootIdentity;
        }else if(op=="folder"){
            locationsKey.clear();locations={};
            picking=true;
            auto id=primary.incarnation;
            auto hr=choose(owner,dir);
            picking=false;
            if(primary.incarnation!=id)return;
            if(hr==HRESULT_FROM_WIN32(ERROR_CANCELLED))return reply(op,{{"cancelled",true}});
            if(FAILED(hr))return reply(op,{{"error","denied"}});
        }else if(op=="apps"){
            locationsKey.clear();locations={};
        }else return reply(op,{{"error","unsupported"}});
        progress=std::make_unique<Progress>();discard=false;currentOp=op;nextSignal=0;
        worker=std::async(std::launch::async,[op,p=progress.get(),previous,dir=std::move(dir),dumps=std::move(dumps),flags,
                        files=std::move(approved),reviewed=std::move(reviewed)]{
            Outcome data;
            if(op=="scan")data.result=airfiles::scanTemp(dir,data.inventory,*p,flags,dumps);
            else if(op=="remove"||op=="compress"||op=="expand")data.result=airfiles::applySelection(files,reviewed,*p);
            else if(op=="folder"||op=="compare")data.result=airfiles::analyze(dir,data.locations,*p,op=="compare"?&previous:nullptr);
            else if(op=="apps")data.result=airfiles::applications(*p);
            p->finish(data.result);
            return data;
        });
    }catch(...){
        picking=false;
        if(!worker.valid())progress.reset();
        reply(op,{{"error","denied"}});
    }
}
} // namespace housekeeping
