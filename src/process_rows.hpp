// Included in namespace dashboard. The compact wire shape is unchanged.
// Build the numeric part of each snapshot once on the sampling worker. Keep
// labels, paths, icons and all other free text in the normal JSON encoder.
class ProcessRows {
    string rows;
    bool complete=false;
    template<class T> void number(T n){
        char digits[48];
        auto result=std::to_chars(digits,digits+sizeof(digits),n);
        if(result.ec!=std::errc{})throw std::runtime_error("Process counter");
        rows.append(digits,result.ptr);
    }
    void value(double n){
        rows+=',';
        if(n<0||!std::isfinite(n)){rows+="null";return;}
        if(n<=4294967295.&&n==static_cast<uint32_t>(n))number(static_cast<uint32_t>(n));
        else number(n);
    }
public:
    using Ids=std::set<string>;
    std::optional<Ids> ids;
    explicit ProcessRows(bool track=false){if(track)ids.emplace();}
    void start(size_t count){
        rows.clear();rows.reserve(std::min<size_t>(count,100000)*64+2);
        rows+='[';complete=false;
        if(ids)ids->clear();
    }
    void append(string id,DWORD pid,size_t slot,double ram,double cpu,double disk,double net,
                DWORD parent,DWORD threads,bool vm){
        if(rows.size()>1)rows+=',';
        rows+='[';
        // A birth stamp can exceed Number.MAX_SAFE_INTEGER. Keep every
        // digit, and use the JSON library for any unfamiliar ID format.
        if(id.find_first_not_of("p0123456789-")==string::npos){
            rows+='"';rows+=id;rows+='"';
        }else rows+=J(id).dump(-1,' ',false,J::error_handler_t::replace);
        if(ids&&!id.empty()&&!id.ends_with("-0"))ids->insert(std::move(id));
        rows+=',';number(pid);rows+=',';number(slot);
        value(ram);value(cpu);
        if(disk>=0||net>=0||parent||threads||vm){value(disk);value(net);}
        if(parent||threads||vm){rows+=',';number(parent);}
        if(threads||vm){rows+=',';number(threads);}
        if(vm)rows+=",true";
        rows+=']';
    }
    void finish(){rows+=']';complete=true;}
    bool ready()const{return complete;}
    J snapshot()const{return J::parse(rows);}
    wstring message(const J& metrics)const{
        if(!complete||!metrics.is_object()||metrics.empty()||metrics.contains("rows"))
            throw std::logic_error("Invalid process frame");
        auto header=metrics.dump(-1,' ',false,J::error_handler_t::replace);
        header.pop_back(); // the metrics object is nonempty
        string wire;
        wire.reserve(header.size()+rows.size()+32);
        wire+=R"({"metrics":)";wire+=header;wire+=R"(,"rows":)";wire+=rows;wire+="}}";
        return wide(wire);
    }
};
