// File I/O, digest, failure handling and the center's state machine are real.
// Only the transport and guest inventory are replaced. No WSL registrations.
void archiveLifecycle(){
    namespace c=desk::center;
    namespace fs=std::filesystem;
    using dashboard::J;using dashboard::utf;using dashboard::wide;
    c::Scratch root;
    std::map<std::wstring,fs::path> systems;
    const auto a=root.dir/L"one",b=root.dir/L"two",d=root.dir/L"three",archive=root.dir/L"snapshot.tar",image=root.dir/L"image.wsl";
    std::ofstream(image,std::ios::binary)<<std::string(8192,'X');
    const auto digest=utf(c::hashFile(image));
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
    systems.clear();postRegistration=true;
    assert(execute(install).at("issue")=="unverified");
    c::lab=nullptr;
    assert(fs::remove(archive));
    std::cout<<"Simulated WSL transport: download, checksum, clone, corrupt archive, new-name restore, duplicates, unknown inventory and archive lock passed.\n";
}
