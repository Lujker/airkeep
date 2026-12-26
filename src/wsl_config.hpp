// Capability comes from the WSL executable, never from the renderer.
bool canReclaim(const string& version){
    try{return updates::version(version)>=updates::version("2.0.0");}catch(...){return false;}
}
string installedVersion(){
    auto lines=capture(systemFile(L"wsl.exe"),L"wsl.exe --version",true,false,8000);
    return lines&&!lines->empty()?firstRun::triplet(utf(lines->front())):string{};
}
J hostSettings(const J& request,fs::path file,const string& version={}){
    require(center::localPath(file.wstring()));
    bool exists=fs::exists(file);
    require(!exists||(fs::is_regular_file(file)&&fs::file_size(file)<65536));
    auto hash=exists?center::hashFile(file):L"new";
    require(!exists||center::checksum(hash));
    auto bytes=[](const fs::path& path){
        std::ifstream in(path,std::ios::binary);
        require(in.good());
        string data((std::istreambuf_iterator<char>(in)),{});
        require(!in.bad()&&data.size()<65536&&data.find('\0')==string::npos);return data;
    };
    string raw=exists?bytes(file):string{};
    auto nl=raw.find("\r\n")!=string::npos?"\r\n":"\n";
    std::vector<string> lines;
    std::map<string,size_t> positions,ends;
    const std::set<string> allowed={"memory","processors","swap","localhostforwarding","automemoryreclaim"};
    J values=J::object();
    auto trim=[](string t){
        if(t.starts_with("\xef\xbb\xbf"))t.erase(0,3);
        auto first=t.find_first_not_of(" \t\r\n");
        if(first==string::npos)return string{};
        t=t.substr(first,t.find_last_not_of(" \t\r\n")-first+1);
        for(auto& c:t)if(c>='A'&&c<='Z')c+=32;
        return t;
    };
    auto sectionOf=[](const string& id){return id=="automemoryreclaim"?"[experimental]":"[wsl2]";};
    string section;
    for(size_t p=0;p<raw.size();){
        auto end=raw.find('\n',p);if(end==string::npos)end=raw.size();else ++end;
        lines.push_back(raw.substr(p,end-p));p=end;
        auto t=trim(lines.back());
        if(t.starts_with("[")){
            section=trim(t.substr(0,t.find_first_of("#;")));
            if(section=="[wsl2]"||section=="[experimental]")require(!ends.contains(section));
        }
        if(section!="[wsl2]"&&section!="[experimental]")continue;
        ends[section]=lines.size();
        auto eq=t.find('=');if(eq==string::npos)continue;
        auto field=trim(t.substr(0,eq));if(!allowed.contains(field)||section!=sectionOf(field))continue;
        require(!positions.contains(field));positions[field]=lines.size()-1;
        auto val=t.substr(eq+1);
        values[field]=trim(val.substr(0,val.find_first_of("#;")));
    }
    if(!request.contains("field"))return {{"revision",utf(hash)},{"values",values},{"wslVersion",version},{"reclaim",canReclaim(version)}};
    require(utf(hash)==request.at("revision").get<string>());
    string keyName=request.at("field"),valueText=request.at("value"),next;
    const bool restoring=keyName=="restore";
    if(restoring){
        require(exists);
        if(valueText!="new"){
            auto old=wide(valueText);require(center::checksum(old));
            auto prev=file.wstring()+L".pulse-"+old.substr(0,12)+L".bak";
            require(center::localPath(prev)&&fs::is_regular_file(prev)&&fs::file_size(prev)<65536);
            Handle guard(CreateFileW(prev.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr));
            require(guard.value!=INVALID_HANDLE_VALUE&&center::hashFile(prev)==old);next=bytes(prev);
        }
    }else{
        require(allowed.contains(keyName));
        if(valueText!="default"){
            if(keyName=="automemoryreclaim")require(canReclaim(version)&&(valueText=="dropCache"||valueText=="gradual"||valueText=="disabled"));
            else if(keyName=="localhostforwarding")require(valueText=="true"||valueText=="false");
            else{
                string digits=valueText;
                if(keyName!="processors"){
                    require(digits.ends_with("GB")||digits.ends_with("MB"));
                    digits.resize(digits.size()-2);
                }
                require(!digits.empty()&&digits.size()<=6&&digits.find_first_not_of("0123456789")==string::npos);
                int n=std::stoi(digits);
                if(keyName=="processors")require(n>=1&&DWORD(n)<=GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
                else require((keyName=="swap"||n>0)&&n<=(valueText.ends_with("GB")?512:524288));
            }
        }
        auto entry=valueText=="default"?string{}:(keyName=="localhostforwarding"?"localhostForwarding":keyName=="automemoryreclaim"?"autoMemoryReclaim":keyName)+"="+valueText+nl;
        if(positions.contains(keyName)){
            auto& line=lines[positions.at(keyName)];
            auto comment=line.find_first_of("#;");
            if(comment!=string::npos)entry=line.substr(comment)+(line.ends_with("\n")?"":nl)+entry;
            line=entry;
        }else if(!entry.empty()){
            if(!lines.empty()&&!lines.back().ends_with("\n"))lines.back()+=nl;
            string dest=sectionOf(keyName);
            if(!ends.contains(dest)){lines.push_back(dest+nl);ends[dest]=lines.size();}
            lines.insert(lines.begin()+ends.at(dest),entry);
        }
        for(auto& part:lines)next+=part;
        if(raw==next)return hostSettings(J::object(),file,version);
    }
    require(next.size()<65536);
    auto tmp=file.wstring()+L".pulse-new";
    auto backup=file.wstring()+L".pulse-"+hash.substr(0,12)+L".bak";
    require(center::localPath(tmp)&&center::localPath(backup));
    if(exists){
        require(center::hashFile(file)==hash);
        if(!fs::exists(backup))require(CopyFileW(file.c_str(),backup.c_str(),TRUE));
        require(fs::is_regular_file(backup)&&fs::file_size(backup)<65536&&center::hashFile(backup)==hash);
    }
    if(restoring&&valueText=="new"){
        require(center::hashFile(file)==hash&&DeleteFileW(file.c_str()));
    }else{
        Handle out(CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        require(out.value!=INVALID_HANDLE_VALUE);
        DWORD wrote{};bool ok=WriteFile(out.value,next.data(),DWORD(next.size()),&wrote,nullptr)&&wrote==next.size()&&FlushFileBuffers(out.value);
        out.reset();
        if(ok&&exists)ok=center::hashFile(file)==hash&&ReplaceFileW(file.c_str(),tmp.c_str(),nullptr,0,nullptr,nullptr);
        else if(ok)ok=MoveFileW(tmp.c_str(),file.c_str())!=0;
        if(!ok)DeleteFileW(tmp.c_str());
        require(ok);
    }
    auto state=hostSettings(J::object(),file,version);
    if(!restoring)state["undo"]={{"after",state.at("revision")},{"before",utf(hash)},{"key",keyName},{"old",values.value(keyName,"default")}};
    return state;
}
