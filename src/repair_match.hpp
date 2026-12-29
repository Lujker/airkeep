#pragma once
#include "interactive.hpp"
// Match accessible names only. Never infer a control from proximity, a
// sibling index, a field value or a loose substring of an old selector.
namespace pulse::interactive {
inline std::string captionKey(const std::string& caption){
    std::string key;
    if(caption.size()>120)return {};
    for(unsigned char c:caption){
        if(c==' '||c=='-'||c=='_'||c=='.')continue;
        if(c<32||c==127||c=='@'||c=='/'||c=='\\'||c==':'||c=='=')return {};
        key+=static_cast<char>(c>='A'&&c<='Z'?c+32:c);
    }
    for(auto generic:{"button","check","wait","click","read","select","number","table","element","password","secret","token",
                     "Нажать","Выбрать","Элемент","Кнопка","Поле","Число","Таблица"})
        if(key==generic)return {};
    return key.size()<3?std::string{}:key;
}
inline std::string recoveryKey(const Action& step){
    return captionKey(step.match.empty()?step.repairHint:step.match);
}
inline bool repairable(const std::string& op){
    return op=="click"||op=="check"||op=="uncheck"||op=="checked"||op=="read"||op=="rows"||op=="fill"||op=="select";
}
inline bool fits(const Action& step,const std::string& kind){
    if(step.op=="click")return kind=="button";
    if(step.op=="read")return kind=="number";
    if(step.op=="rows")return kind=="table";
    if(step.op=="fill")return kind=="input";
    if(step.op=="select")return kind=="select";
    return (step.op=="check"||step.op=="uncheck"||step.op=="checked")&&kind=="check";
}
struct Replacement {
    std::string key;
    Finding match{"missing"};
    explicit Replacement(const Action& step):key(recoveryKey(step)){}
    void consider(const std::string& selector,const std::string& caption){
        if(key.empty()||selector.empty()||captionKey(caption)!=key)return;
        if(match.status!="missing")match={"ambiguous"};
        else match={"suggest",selector,caption};
    }
};
}
