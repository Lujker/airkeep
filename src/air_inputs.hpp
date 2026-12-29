#pragma once
// Shared, side-effect-free contract for one-run fields. Only schema() crosses into
// a workflow, a layout or an agent catalog. Choices stay in the local grant.
// Answers never become workflow variables or command/template substitutions.
#include <json.hpp>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace airinputs {
using J=nlohmann::json;
using std::string;
constexpr int limit=16;
inline bool number(const J& v,int low,int high){
    // A JSON unsigned integer above INT64_MAX must not wrap into the signed range.
    if(v.is_number_unsigned()){
        auto n=v.get<std::uint64_t>();
        return high>=0&&n<=std::uint64_t(high)&&(low<0||n>=std::uint64_t(low));
    }
    if(!v.is_number_integer())return false;
    auto n=v.get<std::int64_t>();
    return n>=low&&n<=high;
}
inline bool text(const string& s,size_t maxBytes){
    if(s.empty()||s.size()>maxBytes||s.find_first_not_of(' ')==string::npos)return false;
    for(unsigned char c:s)if(c<32||c==127)return false;
    for(auto marker:{"\xE2\x80\xA8","\xE2\x80\xA9","\xE2\x80\xAA","\xE2\x80\xAB","\xE2\x80\xAC","\xE2\x80\xAD","\xE2\x80\xAE",
                     "\xE2\x81\xA6","\xE2\x81\xA7","\xE2\x81\xA8","\xE2\x81\xA9","\xE2\x80\x8B","\xEF\xBB\xBF"})
        if(s.find(marker)!=string::npos)return false;
    return true;
}
inline bool sensitive(string s){
    // Match English and Russian labels independently of the system locale.
    for(size_t i=0;i<s.size();++i){
        if(s[i]>='A'&&s[i]<='Z')s[i]+='a'-'A';
        if((unsigned char)s[i]==0xd0&&i+1<s.size()){
            unsigned char b=(unsigned char)s[i+1];
            if(b>=0x90&&b<=0x9f)s[i+1]=char(b+32);
            else if(b>=0xa0&&b<=0xaf){s[i]='\xD1';s[i+1]=char(b-32);}
            else if(b==0x81){s[i]='\xD1';s[i+1]='\x91';}
        }
    }
    for(auto part:{"passw","passwd","passcode","secret","credential","token","otp","pin_code","pincode","pinbox","cvv",
        "api_key","apikey","access_key","privatekey","private_key","authcode","one-time","one_time","2fa","mfa","cookie",
        "auth_key","authkey","auth_code","security_code","security code","verification code","one time","pin-code","pin code",
        "парол","однораз","секрет","пин-код","пин код","код подтверждения","код входа","код доступа","код безопасности"})
        if(s.find(part)!=string::npos)return true;
    return s=="pin"||s=="pass"||s=="key"||s=="auth"||s=="login"||s=="пин";
}
inline bool key(const J& v){
    if(!v.is_string())return false;
    auto& s=v.get_ref<const string&>();
    return !s.empty()&&s.size()<=24&&s[0]!='_'&&!(s[0]>='0'&&s[0]<='9')&&
        s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")==string::npos&&
        s!="constructor"&&s!="prototype"&&s!="toString"&&!sensitive(s);
}
inline bool date(const string& s){
    if(s.size()!=10||s[4]!='-'||s[7]!='-')return false;
    for(size_t i=0;i<10;++i)if(i!=4&&i!=7&&(s[i]<'0'||s[i]>'9'))return false;
    auto n=[&](size_t i){return unsigned((s[i]-'0')*10+s[i+1]-'0');};
    using namespace std::chrono;
    int y=int(n(0)*100+n(2));
    return y>0&&year_month_day{year(y),month(n(5)),day(n(8))}.ok();
}
// ask = private definition on one approved fill or select. schema = public
// descriptor. Strict fields prevent a value, a label or an address hitching a ride.
inline bool valid(const J& p,bool local=false){
    if(!p.is_object()||!key(p.at("key"))||!p.at("required").is_boolean())return false;
    auto& kind=p.at("type");
    if(kind=="text")return p.size()==3;
    if(kind=="date")return p.size()==3||(p.size()==4&&key(p.at("after"))&&p.at("after")!=p.at("key"));
    if(kind=="integer")return p.size()==5&&number(p.at("min"),-1000000000,1000000000)&&
        number(p.at("max"),-1000000000,1000000000)&&p.at("min")<=p.at("max");
    if(kind!="choice"||p.size()!=4)return false;
    if(!local)return number(p.at("choices"),2,24);
    auto& options=p.at("choices");
    if(!options.is_array()||options.size()<2||options.size()>24)return false;
    std::set<string> seen;
    for(auto& v:options){
        if(!v.is_string())return false;
        auto& label=v.get_ref<const string&>();
        if(!text(label,120)||label.front()==' '||label.back()==' '||!seen.insert(label).second)return false;
    }
    return true;
}
inline bool allowed(const J& c){
    try{
        if(!c.contains("ask"))return true;
        auto& p=c.at("ask");
        if(c.contains("input")||!valid(p,true)||sensitive(c.value("label",""))||sensitive(c.value("match",""))||
           sensitive(c.value("selector","")))return false;
        return c.at("op")=="fill"||(c.at("op")=="select"&&p.at("type")=="choice");
    }catch(...){return false;}
}
inline J schema(const J& ask){
    J result=ask;
    if(ask.at("type")=="choice")result["choices"]=ask.at("choices").size();
    return result;
}
inline bool fields(const J& list){
    try{
        if(!list.is_array()||list.empty()||list.size()>limit)return false;
        std::set<string> keys;
        for(auto& p:list)if(!valid(p)||!keys.insert(p.at("key").get<string>()).second)return false;
        return true;
    }catch(...){return false;}
}
// A proposal may only tighten an existing public descriptor. The local
// grant owns the key, type, option set and any existing date dependency.
inline bool subset(const J& source,const J& offered){
    if(!valid(offered)||source.at("key")!=offered.at("key")||source.at("type")!=offered.at("type")||
       (source.at("required")==true&&offered.at("required")!=true))return false;
    if(source.at("type")=="integer")return offered.at("min")>=source.at("min")&&offered.at("max")<=source.at("max");
    if(source.at("type")=="choice")return offered.at("choices")==source.at("choices");
    return !source.contains("after")||(offered.contains("after")&&source.at("after")==offered.at("after"));
}
inline bool append(J& all,const J& item){
    for(auto& prev:all)if(prev.at("key")==item.at("key"))return prev==item;
    if(all.size()>=limit)return false;
    all.push_back(item);return true;
}
inline bool matches(const J& expected,const J& step){
    if(expected.empty())return !step.contains("parameters");
    if(!step.contains("parameters"))return false;
    auto& list=step.at("parameters");
    if(list.size()!=expected.size()||!fields(list))return false;
    for(size_t i=0;i<list.size();++i)if(!subset(expected.at(i),list.at(i)))return false;
    return true;
}
inline bool related(const J& fields){
    for(auto& f:fields){
        const J* at=&f;
        for(size_t depth=0;at->contains("after");++depth){
            if(depth>=fields.size())return false;
            auto next=std::find_if(fields.begin(),fields.end(),[&](const J& p){return p.at("key")==at->at("after");});
            if(next==fields.end()||next->at("type")!="date"||(at->at("required")==true&&next->at("required")!=true))return false;
            at=&*next;
        }
    }
    return true;
}
inline bool nested(const J& row){
    if(!row.contains("parts"))return false;
    const auto& kind=row.at("kind");
    return kind=="sub"||kind=="parallel"||kind=="repeat";
}
inline bool has(const J& nodes,bool activeOnly=false){
    for(auto& n:nodes){
        if(activeOnly&&!n.value("on",true))continue;
        if(n.contains("parameters"))return true;
        if(nested(n))for(auto& part:n.at("parts"))if(has(part.at("graph"),activeOnly))return true;
    }
    return false;
}
inline bool structural(const J& graph){
    J all;
    auto collect=[&](auto& self,const J& list)->bool{
        for(auto& row:list){
            if(row.contains("parameters")){
                if((row.at("kind")!="browser"&&row.at("kind")!="desktop")||!fields(row.at("parameters")))return false;
                if(all.is_null())all=J::array();
                for(auto& p:row.at("parameters"))if(!append(all,p))return false;
            }
            if(nested(row))for(auto& part:row.at("parts"))if(!self(self,part.at("graph")))return false;
        }
        return true;
    };
    return collect(collect,graph.at("graph"))&&(all.empty()||(graph.at("t")==7&&graph.at("v")==2&&related(all)));
}
struct Answer {bool skip=false;string value,ref,connection;};
struct Bindings {
    std::map<string,J> grants;
    std::map<string,Answer> answers;
    const Answer* resolve(const string& connection,const J& rec,const J& control)const{
        auto hit=grants.find(connection);
        if(hit==grants.end()||hit->second!=rec||!control.contains("ask"))return nullptr;
        auto at=answers.find(control.at("ask").at("key").get<string>());
        if(at==answers.end()||at->second.connection!=connection||at->second.ref!=control.at("id").get_ref<const string&>())return nullptr;
        const auto& controls=rec.at("controls");
        return std::find(controls.begin(),controls.end(),control)==controls.end()?nullptr:&at->second;
    }
};
using Values=std::shared_ptr<const Bindings>;
struct Plan {
    J sheet=J::array();
    std::map<string,J> grants;
    // One key identifies exactly one approved action. Reusing the same
    // action in a group consumes the same answer without a second prompt.
    bool add(const string& id,const J& record,const J& control,const J& schema){
        auto name=schema.at("key").get<string>(),ref=control.at("id").get<string>();
        for(auto& entry:sheet)if(entry.at("spec").at("key")==name){
            return entry.at("connection")==id&&entry.at("ref")==ref&&entry.at("spec")==schema&&grants.at(id)==record;
        }
        if(sheet.size()>=limit||!allowed(control)||!control.contains("ask")||!subset(airinputs::schema(control.at("ask")),schema))return false;
        J entry={{"spec",schema},{"label",control.at("label")},{"target",record.at("label")},{"kind",record.at("kind")},{"ref",ref},{"connection",id}};
        if(schema.at("type")=="choice")entry["options"]=control.at("ask").at("choices");
        auto [at,inserted]=grants.emplace(id,record);
        if(!inserted&&at->second!=record)return false;
        sheet.push_back(std::move(entry));
        return true;
    }
    bool ready()const{
        J all=J::array();
        for(const auto& item:sheet)all.push_back(item.at("spec"));
        return related(all);
    }
    // Never return the offending value in an error or event.
    string bind(const J& local,Values& out)const{
        out.reset();
        if(sheet.empty()||!ready()||!local.is_object()||local.size()!=sheet.size())return "fields";
        auto result=std::make_shared<Bindings>();
        for(const auto& item:sheet){
            auto& spec=item.at("spec");
            auto name=spec.at("key").get<string>();
            if(!local.contains(name))return "fields";
            const auto& v=local.at(name);
            auto& answer=result->answers[name];
            answer.ref=item.at("ref");
            answer.connection=item.at("connection");
            if(v.is_null()){
                if(spec.at("required")==true)return "required";
                answer.skip=true;continue;
            }
            auto& t=spec.at("type");
            if(t=="integer"){
                if(!number(v,spec.at("min").get<int>(),spec.at("max").get<int>()))return "integer";
                answer.value=std::to_string(v.get<int>());
            }else if(t=="choice"){
                if(!number(v,0,spec.at("choices").get<int>()-1))return "choice";
                answer.value=item.at("options").at(v.get<size_t>());
            }else{
                if(!v.is_string()||!text(v.get_ref<const string&>(),256))return "text";
                answer.value=v.get<string>();
                if(t=="date"){
                    if(!date(answer.value))return "date";
                    auto earlier=spec.value("after","");
                    if(!earlier.empty()&&(!local.contains(earlier)||!local.at(earlier).is_string()||local.at(earlier)>v))return "range";
                }
            }
        }
        result->grants=grants;
        out=std::move(result);
        return {};
    }
};
} // namespace airinputs
