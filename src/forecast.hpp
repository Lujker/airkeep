// Pure dry run, shared by Studio and MCP. No system probes, commands or delivery.
// Report numeric locations, abstract outcomes and durations only.
struct Forecast {
    J trace=J::array();
    int cpu=35,memory=70,freeMiB=-1,target=-1;
    std::optional<bool> online;
    string outcome="ok";
    bool cancelled=false,truncated=false;
    int seconds=0;
    void append(const string& path,const string& code){
        if(trace.size()<256)trace.push_back(J::array({path,code,seconds}));
        else truncated=true;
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
            if(x.at("on")==false){append(loc,"disabled");idx=x.at("okTo");continue;}
            const bool overrideStep=prefix.empty()&&idx==target;
            if(overrideStep&&outcome=="cancel"){cancelled=true;append(loc,"cancelled");return false;}
            const int start=seconds+x.at("delay").get<int>();
            if(start>cutoff){seconds=cutoff;append(loc,"timeout");return false;}
            const int until=std::min(cutoff,start+x.at("timeout").get<int>());
            seconds=start;
            if(x.at("delay")!=0||x.at("gate")!="time")append(loc,"wait");
            bool ok=true,branch=kind=="branch",assumed=false,blocked=false;
            const auto& gate=x.at("gate");
            const auto limit=x.at("limit").get<int>();
            bool closed=(gate=="cpu"&&cpu>limit)||(gate=="ram"&&freeMiB>=0&&freeMiB<limit)||(gate=="net"&&online&&!online.value());
            if((overrideStep&&outcome=="timeout")||closed){seconds=until;ok=false;}
            else if(overrideStep&&outcome=="fail")ok=false;
            else if(graphOps::group(kind)){
                const auto initialVars=vars;
                int longest=seconds;
                const int passes=kind=="repeat"?x.at("loops").get<int>():1;
                for(int pass=0;pass<passes&&ok;++pass){
                    if(pass)seconds+=x.at("interval").get<int>();
                    int k=0;
                    for(auto& child:x.at("parts")){
                        if(kind=="parallel")seconds=start;
                        J local=initialVars;
                        int index=kind=="parallel"?++k:pass+1;
                        auto path=kind=="sub"?loc+"/":loc+"/"+std::to_string(index)+"/";
                        if(!walk(child,local,path,until))ok=false;
                        if(cancelled||truncated)return false;
                        for(auto& [label,v]:local.items())if(!initialVars.contains(label))vars[label]=v;
                        longest=std::max(longest,seconds);
                    }
                }
                seconds=longest;
            }else if(kind=="probe"){
                auto sensor=x.at("sensor").get<string>();
                auto field=x.at("out").get<string>();
                if(sensor=="cpu"||sensor=="memory")vars[field]=sensor=="cpu"?cpu:memory;
                else if(sensor=="free"&&freeMiB>=0)vars[field]=freeMiB;
                else if(sensor=="online"&&online)vars[field]=online.value();
                else if(sensor=="number"||sensor=="bool")vars[field]=x.at("value");
                else {assumed=true;vars[field]=graphOps::numeric(sensor)?J(0):J(true);}
            }else if(kind=="compare"||kind=="logic"||branch){
                auto run=std::make_shared<graphOps::Session>();
                ok=graphOps::evaluate(x,vars,run,loc);
                if(branch&&!ok&&!vars.contains(x.at("arg").get<string>())){append(loc,"missing");return false;}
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
            if(seconds>until){seconds=until;ok=false;}
            const bool timedOut=!ok&&seconds>=until;
            if(branch&&overrideStep&&outcome!="ok"){append(loc,timedOut?"timeout":"failed");return false;}
            if(branch&&timedOut){append(loc,"timeout");return false;}
            append(loc,branch?(ok?"yes":"no"):ok?(assumed?"assumed":"ok"):timedOut?"timeout":blocked?"blocked":"failed");
            idx=ok?x.at("okTo").get<int>():x.value("failTo",-1);
            if(!ok&&!branch&&idx<0)return false;
        }
        return idx<0;
    }
    J simulate(const J& candidate,const J& options,bool localReport=false){
        auto graph=wiredCopy(candidate);
        require(flow::validChain(graph)&&options.is_object());
        for(auto& [k,v]:options.items()){
            if(k=="outcome"){outcome=v.get<string>();require(flow::graphOps::oneOf(outcome,{"ok","fail","timeout","cancel"}));}
            else if(k=="target"){require(modes::integer(v,0,int(graph.at("graph").size())-1));target=v;}
            else if(k=="online"){require(v.is_boolean());online=v.get<bool>();}
            else if(k=="freeMiB"){require(modes::integer(v,0,1000000000));freeMiB=v;}
            else if(k=="cpu"||k=="memory"){require(modes::integer(v,0,100));(k=="cpu"?cpu:memory)=v;}
            else require(false);
        }
        if(outcome!="ok")require(target>=0);
        J vars=J::object();
        bool ok=walk(graph,vars,"");
        J resultData={{"ok",ok},{"cancelled",cancelled},{"truncated",truncated},{"trace",trace},{"seconds",seconds},{"executed",false}};
        if(localReport)resultData["variables"]=flow::graphOps::visibleVars(vars);
        return resultData;
    }
};
