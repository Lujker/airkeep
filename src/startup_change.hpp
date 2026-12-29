// Called after permission checks and manual confirmation. Failing the second write
// must not leave a service on Automatic or undo somebody else's later change.
template<class State,class SetMode,class SetDelay>
DWORD updateStartMode(DWORD before,bool wasDeferred,DWORD after,bool deferred,
                      State state,SetMode setMode,SetDelay setDelay){
    if(before<2||before>4||after<2||after>4||(after!=2&&deferred))return ERROR_INVALID_PARAMETER;
    auto [oldMode,oldDelay]=state();
    if(oldMode!=before||(before==2&&oldDelay!=wasDeferred))return ERROR_REVISION_MISMATCH;
    if(before!=after){
        if(auto error=setMode(after))return error;
    }
    if(after==2){
        if(auto error=setDelay(deferred)){
            if(before!=after){
                auto [mode,currentDelay]=state();
                if(mode!=after||currentDelay!=oldDelay||setMode(before)||state().first!=before)return ERROR_PARTIAL_COPY;
            }
            return error;
        }
    }
    auto [nextMode,nextDelay]=state();
    return nextMode==after&&(after!=2||nextDelay==deferred)?ERROR_SUCCESS:ERROR_REVISION_MISMATCH;
}
inline DWORD setServiceStart(SC_HANDLE service,DWORD before,bool wasDeferred,DWORD after,bool deferred){
    auto read=[&]()->std::pair<DWORD,bool>{
        alignas(QUERY_SERVICE_CONFIGW) BYTE buffer[8192]{};DWORD len{};
        auto cfg=reinterpret_cast<QUERY_SERVICE_CONFIGW*>(buffer);
        SERVICE_DELAYED_AUTO_START_INFO delay{};
        if(!QueryServiceConfigW(service,cfg,sizeof(buffer),&len)||
           !QueryServiceConfig2W(service,SERVICE_CONFIG_DELAYED_AUTO_START_INFO,reinterpret_cast<BYTE*>(&delay),sizeof(delay),&len))return {};
        return {cfg->dwStartType,delay.fDelayedAutostart!=FALSE};
    };
    return updateStartMode(before,wasDeferred,after,deferred,read,[&](DWORD mode)->DWORD{
        return ChangeServiceConfigW(service,SERVICE_NO_CHANGE,mode,SERVICE_NO_CHANGE,nullptr,nullptr,nullptr,
                                    nullptr,nullptr,nullptr,nullptr)?ERROR_SUCCESS:GetLastError();
    },[&](bool on)->DWORD{
        SERVICE_DELAYED_AUTO_START_INFO value{on?TRUE:FALSE};
        return ChangeServiceConfig2W(service,SERVICE_CONFIG_DELAYED_AUTO_START_INFO,&value)?ERROR_SUCCESS:GetLastError();
    });
}
