// Included inside connections::setup. Local, reversible rebinding of a saved
// control. Neither the dashboard nor MCP supplies replacement selectors.
struct Repairs {
    string connection,batch;
    J before,refs,undoRecord,undoAfter;
    ua::Audit displayed;
    std::set<string> requested;
    ULONGLONG until{};
    bool undoable()const{return undoRecord.is_object()&&before==undoAfter;}
    bool desktop()const{return before.at("kind")=="desktop";}
    wstring destination()const{
        if(desktop())return wide(before.at("path"));
        pulse::http::Endpoint endpoint;
        require(pulse::http::parse(wide(before.at("url")),endpoint));
        return endpoint.origin();
    }
    void verify(const J& stored)const{
        require(idOK(connection)&&stored.contains(connection)&&stored.at(connection)==before);
        require(interactiveKind(before.at("kind"))&&validRecord(before)&&before.at("enabled")==true);
    }
    void load(const J& j){
        auto id=j.at("id").get<string>();
        auto data=records();
        const auto& target=data.at(id);
        require(idOK(id)&&interactiveKind(target.at("kind"))&&validRecord(target)&&target.at("enabled")==true);
        auto actions=j.at("actions");
        require(validActions({{"actions",actions}}));
        bool links=false;
        for(auto& ref:actions)if(control(target,ref).at("op")=="navigate")links=true;
        const bool app=target.at("kind")=="desktop";
        Repairs next;
        next.connection=id;next.before=target;next.refs=actions;
        wstring text=tr(L"Check saved controls?",L"Проверить привязки шагов?");
        text+=L"\n\n"+wide(target.at("label"))+L"\n"+next.destination()+L"\n\n";
        text+=app?tr(L"Inspect the matching open window. No typing or tab changes.",L"Проверим открытое окно приложения без ввода текста и смены вкладок."):
            tr(L"Open the saved page in a temporary private browser. No clicks, form input or sign-in.",L"Откроем сохранённую страницу в приватном браузере. Без нажатий, ввода данных и авторизации.");
        if(links)text+=tr(L"\nThis includes following the saved section links on the same site.",L"\nПроверка включает переходы по сохранённым ссылкам в пределах сайта.");
        text+=tr(L"\nNothing is changed until you review a replacement.",L"\nПривязки останутся прежними до вашего подтверждения.");
        require(approve(text));
        if(connection==id&&undoAfter==target){next.undoRecord=undoRecord;next.undoAfter=undoAfter;}
        *this=std::move(next);
    }
    ua::Request request()const{
        ua::Request run;
        run.target=wide(before.at(desktop()?"path":"url"));run.ru=russian;
        if(desktop())run.windowClass=wide(before.at("windowClass"));
        for(auto& ref:refs){
            auto& item=control(before,ref);
            auto step=localAction(item);
            step.input.clear();
            if(step.match.empty())step.repairHint=item.at("label");
            run.actions.push_back(std::move(step));
        }
        return run;
    }
    // A selector manually entered in an older version may contain account
    // details. Return only simple identifiers, never arbitrary selectors.
    static string visibleId(const string& raw){
        auto id=raw;
        auto at=id.find("=\"");
        if(at!=string::npos&&id.ends_with("\"]"))id=id.substr(at+2,id.size()-at-4);
        if(id.starts_with("#"))id.erase(0,1);
        if(id.empty()||id.size()>56||id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-.0123456789 ")!=string::npos)return {};
        int digits=0;
        for(char& c:id)if(c>='0'&&c<='9'&&++digits>5)return {};
        return id;
    }
    J show(ua::Audit result){
        verify(records());
        require(result.code=="ok"&&result.steps.size()==refs.size());
        displayed=std::move(result);batch=newId();until=GetTickCount64()+120000;
        J entries=J::array();
        for(size_t n=0;n<refs.size();++n){
            auto& item=control(before,refs.at(n));
            const auto& found=displayed.steps[n];
            J out={{"id",item.at("id")},{"action",item.at("op")},{"label",item.at("label")},{"status",found.status}};
            if(found.status=="suggest"){
                out["old"]=visibleId(item.at("selector"));out["now"]=visibleId(found.selector);
                out["caption"]=found.caption;
                out["shared"]=before.at("agent")==true&&agentControl(item);
            }
            entries.push_back(std::move(out));
        }
        return {{"op","audit"},{"code","ok"},{"batch",batch},{"entries",entries},{"undo",undoable()}};
    }
    void choose(const J& j){
        require(!batch.empty()&&j.at("batch")==batch&&GetTickCount64()<until);
        verify(records());
        auto& selection=j.at("selected");
        require(selection.is_array()&&!selection.empty()&&selection.size()<=refs.size());
        std::set<string> ids;
        wstring text=tr(L"Recheck and replace these bindings?",L"Проверить ещё раз и заменить привязки?");
        text+=L"\n\n"+wide(before.at("label"))+L"\n"+destination()+L"\n";
        bool shared=false;
        for(auto& ref:selection){
            require(ref.is_string()&&ids.insert(ref.get<string>()).second);
            auto it=std::find(refs.begin(),refs.end(),ref);
            require(it!=refs.end());
            auto& found=displayed.steps[static_cast<size_t>(it-refs.begin())];
            require(found.status=="suggest"&&!found.caption.empty());
            auto& item=control(before,ref);
            text+=L"\n"+wide(item.at("label"))+L" → "+wide(found.caption);
            shared|=before.at("agent")==true&&agentControl(item);
        }
        text+=tr(L"\n\nAll workflows using these actions will use the new bindings. The original inputs and timing are preserved. No steps will run.",
            L"\n\nПривязки изменятся во всех сценариях с этими действиями. Ввод и время сохранятся. Шаги не запускаются.");
        if(shared)text+=tr(L"\nAgent access to the changed actions will be turned off.",L"\nДоступ агентов к исправленным действиям будет отключён.");
        require(approve(text));
        requested=std::move(ids);
    }
    J replace(const ua::Audit& latest){
        auto data=records();verify(data);
        require(!requested.empty()&&GetTickCount64()<until&&latest.code=="ok"&&latest.steps.size()==refs.size());
        if(desktop())require(latest.window.window==displayed.window.window&&latest.window.pid==displayed.window.pid&&
             latest.window.path==displayed.window.path&&latest.window.windowClass==displayed.window.windowClass);
        J revisedRecord=before;
        for(auto& item:revisedRecord.at("controls")){
            if(!requested.contains(item.at("id").get<string>()))continue;
            std::optional<ua::Finding> candidateBinding;
            for(size_t i=0;i<refs.size();++i)if(refs.at(i)==item.at("id")){
                const auto& hit=latest.steps[i];
                require(hit==displayed.steps[i]&&hit.status=="suggest"&&!hit.caption.empty()&&!hit.selector.empty());
                require(!candidateBinding||*candidateBinding==hit);candidateBinding=hit;
            }
            require(candidateBinding.has_value());
            item["selector"]=candidateBinding->selector;item["match"]=candidateBinding->caption;item["repaired"]=true;
            if(revisedRecord.at("agent")==true){item["agentHidden"]=true;item.erase("tag");}
        }
        require(revisedRecord!=before&&validRecord(revisedRecord));
        data[connection]=revisedRecord;
        require(vault::put(dbKey,data));
        undoRecord=before;undoAfter=revisedRecord;before=revisedRecord;
        batch=newId();requested.clear();displayed={};
        recordEvent(L"Airkeep",tr(L"Saved action bindings repaired",L"Привязки действий восстановлены"));
        return {{"op","repair"},{"code","saved"},{"batch",batch},{"undo",true}};
    }
    J undo(const J& j){
        require(undoable()&&!batch.empty()&&j.at("batch")==batch);
        auto data=records();verify(data);
        require(approve(wstring(tr(L"Restore the previous bindings and access settings?",L"Вернуть прежние привязки и настройки доступа?"))+
            L"\n\n"+wide(before.at("label"))+L"\n"+destination()));
        data[connection]=undoRecord;
        require(validRecord(undoRecord)&&vault::put(dbKey,data));
        *this=Repairs{};
        recordEvent(L"Airkeep",tr(L"Binding repair undone",L"Восстановление привязок отменено"));
        return {{"op","undoRepair"},{"code","restored"}};
    }
};
