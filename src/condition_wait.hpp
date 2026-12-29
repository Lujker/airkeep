#pragma once
#include "interactive.hpp"
#include <optional>
// Shared by the site and window adapters. The polling callback accepts only
// observation actions. A command is never part of a retry loop here.
namespace pulse::interactive {
inline bool numberOp(const std::string& op){
    return op=="read"||op=="rows"||op=="sum"||op=="minimum"||op=="maximum";
}
inline bool allowedCondition(const std::string& op,const std::string& condition,unsigned seconds){
    if(condition.empty())return seconds==0;
    if(seconds<1||seconds>120)return false;
    if(condition=="ready")return op=="wait"||op=="checked"||numberOp(op);
    if(condition=="on"||condition=="off")return op=="checked";
    if(condition=="changed")return op=="checked"||numberOp(op);
    return condition=="positive"&&numberOp(op);
}
inline bool changesControl(const std::string& op){
    return op=="click"||op=="fill"||op=="check"||op=="uncheck"||op=="select";
}
inline bool takeBeforeCommand(const std::vector<Action>& actions,size_t at){
    return at+1<actions.size()&&changesControl(actions[at].op)&&actions[at+1].condition=="changed";
}
inline bool observationMet(const std::string& condition,int value,std::optional<int> baseline){
    if(condition=="changed")return baseline&&value!=*baseline;
    if(condition=="positive")return value>0;
    if(condition=="on")return value==1;
    if(condition=="off")return value==0;
    return condition=="ready";
}
inline std::string observationCode(const std::string& condition){
    if(condition=="changed")return "waitChange";
    if(condition=="positive")return "waitPositive";
    if(condition=="on")return "waitChecked";
    if(condition=="off")return "waitUnchecked";
    return "waitReady";
}
template<class Read,class Rest>
Result observe(const Action& step,std::optional<int> prior,const Alive& alive,Read read,Rest rest){
    if(step.condition.empty()||!allowedCondition(step.op,step.condition,step.waitSeconds))return {};
    const auto end=GetTickCount64()+step.waitSeconds*1000ULL;
    const auto pending=[&]{return alive()&&GetTickCount64()<end;};
    while(pending()){
        auto result=read(pending);
        if(!alive())return {false,"cancelled"};
        if(GetTickCount64()>=end)break;
        if(result.ok){
            if(observationMet(step.condition,result.value,prior))return result;
            if(step.condition=="changed"&&!prior)prior=result.value;
        }else if(result.code!="missing"&&result.code!="pending")return result;
        if(!rest(pending))break;
    }
    return {false,alive()?observationCode(step.condition):"cancelled"};
}
}
