        {
            auto original=net::records();
            auto localSeed=original;
            localSeed.at(savedId)["controls"][0]["delay"]=2;
            localSeed.at(savedId)["controls"][0]["match"]="Period";
            assert(desk::vault::put(net::dbKey,localSeed));
            net::setup::Repairs fix;
            auto consent=[&](auto task){
                try{task();assert(false);}catch(const desk::Prompt& q){
                    assert(q.text.find(L"local-only")==std::wstring::npos);
                    desk::accepted=q.text;
                }
                return task();
            };
            J scan={{"id",savedId},{"actions",J::array({itemId,itemId})}};
            consent([&]{return fix.load(scan);});
            auto legacy=fix;
            legacy.before.at("controls")[0].erase("match");
            auto fallback=legacy.request().actions.front();
            assert(fallback.match.empty()&&!fallback.repairHint.empty()&&fallback.input.empty());
            auto req=fix.request();
            assert(req.actions.size()==2&&req.actions.front().input.empty()&&req.actions.front().match=="Period");
            namespace ui=pulse::interactive;
            ui::Finding hit{"suggest","select[id=\"periodV2\"]","Period"};
            ui::Audit ready{"ok",{hit,hit}};
            auto repairSheet=fix.show(ready);
            assert(repairSheet.dump().find("local-only")==std::string::npos&&repairSheet.at("entries")[0].at("now")=="periodV2");
            J pick={{"batch",repairSheet.at("batch")},{"selected",J::array({itemId})},{"selector","#invalid"}};
            consent([&]{return fix.choose(pick);});
            auto other=ready;other.steps[1].selector="#replaced";
            try{fix.replace(other);assert(false);}catch(...){}
            assert(net::records()==localSeed);
            auto copy=localSeed;copy.at(savedId)["label"]="Changed";
            assert(desk::vault::put(net::dbKey,copy));
            try{fix.replace(ready);assert(false);}catch(...){}
            assert(net::records()==copy&&desk::vault::put(net::dbKey,localSeed));
            auto result=fix.replace(ready);
            assert(result.at("undo")==true&&net::catalog(true).empty());
            const auto revised=net::records();
            const auto& revisedItem=net::control(revised.at(savedId),itemId);
            assert(revisedItem.at("selector")==hit.selector&&revisedItem.at("input")=="local-only"&&revisedItem.at("delay")==2&&
                revisedItem.at("op")=="select"&&revisedItem.at("agentHidden")==true&&revisedItem.at("repaired")==true);
            assert(net::catalog().dump().find("periodV2")==std::string::npos);
            try{fix.choose(pick);assert(false);}catch(...){}
            consent([&]{return fix.load(scan);});
            auto ok=fix.show({"ok",{{"ready"},{"ready"}}});
            assert(ok.at("undo")==true);
            consent([&]{return fix.undo({{"batch",ok.at("batch")}});});
            assert(net::records()==localSeed&&!fix.undoable()&&desk::vault::put(net::dbKey,original));
            std::cout<<"Rebinding uses only rechecked local targets, preserves inputs, timing and IDs, revokes agent grants, rejects stale choices and supports undo"<<std::endl;
        }
