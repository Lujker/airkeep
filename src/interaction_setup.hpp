// Included from connections.hpp. The editor owns a single, temporary session.
// The dashboard sees opaque window / UIA references, never process handles.
// Only the local editor starts a grant. MCP may request a scoped section once granted.
namespace setup {
namespace ua=pulse::interactive;

void reply(unsigned token,J value){
    value["token"]=token;
    send({{"guide",std::move(value)}});
}
void reject(const J& j,const string& code){
    if(j.contains("token")&&j.at("token").is_number_integer()){
        J error={{"code",code},{"op",j.value("op","")}};
        if(j.contains("revision")&&j.at("revision").is_number_integer())error["revision"]=j.at("revision");
        reply(j.at("token").get<unsigned>(),std::move(error));
    }
}
J webEvent(const ua::Update& item){
    J result={{"code",item.code}};
    if(item.code=="picked"){
        auto& t=item.target;
        result["target"]={{"match",t.caption},{"kind",t.kind},{"selector",t.selector},{"hint",t.hint},
            {"column",t.column},{"table",t.table},{"stability",t.stability}};
    }else if(item.code=="located"||item.code=="options"){
        result["revision"]=item.revision;
        result["status"]=item.status;
        if(item.code=="options"&&item.status=="ready")result["options"]=item.options;
    }else if(item.code=="checked"){
        result["revision"]=item.revision;
        result["results"]=item.results;
    }
    return result;
}
#include "connection_repair.hpp"
struct ResponseData {
    string code;
    std::vector<ua::App> apps;
    ua::Inventory scan;
    ua::Tape tape;
    ua::Update check;
    ua::Audit audit;
};
struct Session {
    unsigned token=0,reopen=0;
    string op,window;
    std::map<string,ua::App> windows;
    std::map<string,std::pair<string,ua::Action>> selections;
    std::shared_ptr<std::atomic<bool>> halt;
    std::shared_ptr<ua::Recording> tape;
    std::shared_ptr<ua::WebGuide> page;
    std::shared_ptr<dock::Lease> berth;
    std::future<ResponseData> job;
    J last;
    study::Review learning;
    Repairs repairs;
    bool studyWrites=false;
    unsigned studyTicket{},moveSerial{};
    // Each supported window can expose dozens of controls per screen. Bind
    // only the current screen and previously chosen tabs for this study.
    // Leave pre-existing editor selections and imported steps untouched.
    std::set<string> studyRefs;
    void releaseStudyRefs(const J& retained=nullptr,bool transfer=false){
        std::set<string> keptRefs;
        if(retained.is_array())for(auto& part:retained)
            if(part.contains("ref"))keptRefs.insert(part.at("ref").get<string>());
        for(auto it=studyRefs.begin();it!=studyRefs.end();){
            if(keptRefs.contains(*it)&&!transfer){++it;continue;}
            if(!keptRefs.contains(*it))selections.erase(*it);
            it=studyRefs.erase(it);
        }
    }
    void clearStudy(){
        releaseStudyRefs();
        if(page)page->journey=false;
        if(op=="visit"&&halt)*halt=true;
        studyTicket=0;learning.clear();
    }
    void dismissStudy(const string& why="expired"){
        if(!learning.batch.empty()&&token)reply(token,{{"op","studyUpdate"},{"batch",learning.batch},{"code",why}});
        clearStudy();
    }
    bool currentTarget()const{
        if(learning.kind=="browser")return page&&(learning.moving()||page->epoch==learning.epoch)&&!page->finish&&job.valid()&&halt&&!*halt;
        if(!windows.contains(learning.desktopRef))return false;
        const auto& app=windows.at(learning.desktopRef);
        DWORD pid{};
        wchar_t cls[257]{};
        return IsWindowVisible(app.window)&&!IsIconic(app.window)&&IsWindowEnabled(app.window)&&
            GetWindowThreadProcessId(app.window,&pid)&&pid==app.pid&&
            GetClassNameW(app.window,cls,257)>0&&app.windowClass==cls;
    }
    void visit(const J& message){
        auto consent=learning.authorizeMove();
        auto& dst=message.at("target");
        ua::Action step;
        step.match=message.at("label");
        if(learning.kind=="browser"){
            require(page&&page->journey&&learning.epoch==page->epoch&&dst.at("kind")=="link");
            step.op="navigate";step.selector=dst.at("selector");step.route=dst.at("route");
            require(ua::sectionPath(step.route));
            studyTicket=++moveSerial;
            ua::Checklist move{studyTicket,{step},ua::GuideQuery::Visit,learning.epoch,consent};
            std::lock_guard lock(page->guard);
            require(!page->next.has_value());
            page->next=std::move(move);
        }else{
            require(!working());
            const auto& binding=selections.at(dst.at("ref").get<string>());
            require(binding.first==learning.desktopRef&&binding.second.type==50019);
            step.op="tab";step.selector=binding.second.selector;step.type=binding.second.type;
            auto app=windows.at(learning.desktopRef);
            halt=std::make_shared<std::atomic<bool>>(false);
            op="visit";window=learning.desktopRef;
            job=std::async(std::launch::async,[app,step,consent,stopped=halt]{
                ResponseData out;
                out.scan=ua::visitTab(app,step,[stopped]{return !stopped->load();},consent);
                out.code=out.scan.code;return out;
            });
        }
        reply(token,{{"op","studyUpdate"},{"batch",learning.batch},{"code","moving"},{"label",message.at("label")}});
    }
    void pollStudy(){
        if(learning.batch.empty())return;
        try{
            if(!currentTarget())return dismissStudy("targetChanged");
            if(!ua::unlocked())return dismissStudy("locked");
            if(learning.active()){
                auto message=learning.poll();
                if(message.is_object()&&message.at("op")=="visit")visit(message);
                else if(!message.is_null())reply(token,std::move(message));
            }
        }catch(...){dismissStudy();}
    }
    void webStudy(const ua::Update& item){
        if(!studyTicket||item.revision!=studyTicket)return;
        studyTicket=0;
        const bool moved=item.code=="visited";
        if(!page||page->epoch!=item.pageEpoch||item.survey.empty()){
            if(moved)return dismissStudy(item.status=="empty"?"empty":item.status=="blocked"?"routeBlocked":"stopped");
            return reply(token,{{"op","study"},{"code",item.status=="empty"?"empty":"blocked"}});
        }
        if(moved)learning.advance(item.pageEpoch);
        else{
            learning.start(false,studyWrites,{},item.pageEpoch);
            learning.boundary=page->origin;
            if(!item.startRoute.empty())learning.visited.insert(item.startRoute);
        }
        for(auto& c:item.survey){
            J local={{"kind",c.kind},{"selector",c.selector},{"stability",c.stability}};
            if(!c.hint.empty())local["match"]=c.hint;
            if(c.kind=="link")local["route"]=c.route;
            learning.append(c.kind,c.hint,std::move(local),c.selector,c.beyond);
        }
        reply(token,moved?learning.publishScreen(item.status=="limited"):learning.preview(item.status=="limited"));
    }
    bool working()const{return job.valid();}
    void cancel(){
        clearStudy();
        if(halt)*halt=true;
        if(tape)tape->cancel=true;
        if(berth)berth->item->cancelled=true;
    }
    void reset(){
        cancel();token=reopen=0;windows.clear();selections.clear();repairs={};
    }
    ~Session(){cancel();}
    void start(unsigned ticket){
        token=ticket;
        reply(token,{{"op","init"},{"code","ok"},{"admin",IsUserAnAdmin()!=FALSE}});
    }
    void release(){
        page.reset();berth.reset();tape.reset();halt.reset();last=nullptr;
        op.clear();window.clear();
    }
    J element(const ua::Element& el){
        auto& c=el.control;
        string ref;
        for(auto& [lookupKey,entry]:selections){
            if(entry.first==window&&entry.second.type==c.type&&entry.second.selector==c.selector){ref=lookupKey;break;}
        }
        if(ref.empty()){
            require(selections.size()<256);
            ref=newId();selections.emplace(ref,std::make_pair(window,c));
        }
        return {{"ref",ref},{"type",c.type},{"match",el.hint},{"hint",el.hint},{"identifier",c.selector}};
    }
    void beginAudit(const J& j,const string& name){
        if(name=="undoRepair"){
            auto update=repairs.undo(j);send(state());reply(token,std::move(update));return;
        }
        if(name=="audit")repairs.load(j);
        else repairs.choose(j);
        auto task=repairs.request();
        op=name;halt=std::make_shared<std::atomic<bool>>(false);
        job=std::async(std::launch::async,[task,stopped=halt]{
            ResponseData result;
            auto deadline=GetTickCount64()+25000;
            auto running=[&]{return !stopped->load()&&GetTickCount64()<deadline;};
            result.audit=task.windowClass.empty()?ua::auditSite(task,running):ua::auditWindow(task,running);
            result.code=GetTickCount64()>=deadline?"timeout":result.audit.code;
            return result;
        });
    }
    void report(ResponseData& data,J& out){
        out["code"]=data.code;
        if(op=="audit"||op=="repair"){
            if(data.code!="ok")return;
            if(!ua::unlocked()){out["code"]="locked";return;}
            if(op=="audit")out=repairs.show(std::move(data.audit));
            else{
                out=repairs.replace(data.audit);
                send(state());
            }
        }else if(op=="apps"){
            // A refresh should preserve references to the very same live window.
            // Retire everything else, including stale controls of closed windows.
            auto previous=std::move(windows);
            windows.clear();
            J apps=J::array();
            for(auto& app:data.apps){
                auto same=[&](const ua::App& other){
                    return !_wcsicmp(app.path.c_str(),other.path.c_str())&&app.windowClass==other.windowClass;
                };
                auto old=std::find_if(previous.begin(),previous.end(),[&](const auto& pair){
                    auto& other=pair.second;
                    return app.window==other.window&&app.pid==other.pid&&same(other);
                });
                auto lookupKey=old==previous.end()?newId():old->first;
                auto name=app.path.substr(app.path.find_last_of(L'\\')+1);
                apps.push_back({{"id",lookupKey},{"name",utf(name)},{"pid",app.pid}});
                if(std::any_of(data.apps.begin(),data.apps.end(),[&](const auto& other){
                    return other.window!=app.window&&same(other);
                }))apps.back()["multiple"]=true;
                windows.emplace(lookupKey,app);
            }
            std::erase_if(selections,[&](auto& pair){return !windows.contains(pair.second.first);});
            out["apps"]=std::move(apps);
        }else if(op=="study"||op=="visit"){
            if(op=="visit"){
                if(data.code!="ok"||!currentTarget()){
                    dismissStudy(!currentTarget()?"targetChanged":data.code=="unchanged"?"unchanged":
                        data.code=="locked"?"locked":data.code=="empty"?"empty":"stopped");
                    return;
                }
                learning.advance();
                releaseStudyRefs(learning.route);
            }else{
                if(!studyTicket||data.code!="ok")return;
                studyTicket=0;
                learning.start(true,studyWrites,window);
                const auto& app=windows.at(window);
                learning.boundary=app.path+L" · PID "+to_wstring(app.pid);
                learning.visited.insert(data.scan.currentTabs.begin(),data.scan.currentTabs.end());
            }
            for(auto& el:data.scan.items){
                if(learning.offered.size()>=40)break;
                const auto before=selections.size();
                auto local=element(el);auto type=el.control.type;
                if(selections.size()!=before)studyRefs.insert(local.at("ref").get<string>());
                auto role=type==50000?"button":type==50002?"check":type==50004?"input":type==50020?"number":type==50019?"tab":"element";
                learning.append(role,el.hint,{{"ref",local.at("ref")},{"type",type},{"match",el.hint}},el.control.selector);
            }
            const bool clipped=data.scan.limited||data.scan.items.size()>40;
            out=op=="visit"?learning.publishScreen(clipped):learning.preview(clipped);
        }else if(op=="scan"||op=="pick"){
            J items=J::array();
            for(auto& item:data.scan.items)items.push_back(element(item));
            out.update({{"items",std::move(items)},{"limited",data.scan.limited},{"ambiguous",data.scan.ambiguous}});
        }else if(op=="learn"&&data.code=="ok"){
            J items=J::array();
            for(auto& item:data.tape.actions){
                auto hit=element(item.learned);
                hit["delay"]=item.delay;items.push_back(std::move(hit));
            }
            out["items"]=std::move(items);
        }else if(op=="probe")out.update(webEvent(data.check));
    }
    void poll(){
        pollStudy();
        if(!working())return;
        if(token&&halt&&!*halt){
            if(tape){
                J status={{"op",op},{"code","recording"},{"ready",tape->ready.load()},{"paused",tape->pause.load()},
                    {"focused",tape->focused.load()},{"count",tape->count.load()}};
                if(last!=status){
                    last=status;
                    {
                        std::lock_guard guard(tape->stripLock);
                        auto& recordedSteps=status["strip"]=J::array();
                        for(auto& entry:tape->strip)recordedSteps.push_back({{"delay",entry.first},{"label",entry.second}});
                        status["count"]=recordedSteps.size();
                    }
                    reply(token,status);
                }
            }
            if(page){
                std::vector<ua::Update> changes;
                {std::lock_guard lock(page->guard);changes.swap(page->updates);}
                for(auto& item:changes){
                    if(item.code=="survey"||item.code=="visited"){
                        try{webStudy(item);}catch(...){
                            if(item.code=="visited")dismissStudy("stopped");
                            else{clearStudy();reply(token,{{"op","study"},{"code","blocked"}});}
                        }
                    }else{auto event=webEvent(item);event["op"]="page";reply(token,std::move(event));}
                }
            }
        }
        if(!done(job))return;
        J out={{"op",op},{"code","blocked"}};
        try{
            auto result=job.get();
            if(halt&&*halt)out["code"]="cancelled";
            else if(token)report(result,out);
        }catch(...){out["code"]="blocked";}
        if(op=="visit"&&learning.moving())dismissStudy("stopped");
        if(page&&!learning.batch.empty())dismissStudy();
        release();
        if(token){if(out.at("op")!="visit")reply(token,std::move(out));}
        else if(reopen){
            const auto nextTicket=reopen;
            reopen=0;start(nextTicket);
        }
    }

