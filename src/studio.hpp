// Included by desktop.hpp. Layout data is inert. Only validated Airkeep settings drive execution.
namespace studio {
constexpr wchar_t storage[]=L"CanvasStudio.v1";
J layout(){
    auto data=load(storage,J::object());
    return data.is_object()?data:J::object();
}
void check(bool value){if(!value)throw std::runtime_error("studio");}
constexpr auto backupKey=L"CanvasRestore.v1";
#include "editions.hpp"
// Only the signed-in desktop renderer can stage its own in-progress layout.
// This is an in-memory safety net for a WebView reload, not another settings
// source. Never save it to disk, import it through MCP, or execute it.
struct WorkingCopy {
    string text,stamp;
    unsigned long long revision{};
    static string source(){
        J hosts=J::object();
        for(const auto& [name,rt]:runtimes)hosts[utf(name)]=utf(rt.config.encode());
        return modes::token("board",J::array({rules,flow::steps,layout(),hosts}));
    }
    void clear(){
        if(!text.empty())SecureZeroMemory(text.data(),text.size());
        text.clear();stamp.clear();revision=0;
    }
    bool ready(){
        if(text.empty())return false;
        if(stamp!=source()){clear();return false;}
        return true;
    }
    J update(const J& req){
        auto op=req.at("op").get<string>();
        auto rev=layout().value("token",0ull);
        check(req.at("token")==rev);
        if(op=="forget"){clear();return nullptr;}
        if(op=="offer"){
            check(ready()&&revision==rev);
            auto copy=J::parse(text);
            return {{"token",rev},{"data",std::move(copy)}};
        }
        check(op=="keep");
        const auto& board=req.at("data");
        check(board.is_object()&&board.at("v")==6&&!board.contains("proposal")&&
            board.at("nodes").is_array()&&board.at("nodes").size()<=2048&&
            board.at("links").is_array()&&board.at("links").size()<=4096);
        auto serialized=board.dump();
        check(serialized.size()<=420000);
        auto next=source();
        clear();stamp=std::move(next);revision=rev;text=std::move(serialized);
        return nullptr;
    }
};
WorkingCopy working;

J state(){
    return {{"studio",layout()},{"canRestore",vault::present(backupKey)},{"boardRecovery",working.ready()}};
}
J rollbackRequest(const J& request){
    auto snap=vault::get(backupKey);
    check(snap.is_object()&&request.at("token")==snap.at("token")&&
        layout().at("token")==snap.at("token")&&snap.at("base")==rules&&snap.at("old")==flow::steps);
    snap.erase("editions");snap["restore"]=true;
    return snap;
}
void apply(const J& j){
    const auto& board=j.at("layout");
    auto previous=layout();
    check(board.is_object()&&board.at("v")==6&&board.at("nodes").is_array()&&board.at("links").is_array()
        &&board.at("nodes").size()<=2048&&board.at("links").size()<=4096&&board.dump().size()<=420000);
    const auto revision=previous.value("token",0ull);
    check(j.at("token")==revision&&revision<9007199254740991ull);
    const auto& nextRules=j.at("rules");
    const auto& nextQueue=j.at("steps");
    const auto& plans=j.at("plans");
    check(plans.is_array()&&plans.size()<=128&&rules==j.at("base")&&flow::steps==j.at("old"));
    bool rulesChanged=rules!=nextRules,queueChanged=flow::steps!=nextQueue;
    wstring prompt;
    std::map<wstring,Policy> updates;
    const bool restoring=j.value("restore",false);
    if(restoring)check(j==rollbackRequest(j));
    auto recovery=previous;
    if(recovery.empty())recovery={{"v",6},{"nodes",J::array()},{"links",J::array()}};
    recovery.erase("token");
    J undo={{"token",revision+1},{"layout",recovery},{"base",nextRules},{"rules",rules},
        {"old",nextQueue},{"steps",flow::steps},{"plans",J::array()}};
    if(rulesChanged||queueChanged||!plans.empty()||restoring){
        check(!flow::running&&!flow::work.valid()&&!setup.step&&!IsUserAnAdmin());
        if(rulesChanged){
            prompt+=tr(L"\nWorkflows",L"\nСценарии");
            editRules(j,&prompt);
        }
        if(queueChanged)flow::save(j,&prompt);
        for(auto& row:plans){
            auto name=wide(row.at("name"));Policy candidate;
            auto installation=center::disk(name).value("identity","");
            if(restoring&&row.contains("installation"))check(!installation.empty()&&row.at("installation")==installation);
            check(!updates.contains(name)&&editProfile(name,row,&candidate,restoring&&row.contains("installation")));
            prompt+=L"\n\n"+name+tr(L"\nSign-in / keep / recover · ",L"\nВход / удержание / восстановление · ");
            for(bool flag:{candidate.login,candidate.keep,candidate.recover})prompt+=flag?L"+ ":L"− ";
            prompt+=L" · "+to_wstring(candidate.delay)+L" s";
            prompt+=tr(L"\nStartup plan (system units run as root)",L"\nПлан запуска (системные юниты от root)");
            for(auto& step:candidate.services)prompt+=L"\n"+step.unit.id()+(step.optional?L" · ?":L"");
            const auto& original=runtimes.at(name).config;
            J units=J::array();
            for(auto& step:original.services)units.push_back({{"id",utf(step.unit.id())},{"optional",step.optional}});
            undo["plans"].push_back({{"name",utf(name)},{"revision",utf(candidate.encode())},{"login",original.login},
                {"delay",original.delay},{"keep",original.keep},{"recover",original.recover},{"plan",units}});
            if(!installation.empty())undo["plans"].back()["installation"]=installation;
            updates.emplace(name,std::move(candidate));
        }
        const auto title=restoring?tr(L"Restore the previous automation board?",L"Вернуть предыдущую доску автоматизаций?"):
            tr(L"Apply automation changes?",L"Применить изменения автоматизаций?");
        prompt=L"\n"+wstring(tr(L"Workflows",L"Сценарии"))+L" "+to_wstring(rules.size())+L" → "+to_wstring(nextRules.size())+
            L" · "+tr(L"Queue",L"Очередь")+L" "+to_wstring(flow::steps.size())+L" → "+to_wstring(nextQueue.size())+prompt;
        check(approve(title+prompt));
    }
    check(load(ruleKey,J::array())==rules&&load(flow::seqKey,J::array())==flow::steps&&layout()==previous);
    // Stage all writes after validation and confirmation. Roll back verified writes if a later one fails.
    struct Write{wstring name,before,after;};
    std::vector<Write> writes;
    auto stage=[&](const wstring& name,wstring value){writes.push_back({name,stored(name),std::move(value)});};
    if(rulesChanged)stage(ruleKey,dump(nextRules));
    if(queueChanged)stage(flow::seqKey,dump(nextQueue));
    for(auto& [name,candidate]:updates)stage(L"Runtime/"+name,candidate.encode());
    auto data=board;data["token"]=revision+1;stage(storage,dump(data));
    size_t written=0;
    try{
        for(auto& item:writes){
            check(item.before==stored(item.name));
            storeText(item.name,item.after);check(stored(item.name)==item.after);++written;
        }
        // A successful restore itself is reversible. Never restore over a newer board.
        retainEditions(undo,vault::get(backupKey));
        check(vault::put(backupKey,undo));
    }catch(...){
        while(written){
            auto& item=writes[--written];
            if(stored(item.name)==item.after)storeText(item.name,item.before);
        }
        throw;
    }
    working.clear();
    if(rulesChanged){rules=nextRules;initial=false;nextRule=0;}
    if(queueChanged){flow::steps=nextQueue;flow::outcome.clear();}
    for(auto& [name,candidate]:updates){
        auto& rt=runtimes.at(name);bool changed=rt.config.keep!=candidate.keep;rt.config=candidate;
        if(!changed||rt.paused())continue;
        if(candidate.keep)rt.resume();
        else {rt.armed=false;rt.lease.reset();rt.state=Run::Idle;}
    }
    recordEvent(L"Airkeep",restoring?tr(L"Previous board restored",L"Предыдущая доска восстановлена"):tr(L"Automation board saved",L"Доска автоматизаций сохранена"));
    nextInfo=nextScan=nextLinux=0;
}
}
