// Prepared by the existing sampling worker. Keep the JSON tree and image
// dictionary out of the window's message loop. Only the UI thread touches
// the WebView, decides whether the frame is current and updates history.
struct DashboardFrame {
    int page=-1;
    uint64_t generation{};
    graphs::Point point{};
    std::wstring message;
    Sampler::IconKeys icons;
    using Ids=std::set<std::string>;
    std::optional<Ids> ids;
    static DashboardFrame encode(J data,int destination=-1,uint64_t serial=0,bool trackProcesses=false){
        DashboardFrame packet;
        packet.point=graphs::capture(data,graphs::now());
        if(destination<0)return packet;
        packet.page=destination;
        packet.generation=serial;
        if(destination==1){
            auto keys=data.find("iconKeys");
            if(keys!=data.end()){
                keys->get_to(packet.icons);
                data.erase(keys);
            }
            if(trackProcesses&&!data.value("processScanFailed",false)){
                auto list=data.find("rows");
                if(list!=data.end()&&list->is_array()){
                    auto& identities=packet.ids.emplace();
                    for(const auto& row:*list){
                        auto id=row.value("id","");
                        if(!id.empty()&&!id.ends_with("-0"))identities.insert(std::move(id));
                    }
                }
            }
        }
        data["view"]=destination;
        J body;
        body["metrics"]=std::move(data);
        packet.message=dump(body);
        return packet;
    }
};