    // Report coordinates in whole CSS pixels relative to the embedded dashboard.
    // Translate with its actual host bounds, even after moving between DPIs.
    void layout(const J& j){
        require(page&&primary.controller);
        RECT r{};
        require(SUCCEEDED(primary.controller->get_Bounds(&r)));
        auto& box=j.at("box");
        auto w=box.at("w").get<int>(),h=box.at("h").get<int>();
        require(w>0&&w<65536&&h>0&&h<65536);
        auto x=[&](int n){return r.left+MulDiv(std::clamp(n,0,w),r.right-r.left,w);};
        auto y=[&](int n){return r.top+MulDiv(std::clamp(n,0,h),r.bottom-r.top,h);};
        RECT rect{x(box.at("l")),y(box.at("t")),x(box.at("r")),y(box.at("b"))};
        if(rect.top<y(40)||rect.right<=rect.left||rect.bottom<=rect.top)rect={};
        std::lock_guard lock(page->guard);
        page->slot=rect;page->light=j.value("light",false);
    }

    J controlFor(const J& input,const string& app,bool allowWrite,bool probe=false)const{
        auto verb=input.at("op").get<string>();
        J action={{"op",verb},{"label",probe?J("probe"):input.at("label")},{"id",newId()}};
        if(input.contains("input"))action["input"]=input.at("input");
        if(input.contains("ask"))action["ask"]=input.at("ask");
        if(input.contains("match"))action["match"]=input.at("match");
        for(auto fieldName:{"condition","waitSeconds","pauseBefore"})if(input.contains(fieldName))action[fieldName]=input.at(fieldName);
        if(verb=="navigate")action["route"]=input.at("route");
        if(app.empty()){
            if(input.contains("selector"))action["selector"]=input.at("selector");
            if(!probe&&input.contains("delay"))action["delay"]=input.at("delay");
        }else if(!oneOf(verb,{"minimize","maximize","restore"})){
            auto& found=selections.at(input.at("ref").get<string>());
            require(found.first==app);
            action["type"]=found.second.type;action["selector"]=found.second.selector;
        }
        require(validControl(action,allowWrite,!app.empty()));
        return action;
    }
    ua::Checklist list(const J& j,const string& app)const{
        auto& controls=j.at("controls");
        require(controls.is_array()&&!controls.empty()&&controls.size()<=20);
        ua::Checklist check{j.at("revision").get<unsigned>()};
        for(auto& step:controls){
            auto item=controlFor(step,app,true,true);
            auto action=localAction(item);
            // Probe only. Select verifies that the first approved option still exists.
            if(item.contains("ask")&&action.op=="select")action.input=item.at("ask").at("choices").at(0);
            check.actions.push_back(std::move(action));
        }
        return check;
    }
    void webQuery(const J& j){
        auto cmd=j.at("op").get<string>();
        require(page&&working()&&!page->finish);
        ua::Checklist check;
        if(cmd=="study"){check.query=ua::GuideQuery::Survey;check.revision=studyTicket;}
        else if(cmd=="probe")check=list(j,"");
        else{
            require(cmd=="locate"||cmd=="options");
            auto selector=j.at("selector").get<string>();
            require(!selector.empty()&&plain(selector,320));
            check.revision=j.at("revision").get<unsigned>();
            check.query=cmd=="options"?ua::GuideQuery::Options:ua::GuideQuery::Locate;
            check.actions.push_back({"wait",std::move(selector),""});
        }
        std::lock_guard lock(page->guard);
        require(!page->next.has_value());
        page->next=std::move(check);
    }
    // Permissions are a projection of the local actions. Never take the
    // selector, operation or value from an edit to MCP visibility.
    void exposure(J& rec,const J& target,bool updating)const{
        auto& controls=rec.at("controls");
        auto& posted=target.at("controls");
        require(target.at("agent").is_boolean()&&posted.is_array()&&posted.size()==controls.size());
        rec["agent"]=target.at("agent");rec.erase("alias");
        bool enabled=rec.at("agent"),available=false;
        if(enabled&&target.contains("alias"))rec["alias"]=target.at("alias");
        for(size_t i=0;i<controls.size();++i){
            auto& item=controls.at(i);
            auto& submitted=posted.at(i);
            require(submitted.is_object()&&(!updating||submitted.at("id")==item.at("id")));
            item.erase("tag");item.erase("agentHidden");
            if(!enabled)continue;
            if(!forAgentAction(item.at("op"))){
                require(!submitted.contains("tag"));continue;
            }
            if(submitted.value("agentHidden",false)){
                require(!submitted.contains("tag"));
                item["agentHidden"]=true;continue;
            }
            available=true;
            if(submitted.contains("tag"))item["tag"]=submitted.at("tag");
        }
        require((!enabled||available)&&rec.dump().size()<=32768&&validRecord(rec));
    }
    wstring exposureText(const J& rec)const{
        const bool shared=rec.at("agent");
        wstring message=shared?tr(L"\nMCP can propose only actions marked +.",L"\nMCP сможет предлагать только действия с отметкой +."):
                               tr(L"\nHidden from MCP.",L"\nСкрыто от MCP.");
        if(rec.contains("alias"))message+=L" · "+wide(rec.at("alias"));
        int n=0;
        for(auto& c:rec.at("controls")){
            message+=L"\n";
            if(shared)message+=agentControl(c)?L"+ ":L"− ";
            message+=to_wstring(++n)+L". "+actionLabel(c.at("op"))+L" · "+wide(c.at("label"));
            if(c.contains("tag"))message+=L" → "+wide(c.at("tag"));
            if(c.contains("ask")){
                const auto& spec=c.at("ask");
                message+=tr(L" · ask each run · ",L" · ввод при запуске · ")+wide(spec.at("key"))+L" ("+wide(spec.at("type"))+L")";
            }
        }
        return message;
    }
    void scope(const J& j){
        auto id=j.at("id").get<string>();
        auto data=records();
        require(idOK(id)&&data.contains(id));
        auto& rec=data.at(id);
        require(validRecord(rec)&&interactiveKind(rec.at("kind")));
        // The dashboard sends exactly the version it opened. Refuse an
        // out-of-date access screen, including after a quick revocation.
        require(j.at("before")==visibility(rec));
        exposure(rec,j.at("target"),true);
        if(rec.contains("alias"))for(auto& [otherId,other]:data.items())
            if(otherId!=id&&other.contains("alias")&&other.at("alias")==rec.at("alias"))return reject(j,"alias");
        if(rec.at("agent")==true){
            const auto details=tr(L"Change agent access to the saved actions?",L"Изменить доступ агентов к готовым действиям?");
            require(approve(details+wstring(L"\n\n")+wide(rec.at("label"))+L"\n"+exposureText(rec)+
                tr(L"\n\nProposals require your review. Nothing will run.",L"\n\nПредложения требуют вашей проверки. Ничего не запустится.")));
        }
        require(vault::put(dbKey,data));
        recordEvent(L"Airkeep",tr(L"Agent access updated",L"Доступ агентов изменён"));
        send(state());
        reply(token,{{"op","scope"},{"code","saved"}});
        reset();
    }
    void save(const J& j){
        auto& target=j.at("target");
        auto kind=target.at("kind").get<string>();
        require(interactiveKind(kind)&&target.at("write").is_boolean()&&target.at("agent").is_boolean());
        J rec={{"label",target.at("label")},{"kind",kind},{"agent",target.at("agent")},{"enabled",true},
            {"write",target.at("write")},{"controls",J::array()}};
        string app;
        wstring destination;
        if(kind=="desktop"){
            app=target.at("app").get<string>();
            auto& win=windows.at(app);
            require(idOK(app));
            rec["path"]=utf(win.path);rec["windowClass"]=utf(win.windowClass);
            destination=win.path;
        }else{
            pulse::http::Endpoint endpoint;
            rec["url"]=target.at("url");
            require(pulse::http::parse(wide(rec.at("url")),endpoint));
            destination=endpoint.origin();
        }
        auto& controls=target.at("controls");
        require(controls.is_array()&&!controls.empty()&&controls.size()<=20);
        J actions=J::array();
        for(auto& c:controls){
            auto item=controlFor(c,app,rec.at("write"));
            actions.push_back(item.at("id"));
            rec["controls"].push_back(std::move(item));
        }
        exposure(rec,target,false);
        auto data=records();
        if(data.size()>=48)return reject(j,"full");
        for(auto& [lookupKey,other]:data.items()){
            if(other.at("label")==rec.at("label"))return reject(j,"duplicate");
            if(rec.contains("alias")&&other.contains("alias")&&rec.at("alias")==other.at("alias"))return reject(j,"alias");
        }
        // Keep consent stable between first dispatch and the one-use answer.
        auto message=wstring(tr(L"Save this connection?",L"Сохранить это подключение?"))+L"\n\n"+
            wide(rec.at("label"))+L"\n"+destination+L"\n"+
            (rec.at("write")==true?tr(L"Actions may change data when run.",L"При запуске действия могут менять данные."):
                tr(L"Read only.",L"Только чтение."))+
            exposureText(rec);
        message+=tr(L"\n\nSaved locally even if you later discard the draft. Nothing will run now.",
            L"\n\nПодключение останется на этом ПК даже при отмене черновика. Сейчас ничего не запустится.");
        require(approve(message));
        auto id=newId();data[id]=std::move(rec);
        require(vault::put(dbKey,data));
        recordEvent(L"Airkeep",tr(L"Connection added",L"Подключение добавлено"));
        send(state());
        reply(token,{{"op","save"},{"code","saved"},{"id",id},{"actions",std::move(actions)}});
        reset();
    }
    void beginWeb(const J& j){
        require(!working()&&!dock::active());
        auto site=wide(j.at("url"));
        pulse::http::Endpoint endpoint;
        require(pulse::http::parse(site,endpoint));
        bool writeAccess=j.at("write").get<bool>();
        require(approve(wstring(tr(L"Open this site in a temporary private session?",L"Открыть сайт во временном приватном сеансе?"))+
            L"\n\n"+endpoint.origin()+L"\n\n"+
            tr(L"Airkeep starts in selection mode. No clicks or typing are replayed. You have 10 minutes.",
                L"Сначала включится выбор элементов. Airkeep не будет нажимать кнопки или вводить текст. Сеанс длится до 10 минут.")+
            (writeAccess?tr(L"\nIn manual mode your actions on the site are real.",L"\nВ ручном режиме ваши действия на сайте реальны."):L"")));
        op="site";studyWrites=writeAccess;
        page=std::make_shared<ua::WebGuide>();page->origin=endpoint.origin();
        layout(j);
        berth=std::make_shared<dock::Lease>();
        ua::Request req{site,{},writeAccess,russian,{},berth->item};
        job=std::async(std::launch::async,[req,scope=page,stopped=halt]{
            auto result=ua::guideBrowser(req,scope,[stopped]{return !stopped->load();});
            return ResponseData{result.code};
        });
        reply(token,{{"op",op},{"code","loading"}});
    }

