// The last rollback includes machine plans. Older versions only restore board
// layout, workflows and queue. Return structural differences, never vault data.
J editionList(const J& backup){
    J result=J::array();
    if(!backup.is_object()||!backup.contains("token"))return result;
    auto add=[&](const J& item){
        if(!item.contains("rules")||!item.contains("steps")||!item.contains("layout")||!item.contains("token"))return;
        if(!result.empty()&&result.back().at("rules")==item.at("rules")&&result.back().at("steps")==item.at("steps"))return;
        result.push_back({{"token",item.at("token")},{"rules",item.at("rules")},{"steps",item.at("steps")},
                          {"layout",item.at("layout")},{"date",item.value("date","")}});
    };
    add(backup);
    if(backup.contains("editions")&&backup.at("editions").is_array())
        for(auto& old:backup.at("editions"))if(result.size()<6)add(old);
    return result;
}
void retainEditions(J& undo,const J& lastBackup){
    SYSTEMTIME t{};GetLocalTime(&t);
    undo["date"]=std::format("{:04}-{:02}-{:02} {:02}:{:02}",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute);
    auto budget=undo.dump().size()+2048;J editions=J::array();
    for(auto& x:editionList(lastBackup)){
        if(editions.size()>=5)break;
        const J& prior=editions.empty()?undo:editions.back();
        if(x.at("rules")==prior.at("rules")&&x.at("steps")==prior.at("steps"))continue;
        budget+=x.dump().size()+1;
        if(budget>=vault::maximum)break;
        editions.push_back(std::move(x));
    }
    if(!editions.empty())undo["editions"]=std::move(editions);
}
J diff(const J& oldRules,const J& newRules){
    J changed=J::array();
    const auto n=std::max(oldRules.size(),newRules.size());
    for(size_t i=0;i<n;++i){
        if(i>=newRules.size()||i>=oldRules.size()){
            changed.push_back({{"n",i+1},{"op",i>=newRules.size()?"remove":"add"}});continue;
        }
        auto& a=oldRules.at(i);auto& b=newRules.at(i);
        if(a==b)continue;
        J fields=J::array();
        for(auto keyName:{"on","t","watch","time","limit","unit","app","name","graph","startAt","gate","delay","kind","machine","args","triggerApp"})
            if(a.value(keyName,J())!=b.value(keyName,J()))fields.push_back(keyName);
        changed.push_back({{"n",i+1},{"op","change"},{"fields",fields}});
    }
    return changed;
}
J comparisons(){
    J result=J::array();auto currentLayout=layout();
    const auto rev=currentLayout.value("token",0ull);
    auto sealed=vault::get(backupKey);
    if(sealed.is_object()&&sealed.value("token",0ull)==rev&&sealed.at("base")==rules&&sealed.at("old")==flow::steps){
        for(const auto& item:editionList(sealed)){
            auto rd=diff(rules,item.at("rules")),qd=diff(flow::steps,item.at("steps"));
            if(rd.empty()&&qd.empty())continue;
            result.push_back({{"revision",item.at("token")},{"date",item.at("date")},{"rules",rd},{"queue",qd}});
        }
    }
    return {{"token",rev},{"rows",result}};
}
J editionRequest(const J& request){
    auto sealed=vault::get(backupKey),activeLayout=layout();
    check(sealed.is_object()&&sealed.at("token")==request.at("token")&&sealed.at("token")==activeLayout.at("token")&&
          sealed.at("base")==rules&&sealed.at("old")==flow::steps);
    for(const auto& item:editionList(sealed))if(item.at("token")==request.at("edition")){
        check(item.at("rules")!=rules||item.at("steps")!=flow::steps);
        return {{"token",sealed.at("token")},{"base",rules},{"old",flow::steps},{"plans",J::array()},
                {"layout",item.at("layout")},{"rules",item.at("rules")},{"steps",item.at("steps")}};
    }
    throw std::runtime_error("unknown version");
}
