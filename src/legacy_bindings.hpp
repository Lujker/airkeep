// Compatibility for imported Environment.v1 values. The data used by the legacy
// scheduler is left intact on read. A suspended trigger has no executable field.
// Each mutation is a narrow edit against the current snapshot, not an import.
inline J bindingChange(const J& previousConfig,const string& field,int index,bool resume){
    J next=previousConfig;
    if(field=="trigger"){
        require(index>0&&size_t(index)<next.at("profiles").size());
        auto& row=next.at("profiles").at(index);
        if(resume){
            require(row.at("trigger")==""&&row.at("value")==""&&row.contains("airkeepPaused"));
            const auto saved=row.at("airkeepPaused");
            require(saved.at("name")==row.at("name")&&(saved.at("trigger")=="clock"||saved.at("trigger")=="app"));
            row["trigger"]=saved.at("trigger");row["value"]=saved.at("value");
            row.erase("airkeepPaused");
        }else{
            require(row.at("trigger")!=""&&!row.contains("airkeepPaused"));
            row["airkeepPaused"]={{"name",row.at("name")},{"trigger",row.at("trigger")},{"value",row.at("value")}};
            row["trigger"]="";row["value"]="";
        }
    }else if(field=="active"){
        require(index>0&&size_t(index)<next.at("profiles").size());
        if(resume){
            const auto& saved=next.at("airkeepActive");
            require(next.at("active")==0&&saved.at("index")==index&&next.at("profiles").at(index).at("name")==saved.at("name"));
            next["active"]=index;next.erase("airkeepActive");
        }else{
            require(next.at("active")==index);
            next["airkeepActive"]={{"index",index},{"name",next.at("profiles").at(index).at("name")}};
            next["active"]=0;
        }
    }else{
        require(index==0&&(field=="hotkeys"||field=="autoEco"));
        const string backup="airkeep_"+field;
        if(resume){
            require(next.at(field)==false&&next.at(backup)==true);
            next[field]=true;next.erase(backup);
        }else{
            require(next.at(field)==true&&!next.contains(backup));
            next[field]=false;next[backup]=true;
        }
    }
    require(valid(next));
    return next;
}
inline J importedIds(const J& cfg){
    auto pristine=defaults();
    J ids=J::array();
    const auto& all=cfg.at("profiles");
    for(size_t i=1;i<all.size();++i){
        if(i>=pristine.at("profiles").size()||all.at(i)!=pristine.at("profiles").at(i)||
           cfg.at("active")==i||(cfg.contains("airkeepActive")&&cfg.at("airkeepActive").is_object()&&
              cfg.at("airkeepActive").contains("index")&&cfg.at("airkeepActive").at("index")==i)||
           ((cfg.at("autoEco")==true||cfg.contains("airkeep_autoEco"))&&i==4))ids.push_back(i);
    }
    return ids;
}