    void beginDesktop(const J& j,const string& name){
        if(name=="apps"){
            op=name;
            job=std::async(std::launch::async,[]{
                ResponseData out{"ok"};
                out.apps=ua::windows();return out;
            });
            return;
        }
        auto lookupKey=j.at("app").get<string>();
        auto app=windows.at(lookupKey);
        require(idOK(lookupKey));
        ua::Action reveal;
        ua::Checklist check;
        if(name=="show"){
            auto& target=selections.at(j.at("ref").get<string>());
            require(target.first==lookupKey);
            reveal=target.second;
        }else if(name=="probe")check=list(j,lookupKey);
        else if(name=="learn"){
            require(approve(wstring(tr(L"Record button clicks in this window?",L"Записать нажатия кнопок в этом окне?"))+
                L"\n\n"+app.path+L" · PID "+to_wstring(app.pid)+L"\n\n"+
                tr(L"Your clicks are real. Switch to the selected window. Airkeep remembers up to 20 supported buttons and the time between clicks. No keystrokes or field values. Locking the PC or reaching 10 minutes discards the recording.",
                   L"Нажатия реальны. Перейдите в выбранное окно. Airkeep запомнит до 20 нажатий доступных кнопок и паузы между ними. Клавиши и значения полей не записываются. При блокировке ПК или через 10 минут запись сбросится.")));
            tape=std::make_shared<ua::Recording>();tape->light=j.value("light",false);
        }else require(name=="pick"||name=="scan"||name=="study"||name=="outline");
        op=name;window=lookupKey;
        job=std::async(std::launch::async,[name,app,signal=tape,stopped=halt,ru=bool(russian),check,reveal]{
            ResponseData result;
            auto running=[stopped]{return !stopped->load();};
            if(name=="outline")result.code=ua::outlineWindow(app,running).code;
            else if(name=="scan"||name=="study"){
                result.scan=ua::inspect(app,running);result.code=result.scan.code;
            }else if(name=="pick"){
                auto picked=ua::pick(app,running);result.code=picked.code;
                if(picked.code=="ok")result.scan.items.push_back({std::move(picked.control),{}});
            }else if(name=="learn"){
                result.tape=ua::learn(app,ru,signal);result.code=result.tape.code;
            }else if(name=="show")result.code=ua::reveal(app,reveal,running).code;
            else{
                result.check=ua::checkDesktop(app,check,running);
                result.code=result.check.code;
            }
            return result;
        });
    }
    void handle(const J& j,bool running){
        const auto cmd=j.at("op").get<string>();
        auto ticket=j.at("token").get<unsigned>();
        require(ticket>0);
        if(cmd=="reset"){
            if(ticket==token||ticket==reopen)reset();
            return;
        }
        if(cmd=="init"){
            if(token||reopen||local::selection.work.valid()||local::recorder.worker.valid())return reject(j,"busy");
            // A new editor can appear while the previous private WebView or
            // UIA task is still unwinding. Hand it the slot in poll(). No
            // polling from script, duplicate workers or cross-token replies.
            if(working()){
                if(!halt||!*halt)return reject(j,"busy");
                reopen=ticket;return reject(j,"closing");
            }
            start(ticket);
            return;
        }
        require(token==ticket);
        if(cmd=="slot"){
            if(page&&job.valid())layout(j);
            return;
        }
        if(cmd=="stopRepair"){
            if((op=="audit"||op=="repair")&&halt)*halt=true;
            repairs={};return;
        }
        if(cmd=="stopStudy"){
            if(op=="study"&&working())cancel();
            clearStudy();return;
        }
        if(cmd=="cancel"){cancel();return;}
        if(cmd=="finish"){
            clearStudy();
            if(page)page->finish=true;
            return;
        }
        if(cmd=="pause"||cmd=="stop"){
            if(tape){
                if(cmd=="pause")tape->pause=!tape->pause;
                else tape->stop=true;
            }
            return;
        }
        if(IsUserAnAdmin())return reject(j,"admin");
        if(running||local::selection.work.valid()||local::recorder.worker.valid())return reject(j,"busy");
        if(!ua::unlocked())return reject(j,"locked");
        if(cmd=="shareStudy"||cmd=="takeStudy"){
            if(learning.batch.empty()||learning.batch!=j.value("batch",""))return reject(j,"expired");
            if(!currentTarget())return dismissStudy();
            auto response=cmd=="shareStudy"?learning.prepare(j):learning.take(j);
            if(cmd=="takeStudy")releaseStudyRefs(response.at("steps"),true);
            if(page)page->journey=learning.journey;
            reply(token,std::move(response));return;
        }
        if(!learning.batch.empty())dismissStudy();
        if(cmd=="study"){
            if(study::agents().empty())return reject(j,"noAgent");
            studyTicket=j.at("revision").get<unsigned>();require(studyTicket>0);
            if(page)return webQuery(j);
            require(!working());studyWrites=j.at("write").get<bool>();
        }
        if(cmd=="options"||cmd=="locate"||(cmd=="probe"&&page))return webQuery(j);
        if(working())return reject(j,"busy");
        if(cmd=="audit"||cmd=="repair"||cmd=="undoRepair")return beginAudit(j,cmd);
        if(cmd=="scope")return scope(j);
        if(cmd=="save")return save(j);
        halt=std::make_shared<std::atomic<bool>>(false);
        try{
            if(cmd=="site")beginWeb(j);
            else beginDesktop(j,cmd);
        }catch(...){
            if(!working())release();
            throw;
        }
    }
} guide;

void lockSession(){
    if(!guide.token&&!guide.reopen)return;
    if(pending.is_object()&&pending.value("cmd","")=="guide"){
        pending=nullptr;challenge.clear();accepted.clear();
        send({{"expiredPrompt",serial}});
    }
    reply(guide.token?guide.token:guide.reopen,{{"op","reset"},{"code","locked"}});
    guide.reset();
}
} // namespace setup
