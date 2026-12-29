// Included from pulse.cpp. Keep the WebView, resume screen and taskbar in sync.
// Read theme values only at startup and when appearance changes, never per frame.
struct Appearance {
    enum Choice { System, Light, Dark };
    Choice choice=System;
    bool osLight=true,osGlass=true,osMotion=true,glass=true,motion=true,contrast=false;
    bool light() const {return choice==Light||(choice==System&&osLight);}
    bool operator==(const Appearance&) const=default;
    COLORREF base() const {return contrast?GetSysColor(COLOR_WINDOW):light()?RGB(234,243,251):RGB(19,27,37);}
    COLORREF color(COLORREF original,bool text=false) const {
        if(contrast)return GetSysColor(text?COLOR_WINDOWTEXT:COLOR_WINDOW);
        if(original==white)return light()?RGB(16,38,68):RGB(239,246,255);
        if(original==muted)return light()?RGB(72,97,124):RGB(173,192,214);
        if(original==blue)return light()?RGB(6,93,185):RGB(122,204,255);
        if(original==mint)return light()?RGB(8,114,82):RGB(102,220,175);
        if(original==teal)return light()?RGB(104,69,193):RGB(195,176,255);
        if(original==orange)return light()?RGB(147,80,6):RGB(255,210,135);
        if(original==navy||original==paper)return light()?RGB(247,251,255):RGB(28,39,54);
        if(original==card||original==faint)return light()?RGB(224,239,253):RGB(42,59,80);
        if(light()&&GetRValue(original)==GetBValue(original)&&GetBValue(original)==GetGValue(original)){
            if(text)return RGB(26,53,79);
            if(GetRValue(original)<90)return RGB(194,219,243);
        }
        return original;
    }
    static Appearance from(const dashboard::J& prefs){
        Appearance a;
        auto get=[](const wchar_t* name){
            DWORD v=1,bytes=sizeof(v);
            return RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                name,RRF_RT_REG_DWORD,nullptr,&v,&bytes)!=ERROR_SUCCESS||v!=0;
        };
        HIGHCONTRASTW hc{};hc.cbSize=sizeof(hc);
        a.contrast=SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0)&&(hc.dwFlags&HCF_HIGHCONTRASTON);
        a.osLight=get(L"AppsUseLightTheme");
        BOOL animate=TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animate,0);
        const auto equals=[&](const char* keyName,const dashboard::J& value){return prefs.contains(keyName)&&prefs.at(keyName)==value;};
        a.choice=equals("theme","light")?Light:equals("theme","dark")?Dark:System;
        a.osGlass=!a.contrast&&get(L"EnableTransparency");
        a.osMotion=!a.contrast&&animate;
        a.glass=a.osGlass&&!equals("glass",false);
        a.motion=a.osMotion&&!equals("animate",false);
        return a;
    }
    std::wstring attributes() const {
        std::wstring result=light()?L" data-tone=\"light\"":L" data-tone=\"dark\"";
        if(!glass)result+=L" data-flat";
        if(!motion)result+=L" data-still";
        return result;
    }
    void applyController(ICoreWebView2Controller* target) const {
        Microsoft::WRL::ComPtr<ICoreWebView2Controller2> ctrl;
        if(!target||FAILED(target->QueryInterface(IID_PPV_ARGS(&ctrl))))return;
        auto bg=base();
        ctrl->put_DefaultBackgroundColor({255,GetRValue(bg),GetGValue(bg),GetBValue(bg)});
    }
    void frame(HWND target)const{
        if(!target)return;
        BOOL dark=!light();
        DwmSetWindowAttribute(target,20,&dark,sizeof(dark));
        COLORREF bg=base();DwmSetWindowAttribute(target,35,&bg,sizeof(bg));
    }
};
Appearance appearance;
void updateAppearance(const dashboard::J&);
