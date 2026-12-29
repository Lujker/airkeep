// Isolated wire tests. No process access, timers or installed profile.
#include <windows.h>
#include <array>
#include <cassert>
#include <limits>
#include <charconv>
#include <cmath>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <json.hpp>
using J=nlohmann::json;
using std::string;
using std::wstring;
static wstring wide(const string& s){
    auto len=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);
    wstring out(size_t(len),0);
    assert(len>0&&len==MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),out.data(),len));
    return out;
}
#include "../src/process_rows.hpp"
int main(){
    const J metadata={{"view",1},{"note","\"},\"rows\":[42],\"x\":{\""},{"label","例 • Тест 🧊"}};
    ProcessRows rows(true);
    assert(!rows.ready());
    rows.start(0);
    assert(rows.ids&&rows.ids->empty());
    rows.finish();
    assert(rows.ready()&&rows.snapshot().empty());
    assert(J::parse(rows.message(metadata))["metrics"]["rows"]==J::array());
    for(const J& input:std::array<J,3>{J::object(),J::array(),J{{"rows",2}}}){
        bool refused=false;
        try{rows.message(input);}catch(const std::logic_error&){refused=true;}
        assert(refused);
    }
    rows.start(16);
    assert(!rows.ready());
    auto inf=std::numeric_limits<double>::infinity();
    string odd="x\"],\"html\":true,\"rows\":[\" \\ \r\n Управление";
    odd.push_back(0);
    rows.append(odd,2,4,0.,0.,0.,inf,0,9,false);
    rows.append("p2-0",2,4,-1.,std::nan(""),-1.,-1.,0,0,false);
    rows.append("p3-123456789012345678",3,5,0.5,-1.,-1.,-1.,1,2,true);
    rows.append("p4-1",4,6,inf,2.,-1.,-1.,2,0,false);
    rows.finish();
    auto body=J::parse(rows.message(metadata)).at("metrics");
    auto data=body.at("rows");
    body.erase("rows");assert(body==metadata&&data==rows.snapshot()&&data.size()==4);
    assert(data[0]==J::array({odd,2,4,0,0,0,nullptr,0,9}));
    assert(data[1]==J::array({"p2-0",2,4,nullptr,nullptr}));
    assert(data[2]==J::array({"p3-123456789012345678",3,5,0.5,nullptr,nullptr,nullptr,1,2,true}));
    assert(data[3]==J::array({"p4-1",4,6,nullptr,2,nullptr,nullptr,2}));
    assert(rows.ids->size()==3&&!rows.ids->contains("p2-0"));
    rows.start(1);rows.append("p1-0",1,1,1,1,-1,-1,0,0,false);rows.finish();
    assert(rows.ids->empty()&&rows.snapshot().size()==1);
    // Compare every decoded field against the previous array schema.
    ProcessRows batch;
    constexpr unsigned count=30000;
    batch.start(count);
    J expected=J::array();
    for(unsigned i=0;i<count;i++){
        auto id="p"+std::to_string(i)+"-"+std::to_string(142339991234567891ull+i);
        const double ram=(i*4387771ull)/1048576.,cpu=double(i%123)/7.;
        const bool vm=i%41==2;
        const double disk=i%5?double(i%319)/10.:-1.,net=i%2?i*233.7:-1.;
        unsigned pid=i+100,parent=i%4?i-1:0,threads=i%55,slot=i%88;
        batch.append(id,pid,slot,ram,cpu,disk,net,parent,threads,vm);
        auto row=J::array({id,pid,slot,ram,cpu});
        if(disk>=0||net>=0||parent||threads||vm){
            row.push_back(disk<0?J(nullptr):J(disk));row.push_back(net<0?J(nullptr):J(net));
        }
        if(parent||threads||vm)row.push_back(parent);
        if(threads||vm)row.push_back(threads);
        if(vm)row.push_back(true);
        expected.push_back(std::move(row));
    }
    batch.finish();
    assert(!batch.ids&&J::parse(batch.message(metadata))["metrics"]["rows"]==expected);
    std::cout<<"30000 process rows, boundaries, event IDs, free text, rates, nulls and frame isolation passed.\n";
}
