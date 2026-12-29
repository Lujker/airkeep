    // Included inside Review. A capability refers to one immutable rendering,
    // never to an arbitrary URL or a command supplied by the MCP client.
    bool moving()const{return journey&&active()&&link.data->gate==2;}
    string waypoint(const J& row)const{
        return kind=="browser"?row.at("target").at("route").get<string>():row.at("local").get<string>();
    }
    J autoItems()const{
        J entries=J::array();
        std::map<wstring,unsigned> names;
        auto canonical=[](const J& item){
            auto s=wide(item.at("label"));
            std::erase(s,L' ');
            for(auto& c:s){
                if(c>=L'A'&&c<=L'Z')c+=32;
                if(c>=L'А'&&c<=L'Я')c+=32;
                if(c==L'Ё')c=L'ё';
            }
            return s;
        };
        std::vector<const J*> ordered(offered.size());
        for(auto& row:offered){
            ++names[canonical(row.at("display"))];
            ordered.at(row.at("order").get<size_t>())=&row;
        }
        for(size_t i=0;i<ordered.size();++i){
            const auto& row=*ordered[i];
            J item=row.at("display");
            auto role=item.at("role").get<string>();
            bool section=role=="link"||role=="tab";
            auto label=item.at("label").get<string>();
            if(section){
                if(label.empty()||names.at(canonical(item))>1||trail.size()>=8||
                    visited.contains(waypoint(row)))continue;
                item["actions"]=J::array({"visit"});
            }else if(label.empty()){
                // Never substitute raw local selectors for unavailable labels.
                item["label"]=role+" "+std::to_string(i+1);
            }else if(names.at(canonical(item))>1)continue;
            entries.push_back(std::move(item));
        }
        return entries;
    }
    J autoScreen(){
        auto entries=autoItems();
        require(!entries.empty());
        return {{"session",visible.at("session")},{"source",kind},{"canPropose",visible.at("canPropose")},
            {"journey",true},{"limited",limited},{"screen",newId()},{"trail",trail},{"remainingVisits",8-trail.size()},
            {"elements",std::move(entries)}};
    }
    J journeyMessage(const string& op,const string& code)const{
        return {{"op",op},{"code",code},{"batch",batch},{"trail",trail},{"items",visible.at("elements")},
                {"limited",limited},{"journey",true}};
    }
    J beginJourney(const J& input,const J& actor,int minutes){
        require(actor.value("navigate",false)&&!boundary.empty()&&!input.contains("elements"));
        const bool site=kind=="browser";
        auto text=wstring(tr(L"Allow temporary navigation?",L"Разрешить временные переходы?"))+L"\n\n"+
            wide(actor.at("name"))+L" · "+to_wstring(minutes)+tr(L" min",L" мин")+L" · "+boundary+
            (site?tr(L"\n\nFollow up to 8 supported links within this origin in the private browser.",
                     L"\n\nДо 8 переходов по доступным ссылкам в пределах этого сайта в приватном браузере."):
                  tr(L"\n\nSelect up to 8 supported tabs in this window. This changes the visible tab.",
                     L"\n\nДо 8 переходов по поддерживаемым вкладкам этого окна. Видимая вкладка будет меняться."))+
            tr(L"\nThe agent receives short control labels and roles on each screen. Labels might contain private information. Navigation may change state. No input, command buttons, screenshots or field values.",
               L"\nНа каждом экране агент увидит короткие подписи и типы элементов. В подписях возможны личные сведения. Переходы могут менять состояние. Без ввода, нажатия командных кнопок, снимков и значений полей.")+
            (actor.at("propose")==true?tr(L"\nOne draft for review. You decide whether to save it.",L"\nОдин черновик на проверку. Сохранение решаете вы."):
                tr(L"\nNo draft permission.",L"\nБез права создавать черновики."));
        require(approve(text));
        require(owner(actor.at("id"))==actor);
        client=actor.at("id");revision=actor.at("revision");
        journey=true;trail=route=J::array();
        visible={{"session",newId()},{"canPropose",actor.at("propose")}};
        try{
            visible=autoScreen();
            link.attach(revision,true);
            encode(link.data->snapshot,visible);
            auto now=GetTickCount64();
            link.data->until=now+minutes*60000ULL;
            permit=std::make_shared<std::atomic_bool>(true);
            InterlockedExchange64(&link.data->heartbeat,now);
            InterlockedExchange(&link.data->open,1);
        }catch(...){clear();throw;}
        J reply=journeyMessage("shareStudy","ok");reply["seconds"]=minutes*60;
        return reply;
    }
    J moveRequest(ULONGLONG now){
        if(moving()){require(now<moveUntil);return nullptr;}
        if(InterlockedCompareExchange(&link.data->gate,2,1)!=1)return nullptr;
        verify(now,true);
        require(!link.data->offered&&pending.is_null()&&draft.is_null()&&link.data->reads>0);
        const auto request=decode(link.data->request);
        pending=destination(visible,request);
        const auto& offeredRow=offered.at(pending.at("id").get<string>());
        require(!visited.contains(waypoint(offeredRow)));
        moveUntil=std::min(link.data->until,now+12000ULL);
        return {{"op","visit"},{"target",offeredRow.at("target")},{"label",pending.at("label")}};
    }
    // A worker has no reference to the editor. It rechecks the owner and
    // the clock immediately before navigation and honours cancellation.
    auto authorizeMove()const{
        require(moving());
        return [stop=permit,until=moveUntil,id=client,version=revision]{
            if(!stop||!*stop||GetTickCount64()>=until)return false;
            try{return owner(id).at("revision")==version&&*stop&&GetTickCount64()<until;}
            catch(...){return false;}
        };
    }
    void advance(unsigned version=0){
        verify(GetTickCount64(),true);
        require(moving()&&pending.is_object()&&GetTickCount64()<moveUntil);
        const auto& offeredRow=offered.at(pending.at("id").get<string>());
        auto dst=offeredRow.at("target");
        require(visited.insert(waypoint(offeredRow)).second);
        const string op=kind=="browser"?"navigate":"tab";
        dst["op"]=op;dst["label"]=pending.at("label");
        route.push_back(std::move(dst));
        trail.push_back({{"id",pending.at("id")},{"label",pending.at("label")},{"role",pending.at("role")},{"op",op}});
        epoch=version;offered=J::object();
        pending=nullptr;seen=false;
    }
    J publishScreen(bool clipped){
        limited=clipped;
        require(moving());
        visible=autoScreen();
        encode(link.data->snapshot,visible);
        verify(GetTickCount64(),true);
        InterlockedExchange(&link.data->reads,0);
        InterlockedExchange(&link.data->gate,0);
        return journeyMessage("studyUpdate","screen");
    }
