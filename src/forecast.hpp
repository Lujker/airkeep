// Pure dry run shared by Studio and MCP. No system probes, commands or delivery.
// The public trace contains locations, abstract outcomes and model time only.
// The trusted local inspector can additionally request masked per-step values.
struct Forecast {
    J trace=J::array(),frames=J::array(),notes=J::array(),inputs=J::object();
    int cpu=35,memory=70,freeMiB=-1,diskMiB=-1,target=-1;
    std::optional<bool> online,portReady;
    string outcome="ok",targetPath;
    bool cancelled=false,truncated=false,local=false,hit=false;
    int seconds=0;
    void note(const string& loc,const char* code){
        if(notes.size()<128)notes.push_back(J::array({loc,code}));
    }
    static bool validTarget(const J& graph,const string& path){
        if(path.empty()||path.size()>48||path.back()=='/'||path.find_first_not_of("/0123456789")!=string::npos)return false;
        size_t pos=0;
        auto consume=[&](size_t max)->size_t{
            auto end=path.find('/',pos);
            if(end==string::npos)end=path.size();
            if(end==pos||end-pos>2||path[pos]=='0')return 0;
            auto id=size_t(std::stoi(path.substr(pos,end-pos)));
            pos=end+1;
            return id<=max?id:0;
        };
        const J* part=&graph;
        for(int depth=0;depth<=4;++depth){
            auto& nodes=part->at("graph");
            auto id=consume(nodes.size());if(!id)return false;
            if(pos>path.size())return true;
            auto& node=nodes.at(id-1);
            string type=node.at("kind");
            if(!flow::graphOps::group(type))return false;
            if(type=="repeat"&&!consume(node.at("loops").get<size_t>()))return false;
            auto& lanes=node.at("parts");
            size_t lane=type=="parallel"?consume(lanes.size()):1;
            if(!lane||pos>=path.size())return false;
            part=&lanes.at(lane-1);
        }
        return false;
    }
    static bool validInputs(const J& graph,const J& samples){
        if(!samples.is_object()||samples.size()>64)return false;
        if(samples.empty())return true;
        size_t found=0;
        auto check=[&](auto& self,const J& part)->bool{
            for(auto& step:part.at("graph")){
                if(flow::graphOps::group(step.at("kind"))){
                    for(auto& lane:step.at("parts"))if(!self(self,lane))return false;
                }else if(step.at("kind")=="probe"){
                    const auto field=step.at("out").get<string>();
                    if(!samples.contains(field))continue;
                    const string sensor=step.at("sensor");
                    // Literals come from the component and cannot be silently overridden.
                    if(sensor=="number"||sensor=="bool")return false;
                    auto& v=samples.at(field);++found;
                    if(v.is_null())continue;
                    if(!flow::graphOps::numeric(sensor)){
                        if(!v.is_boolean())return false;
                    }else{
                        const int maximum=sensor=="hour"?23:flow::graphOps::oneOf(sensor,{"cpu","memory","battery"})?100:1000000000;
                        if(!modes::integer(v,0,maximum))return false;
                    }
                }
            }
            return true;
        };
        return check(check,graph)&&found==samples.size();
    }
    bool walk(const J& graph,J& vars,const string& prefix,int cutoff=INT_MAX){
        using namespace flow;
        int idx=graph.at("startAt");
        auto& nodes=graph.at("graph");
        for(size_t count=0;idx>=0&&count<nodes.size();++count){
            if(truncated||cancelled)return false;
            auto& x=nodes.at(idx);
            string kind=x.at("kind");
            string loc=prefix+std::to_string(idx+1);
            const int began=seconds;
            auto mark=[&](const char* code,int next=-1){
                if(trace.size()>=256){truncated=true;return;}
                trace.push_back(J::array({loc,code,seconds}));
                if(local){
                    auto frame=J{{"begin",began},{"values",graphOps::visibleVars(vars)}};
                    if(next>=0)frame["next"]=prefix+std::to_string(next+1);
                    frames.push_back(std::move(frame));
                }
            };
            if(x.at("on")==false){idx=x.at("okTo");mark("disabled",idx);continue;}
            const bool overrideStep=loc==targetPath||(prefix.empty()&&idx==target);
            if(overrideStep)hit=true;
            if(overrideStep&&outcome=="cancel"){cancelled=true;mark("cancelled");return false;}
            const int start=seconds+x.at("delay").get<int>();
            if(start>cutoff){seconds=cutoff;mark("timeout");return false;}
            const int until=std::min(cutoff,start+x.at("timeout").get<int>());
            seconds=start;
            if(x.at("delay")!=0||x.at("gate")!="time")mark("wait");
            bool ok=true,branch=kind=="branch",assumed=false,blocked=false,missing=false;
            const auto& gate=x.at("gate");
            const auto limit=x.at("limit").get<int>();
            if((gate=="ram"&&freeMiB<0)||(gate=="net"&&!online)||(gate=="port"&&!portReady))note(loc,"gate_assumed");
            const bool closed=(gate=="cpu"&&cpu>limit)||(gate=="ram"&&freeMiB>=0&&freeMiB<limit)||
                (gate=="net"&&online&&!online.value())||(gate=="port"&&portReady&&!portReady.value());
            if((overrideStep&&outcome=="timeout")||closed){
                if(closed)note(loc,"gate_closed");
                seconds=until;ok=false;
            }else if(overrideStep&&outcome=="fail")ok=false;
            else if(graphOps::group(kind)){
                const auto initialVars=vars;
                int longest=seconds;
                const int passes=kind=="repeat"?x.at("loops").get<int>():1;
                for(int pass=0;pass<passes&&ok;++pass){
                    if(pass)seconds+=x.at("interval").get<int>();
                    int k=0;
                    for(auto& child:x.at("parts")){
                        if(kind=="parallel")seconds=start;
                        J partVars=initialVars;
                        int index=kind=="parallel"?++k:pass+1;
                        auto path=kind=="sub"?loc+"/":loc+"/"+std::to_string(index)+"/";
                        if(!walk(child,partVars,path,until))ok=false;
                        if(cancelled||truncated)return false;
                        // As in the runtime, each repeat starts with the original
                        // inputs. A failed later pass cannot leak older outputs.
                        if(kind!="parallel")vars=std::move(partVars);
                        else for(auto& [label,v]:partVars.items())if(!initialVars.contains(label))vars[label]=v;
                        longest=std::max(longest,seconds);
                    }
                }
                seconds=longest;
            }else if(kind=="probe"){
                auto sensor=x.at("sensor").get<string>();
                auto field=x.at("out").get<string>();
                if(inputs.contains(field)){
                    if(inputs.at(field).is_null()){vars.erase(field);missing=true;ok=false;}
                    else vars[field]=inputs.at(field);
                }
                else if(sensor=="cpu"||sensor=="memory")vars[field]=sensor=="cpu"?cpu:memory;
                else if(sensor=="free"&&freeMiB>=0)vars[field]=freeMiB;
                else if(sensor=="disk"&&diskMiB>=0)vars[field]=diskMiB;
                else if(sensor=="online"&&online)vars[field]=online.value();
                else if(sensor=="tcp"&&portReady)vars[field]=portReady.value();
                else if(sensor=="number"||sensor=="bool")vars[field]=x.at("value");
                else {assumed=true;note(loc,"probe_assumed");vars[field]=graphOps::numeric(sensor)?J(0):J(true);}
            }else if(kind=="compare"||kind=="logic"||branch){
                auto run=std::make_shared<graphOps::Session>();
                ok=graphOps::evaluate(x,vars,run,loc);
                if(branch&&!ok&&!vars.contains(x.at("arg").get<string>())){mark("missing");return false;}
            }else if(kind!="log"&&kind!="wait"){
                assumed=true;
                if(connections::handles(kind)){
                    try{connections::authorize(x);}catch(...){blocked=true;ok=false;}
                }
                if(ok&&x.contains("out")&&!x.at("out").empty()){
                    int expected=x.value("expect",0);
                    vars[x.at("out").get<string>()]=(kind=="http"&&x.value("pointer","").empty())?(expected?expected:200):0;
                }
            }
            if(kind=="http"&&x.value("retries",0)>0)note(loc,"retry_policy");
            if(seconds>until){seconds=until;ok=false;}
            const bool timedOut=!ok&&seconds>=until;
            if(branch&&overrideStep&&outcome!="ok"){mark(timedOut?"timeout":"failed");return false;}
            if(branch&&timedOut){mark("timeout");return false;}
            idx=ok?x.at("okTo").get<int>():x.value("failTo",-1);
            mark(branch?(ok?"yes":"no"):ok?(assumed?"assumed":"ok"):timedOut?"timeout":blocked?"blocked":missing?"missing":"failed",idx);
            if(!ok&&!branch&&idx<0)return false;
        }
        return idx<0&&!truncated;
    }
    J simulate(const J& candidate,const J& options,bool localReport=false){
        *this=Forecast{};
        local=localReport;
        auto graph=wiredCopy(candidate);
        require(flow::validChain(graph)&&options.is_object());
        for(auto& [k,v]:options.items()){
            if(k=="outcome"){outcome=v.get<string>();require(flow::graphOps::oneOf(outcome,{"ok","fail","timeout","cancel"}));}
            else if(k=="target"){require(modes::integer(v,0,int(graph.at("graph").size())-1));target=v;}
            else if(k=="targetPath"){targetPath=v.get<string>();require(validTarget(graph,targetPath));}
            else if(k=="inputs"){require(validInputs(graph,v));inputs=v;}
            else if(k=="online"||k=="portReady"){require(v.is_boolean());(k=="online"?online:portReady)=v.get<bool>();}
            else if(k=="diskMiB"){require(modes::integer(v,0,1000000000));diskMiB=v;}
            else if(k=="freeMiB"){require(modes::integer(v,0,1000000000));freeMiB=v;}
            else if(k=="cpu"||k=="memory"){require(modes::integer(v,0,100));(k=="cpu"?cpu:memory)=v;}
            else require(false);
        }
        require(target<0||targetPath.empty());
        if(outcome!="ok")require(target>=0||!targetPath.empty());
        J vars=J::object();
        bool ok=walk(graph,vars,"");
        if(outcome!="ok"&&!hit)note(target<0?targetPath:std::to_string(target+1),"not_visited");
        J resultData={{"ok",ok&&!truncated},{"cancelled",cancelled},{"truncated",truncated},{"trace",std::move(trace)},
            {"seconds",seconds},{"executed",false},{"notes",std::move(notes)}};
        if(local){
            resultData["variables"]=flow::graphOps::visibleVars(vars);
            resultData["frames"]=std::move(frames);
        }
        return resultData;
    }
};
