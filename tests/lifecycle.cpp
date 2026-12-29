// File I/O, digest, failure handling and the center's state machine are real.
// Only the transport and guest inventory are replaced. No WSL registrations.
void archiveLifecycle(){
    namespace c=desk::center;
    namespace fs=std::filesystem;
    using dashboard::J;using dashboard::utf;using dashboard::wide;
    c::Scratch root;
    std::map<std::wstring,fs::path> systems;
    const auto a=root.dir/L"one",b=root.dir/L"two",d=root.dir/L"three",archive=root.dir/L"snapshot.tar",image=root.dir/L"image.wsl";
    const auto member=root.dir/L"member.txt";
    std::ofstream(member,std::ios::binary)<<std::string(8192,'X');
    assert(c::execute(pulse::systemFile(L"tar.exe"),L"tar.exe -cf "+c::quotedArg(image.wstring())+
                      L" -C "+c::quotedArg(root.dir.wstring())+L" member.txt"));
    assert(fs::remove(member));
    const auto archiveSize=fs::file_size(image);
    assert(archiveSize>8192);
    const auto digest=utf(c::hashFile(image));
    // Verify each stage against the same on-disk archive. Canceled reads,
    // including cancellation on the final block, must return no partial digest.
    {
        c::progress.begin();c::progress.set("download");
        c::progress.sample(8192,8192);
        assert(c::verifyFile(image,archiveSize)==wide(digest));
        auto end=c::progress.snapshot();
        assert(end.at("stage")=="verify"&&end.at("percent")==100&&end.at("total")==archiveSize&&end.at("bytes")==archiveSize);
        assert(c::verifyFile(image,archiveSize+1).empty());
        assert(c::verifyFile(image,archiveSize-1).empty());
        assert(c::hashFileReading(image,[](ULONGLONG){return false;}).empty());
        assert(c::progress.cancel(end.at("transfer").get<ULONGLONG>()));
        assert(c::verifyFile(image,archiveSize).empty());
        assert(c::verifyFile(image,archiveSize,true)==wide(digest));
        assert(!c::progress.seal());
        c::progress.begin(false);
        assert(!c::progress.snapshot().at("cancelable").get<bool>());
        c::progress.set("");
    }
    const std::string url="https://example.invalid/fixture.wsl";
    bool down=false,unreadable=false,postRegistration=false;
    int requests=0;
    c::Lab labBackend;
    labBackend.inventory=[&](bool running)->pulse::Output{
        if(unreadable)return {};
        std::vector<std::wstring> found;
        if(!running)for(auto& [name,path]:systems)found.push_back(name);
        return found;
    };
    labBackend.locate=[&](const std::wstring& name)->J{
        if(!systems.contains(name))return J::object();
        return {{"identity","lab-"+utf(name)},{"location",utf(systems.at(name).wstring())}};
    };
    labBackend.fetch=[&](const fs::path& file,const std::wstring& address,bool isImage)->std::string{
        if(down)return "network";
        if(!isImage){std::ofstream(file)<<"bad manifest";return "";}
        assert(address==wide(url));fs::copy_file(image,file);return "";
    };
    labBackend.command=[&](const std::wstring& line)->bool{
        ++requests;
        int n=0;
        auto raw=CommandLineToArgvW((L"wsl.exe "+line).c_str(),&n);
        assert(raw&&n>1);
        std::vector<std::wstring> v(raw,raw+n);LocalFree(raw);
        if(v[1]==L"--install"){
            assert(n==9&&v[2]==L"--from-file"&&v[4]==L"--name"&&v[5]==L"PulseLabA"&&v[6]==L"--no-launch"&&v[7]==L"--location"&&v[8]==a);
            assert(c::hashFile(v[3])==wide(digest));
            systems.emplace(v[5],a);
        }else if(v[1]==L"--export"){
            assert(n==4&&v[2]==L"PulseLabA"&&v[3]==archive);
            fs::copy_file(image,archive);
        }else if(v[1]==L"--import"){
            assert(n==7&&v[4]==archive&&v[5]==L"--version"&&v[6]==L"2");
            assert((v[2]==L"PulseLabB"&&v[3]==b)||(v[2]==L"PulseLabC"&&v[3]==d));
            std::ofstream writer(archive,std::ios::app);assert(!writer.good());
            systems.emplace(v[2],v[3]);
        }else assert(false&&"unexpected guest command");
        if(postRegistration)unreadable=true;
        return true;
    };
    assert(!c::lab);c::lab=&labBackend;
    auto execute=[](const J& input){c::progress.begin();auto r=c::perform(input);c::progress.set("");return r;};
    J install={{"op","download"},{"name","PulseLabA"},{"path",utf(a.wstring())},{"url",url},{"sha",digest}};
    auto invalid=install;invalid["sha"]=std::string(64,'0');
    assert(execute(invalid).at("issue")=="digest");
    down=true;assert(execute(install).at("issue")=="network");down=false;
    invalid=install;invalid["op"]="install";invalid["id"]="Example";
    assert(execute(invalid).at("issue")=="catalog"&&requests==0);
    assert(execute(install).at("ok")==true&&systems.size()==1);
    assert(execute(install).at("issue")=="taken"&&requests==1);
    J clone={{"op","clone"},{"machine","PulseLabA"},{"identity","lab-PulseLabA"},{"name","PulseLabB"},
             {"path",utf(b.wstring())},{"backup",utf(archive.wstring())}};
    auto result=execute(clone);
    assert(result.at("ok")==true&&result.at("sha")==digest&&systems.size()==2);
    J restore={{"op","import"},{"file",utf(archive.wstring())},{"expectedHash",digest},{"name","PulseLabC"},{"path",utf(d.wstring())}};
    std::ofstream(archive,std::ios::app)<<"tampered";
    assert(execute(restore).at("issue")=="digest"&&systems.size()==2&&requests==3);
    fs::copy_file(image,archive,fs::copy_options::overwrite_existing);
    assert(execute(restore).at("ok")==true&&systems.size()==3&&requests==4);
    restore["name"]="pulselabc";assert(execute(restore).at("issue")=="taken");
    // Continue with the same three fictitious guests. Disk effects below
    // are in-memory records. Only the files in this unique scratch directory
    // are written. No distribution or virtual disk is actually touched.
    assert(fs::remove(archive));
    auto diskRequest=[&](std::string op){
        return J{{"op",op},{"machine","PulseLabA"},{"identity","lab-PulseLabA"},{"backup",utf(archive.wstring())}};
    };
    bool cancel=false,changed=false,replaced=false,partial=false,brokenHeader=false;
    bool keepIdentity=false,started=false,postStart=false,ignoreMove=false;
    int exports=0,unregisters=0,management=0;
    int allocation=750;
    const auto moved=root.dir/L"moved safely";
    labBackend.inventory=[&](bool running)->pulse::Output{
        if(unreadable)return {};
        std::vector<std::wstring> found;
        if(!running)for(auto& [guestId,location]:systems)found.push_back(guestId);
        if(running&&started)found.push_back(L"PULSELABA");
        return found;
    };
    labBackend.locate=[&](const std::wstring& name)->J{
        if(!systems.contains(name))return J::object();
        return {{"identity",replaced?"replaced":"lab-"+utf(name)},{"location",utf(systems.at(name).wstring())},{"vhdMB",allocation}};
    };
    labBackend.command=[&](const std::wstring& args)->bool{
        int argc=0;
        auto raw=CommandLineToArgvW((L"wsl.exe "+args).c_str(),&argc);
        assert(raw&&argc>=3);
        std::vector<std::wstring> row(raw,raw+argc);LocalFree(raw);
        assert(row[2]==L"PulseLabA");
        const auto token=c::progress.snapshot().at("transfer").get<ULONGLONG>();
        if(row[1]==L"--export"){
            assert(argc==4&&row[3]==archive);
            ++exports;
            if(partial)std::ofstream(archive)<<"incomplete";
            else fs::copy_file(image,archive);
            if(brokenHeader){
                // Same size and a plausible end marker. This fails the OS
                // archive reader, even though a SHA-256 can still be computed.
                std::fstream invalidTar(archive,std::ios::binary|std::ios::in|std::ios::out);
                invalidTar.seekp(149);invalidTar.put('!');
            }
            if(cancel)assert(c::progress.cancel(token));
            if(changed)replaced=true;
            if(postStart)started=true;
            return true;
        }
        if(fs::exists(archive))assert(!c::progress.cancel(token));
        if(row[1]==L"--manage"){
            ++management;
            assert(fs::exists(archive)&&c::hashFile(archive)==wide(digest));
            std::ofstream writer(archive,std::ios::app);assert(!writer.good());
            if(row[3]==L"--compact"){assert(argc==4);allocation=590;}
            else{
                assert(argc==5&&row[3]==L"--move"&&row[4]==moved);
                if(!ignoreMove)systems.at(row[2])=moved;
            }
            return true;
        }
        assert(row[1]==L"--unregister"&&argc==3);
        if(fs::exists(archive)){
            std::ofstream writer(archive,std::ios::app);assert(!writer.good());
        }
        ++unregisters;
        if(!keepIdentity)systems.erase(row[2]);
        return true;
    };
    // Guest identity matching must include nested steps, not substrings in a
    // Windows program argument or another distribution with a common prefix.
    auto references=J::parse(R"([{"machine":"","graph":[{"parts":[{"graph":[{"machine":"PulseLabA"}]}]}]}])");
    assert(c::refersToGuest(references,L"pulselaba")&&!c::refersToGuest(references,L"PulseLab"));
    assert(!c::refersToGuest(J{{"args","PulseLabA"},{"machine","PulseLabA2"}},L"PulseLabA"));
    auto shrink=diskRequest("compact");
    assert(c::beforeDiskChange(shrink));
    partial=true;
    assert(execute(shrink).at("issue")=="backupFailed"&&management==0);
    partial=false;
    assert(execute(shrink).at("issue")=="backupPath"&&exports==1);
    assert(fs::remove(archive));
    brokenHeader=true;
    assert(execute(shrink).at("issue")=="backupFailed"&&management==0&&fs::file_size(archive)==archiveSize);
    assert(fs::remove(archive));
    brokenHeader=false;
    cancel=true;
    for(const char* opName:{"compact","delete","move","clone"}){
        auto request=diskRequest(opName);
        if(request.at("op")=="clone"||request.at("op")=="move")request["path"]=utf(moved.wstring());
        if(request.at("op")=="clone")request["name"]="FreshCopy";
        if(request.at("op")=="delete")request["match"]="PulseLabA";
        assert(c::beforeDiskChange(request));
        auto res=execute(request);
        assert(res.at("issue")=="cancelled"&&!res.at("ok").get<bool>()&&res.at("sha")==digest&&
               res.at("backupBytes")==archiveSize&&fs::exists(archive)&&management==0&&!unregisters);
        assert(fs::remove(archive));
    }
    cancel=false;
    changed=true;
    assert(execute(shrink).at("issue")=="changed"&&management==0&&fs::remove(archive));
    changed=replaced=false;
    postStart=true;
    assert(execute(shrink).at("issue")=="changed"&&management==0&&fs::remove(archive));
    postStart=started=false;
    auto effect=execute(shrink);
    assert(effect.at("ok")==true&&effect.at("vhdBeforeMB")==750&&effect.at("vhdAfterMB")==590&&management==1);
    assert(fs::remove(archive));
    auto move=diskRequest("move");move["path"]=utf(moved.wstring());
    ignoreMove=true;
    assert(execute(move).at("issue")=="unverified"&&systems.at(L"PulseLabA")==a&&fs::remove(archive));
    ignoreMove=false;
    auto relocated=execute(move);
    assert(relocated.at("ok")==true&&relocated.at("destination")==move["path"]&&systems.at(L"PulseLabA")==moved);
    assert(fs::remove(archive));
    auto erase=diskRequest("delete");erase["match"]="PulseLabA";
    keepIdentity=true;
    assert(execute(erase).at("issue")=="unverified"&&systems.size()==3&&fs::remove(archive));
    keepIdentity=false;
    assert(execute(erase).at("ok")==true&&unregisters==2&&systems.size()==2);
    assert(fs::remove(archive));
    systems.emplace(L"PulseLabA",a);erase["backup"]="";erase["withoutBackup"]=true;
    assert(!c::beforeDiskChange(erase)&&c::deleteWithoutBackup(erase));
    const auto exported=exports;
    assert(execute(erase).at("ok")==true&&unregisters==3&&systems.size()==2&&exports==exported);
    assert(!fs::exists(archive));
    std::cout<<"Simulated WSL: four pre-change cancellations, backup verification, replacement, restart, compact delta, move readback and both removal paths passed.\n";
    systems.clear();
    labBackend.command=[&](const std::wstring& args){assert(args.starts_with(L"--install "));unreadable=true;return true;};
    assert(execute(install).at("issue")=="unverified");
    c::lab=nullptr;
    std::cout<<"Simulated WSL transport: download, checksum, clone, corrupt archive, new-name restore, duplicates, unknown inventory and archive lock passed.\n";
}
