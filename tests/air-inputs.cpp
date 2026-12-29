// Intentionally portable. Run on a synthetic report without a profile, bridge or GUI.
#include "../src/air_inputs.hpp"
#include <cassert>
#include <cstdio>
using namespace airinputs;
int main(){
    J first={{"type","date"},{"key","start"},{"required",true}},last=first;
    last["key"]="finish";last["after"]="start";
    J quantity={{"key","amount"},{"type","integer"},{"min",1},{"max",999},{"required",false}};
    J choice={{"key","source"},{"type","choice"},{"choices",J::array({"First local value","Другой отчёт"})},{"required",true}};
    J textField={{"key","filter"},{"type","text"},{"required",true}};
    J specs=J::array({first,last,quantity,schema(choice),textField});
    assert(fields(specs)&&related(specs));
    assert(!fields(J::array({choice})));
    for(string k:{"","2bad","foo-bar","__proto__","constructor","apiKey","password","authCode","OTP","pin","a\nb","01234567890123456789012345"})assert(!key(k));
    for(string s:{"2024-02-29","2000-12-11","0001-01-01","9999-12-31"})assert(date(s));
    for(string s:{"2100-02-29","0000-02-26","2025-02-29","x123-01-03","2001-13-01","2001-02-1","2021-11-31","2024-00-01","2024-05-00"})assert(!date(s));
    assert(!number(J(18446744073709551615ull),-88,9));
    J templateRow={{"kind","browser"},{"parameters",specs}};
    J container={{"graph",J::array({templateRow})},{"t",7},{"v",2}};
    assert(has(container["graph"])&&structural(container));
    auto other=container;
    other["t"]=1;assert(!structural(other));
    other["graph"][0].erase("parameters");assert(structural(other)&&!has(other["graph"]));
    other=container;
    other["graph"][0]["kind"]="http";assert(!structural(other));
    other=container;
    auto& p=other["graph"][0]["parameters"];
    p[0]["after"]="finish";assert(!structural(other));
    p[0].erase("after");p[0]["required"]=false;assert(!structural(other));
    p[0]["required"]=true;p[4]["value"]="secret";assert(!structural(other));
    p=specs;
    p[1]["after"]="amount";assert(!structural(other));
    p=specs;
    p[2]["max"]=10;p[2]["required"]=true;assert(matches(specs,other["graph"][0]));
    p[2]["max"]=1000;assert(!matches(specs,other["graph"][0]));
    p=specs;p[3]["choices"]=4;assert(!matches(specs,other["graph"][0]));
    p=specs;p[1].erase("after");assert(!matches(specs,other["graph"][0]));
    p=specs;p[0]["required"]=false;assert(!matches(specs,other["graph"][0]));
    J controls=J::array();
    int n=0;
    for(const J& f:{first,last,quantity,choice,textField}){
        auto id="item"+std::to_string(++n);
        controls.push_back({{"id",id},{"selector",id},{"label","Local report"},{"op",n==4?"select":"fill"},{"ask",f}});
        assert(allowed(controls.back()));
    }
    J firstControl=controls.front();
    for(string k:{"password","OTP","one-time-code","Пароль","ПаРОль","ОДНОРАЗОВЫЙ","КОД подтверждения","PIN code","verification code","auth_key","Login"})
        for(string name:{"label","selector","match"}){auto c=firstControl;c[name]=k;assert(!allowed(c));}
    auto bad=firstControl;
    bad["input"]="constant";assert(!allowed(bad));
    bad=firstControl;bad["op"]="select";assert(!allowed(bad));
    bad=controls[3];bad["ask"]["choices"][0]="Другой отчёт";assert(!allowed(bad));
    bad=controls[3];bad["ask"]["choices"][0]="x\n";assert(!allowed(bad));
    bad=firstControl;bad["ask"]["default"]="constant";assert(!allowed(bad));
    J rec={{"label","Report"},{"controls",controls},{"kind","browser"}};
    Plan plan;
    for(size_t i=0;i<controls.size();++i)assert(plan.add("c1",rec,controls.at(i),specs.at(i)));
    assert(plan.ready()&&plan.sheet.size()==5);
    assert(plan.add("c1",rec,firstControl,first)&&plan.sheet.size()==5);
    assert(!plan.add("another",rec,firstControl,first));
    auto different=firstControl;different["id"]="elsewhere";
    assert(!plan.add("c1",rec,different,first));
    Values out;
    J data={{"start","2024-02-28"},{"finish","2024-02-29"},{"source",1},{"amount",nullptr},{"filter","PRIVATE_INPUT_ONLY"}};
    assert(plan.bind(data,out).empty());
    assert(out->resolve("c1",rec,controls.at(2))->skip);
    assert(out->resolve("c1",rec,controls.at(3))->value=="Другой отчёт");
    assert(out->resolve("c1",rec,controls.at(4))->value=="PRIVATE_INPUT_ONLY");
    assert(!out->resolve("c1",rec,different));
    auto tampered=firstControl;tampered["selector"]="#other";
    assert(!out->resolve("c1",rec,tampered));
    auto changed=rec;changed["url"]="elsewhere";
    assert(!out->resolve("c1",changed,firstControl)&&!out->resolve("c2",rec,firstControl));
    assert(container.dump().find("PRIVATE")==string::npos&&container.dump().find("Другой отчёт")==string::npos);
    assert(plan.sheet.dump().find("PRIVATE")==string::npos&&rec.dump().find("PRIVATE")==string::npos);
    data["amount"]=29;assert(plan.bind(data,out).empty()&&out->resolve("c1",rec,controls.at(2))->value=="29");
    auto reject=[&](string k,const J& v){
        auto obj=data;obj[k]=v;
        assert(!plan.bind(obj,out).empty()&&!out);
    };
    for(J v:{J(0),J(1000),J("25"),J(3.1),J(true),J::object()})reject("amount",v);
    for(J v:{J(-1),J(2),J("Другой отчёт"),J(nullptr),J("1")})reject("source",v);
    for(string s:{""," ","\n","bad\r\n","\xE2\x80\xAE"})reject("filter",s);
    reject("filter",false);reject("filter",string(257,'q'));
    reject("url","x");reject("start",nullptr);reject("finish","2024-02-27");reject("finish","2024-02-30");
    data.erase("amount");assert(plan.bind(data,out)=="fields"&&!out);
    std::puts("Run input contract passed: dates, ranges, choices, skipped fields, matching grants, narrowing and isolation.");
}
