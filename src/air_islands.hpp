// Opt-in floating control. No Explorer registration, hooks, work-area or Start
// replacement. Off is the default even when importing an earlier widget layout.
namespace islands {
using dashboard::J;
using airrow::Frame;
constexpr auto key=L"Airkeep.Bar.v1";
struct DisplayArea {RECT work;bool primary;wstring id;};
std::vector<DisplayArea> displays;
struct App {
    HWND h{};DWORD pid{};ULONGLONG born{};wchar_t initial{};
    bool operator==(const App&)const=default;
};
std::vector<App> windows;
struct View {
    int cpu{},ram{},guests{},unread{},waiting{},percentDone{-1},activeZone{airrow::None};
    bool working{},language{},quiet{},important{},privateView{};
    wstring task;
    bool operator==(const View&)const=default;
} model;
Frame geometry;
int hover=airrow::None,cursor=airrow::None,pressed=airrow::None;
bool usingKeys{},registered{},stale{};
ULONGLONG nextScanAt{},nextLayoutAt{},deniedUntil{};
HWND previous{};
wstring preferred;
RECT origin{};
void redraw();
void hide();
void fold(){
    if(desk::fly::onBar)desk::fly::hide(true);
}
void bind(){
    if(registered)UnregisterHotKey(panel,shortcut);
    registered=false;conflict=false;
    if(enabled&&shortcutEnabled){
        registered=!!RegisterHotKey(panel,shortcut,MOD_NOREPEAT|MOD_CONTROL|MOD_ALT,'B');
        conflict=!registered;
    }
}
BOOL CALLBACK displayArea(HMONITOR displayHandle,HDC,LPRECT,LPARAM value){
    auto& out=*reinterpret_cast<std::vector<DisplayArea>*>(value);
    MONITORINFOEXW m{};m.cbSize=sizeof(m);
    if(GetMonitorInfoW(displayHandle,&m)&&!IsRectEmpty(&m.rcWork))
        out.push_back({m.rcWork,!!(m.dwFlags&MONITORINFOF_PRIMARY),m.szDevice});
    return out.size()<20;
}
void refreshScreens(){
    std::vector<DisplayArea> out;
    EnumDisplayMonitors(nullptr,nullptr,displayArea,reinterpret_cast<LPARAM>(&out));
    std::sort(out.begin(),out.end(),[](auto& a,auto& b){
        return a.primary!=b.primary?a.primary>b.primary:a.id<b.id;
    });
    displays=std::move(out);displayIndex=0;
    for(size_t i=0;i<displays.size();++i)if(displays[i].id==preferred)displayIndex=int(i)+1;
    nextLayoutAt=GetTickCount64()+6000;
}
J options(){
    auto list=J::array();
    for(auto& d:displays)list.push_back({{"width",d.work.right-d.work.left},{"height",d.work.bottom-d.work.top},{"primary",d.primary}});
    return {{"enabled",enabled},{"density",density},{"upper",upper},{"apps",apps},{"order",airrow::orders[order]},
            {"screen",displayIndex},{"screens",std::move(list)},{"fallback",displayIndex==0&&!preferred.empty()},
            {"shortcut",shortcutEnabled},{"conflict",conflict},{"limited",enabled&&stale}};
}
void store(){
    J value={{"on",enabled},{"upper",upper},{"size",density},{"apps",apps},{"order",order},
        {"shortcut",shortcutEnabled},{"screen",dashboard::utf(preferred)}};
    storeText(key,dashboard::dump(value));
}
void init(){
    auto j=dashboard::load(key,J::object());
    enabled=j.contains("on")&&j.at("on")==true;
    shortcutEnabled=j.contains("shortcut")&&j.at("shortcut")==true;
    upper=j.contains("upper")&&j.at("upper")==true;
    apps=!j.contains("apps")||j.at("apps")!=false;
    auto read=[&](const char* name,int cap,int fallback){
        if(!j.contains(name)||!j.at(name).is_number_integer()||j.at(name)<0||j.at(name)>cap)return fallback;
        return j.at(name).get<int>();
    };
    density=read("size",2,1);order=read("order",5,0);
    if(j.contains("screen")&&j.at("screen").is_string()&&j.at("screen").get_ref<const std::string&>().size()<128)
        preferred=dashboard::wide(j.at("screen").get<std::string>());
    refreshScreens();bind();
}
void shutdown(){
    hide();
    if(registered)UnregisterHotKey(panel,shortcut);
    registered=false;
    if(window){auto h=window;window=nullptr;DestroyWindow(h);}
    windows.clear();geometry={};model={};stale=false;nextScanAt=0;
}
void off(){
    enabled=false;shutdown();store();if(desk::primary.ready)desk::sync(false,true);
}
bool set(const std::string& field,int index,int value){
    if(field=="barEnabled")enabled=!enabled;
    else if(field=="barApps")apps=!apps;
    else if(field=="barShortcut")shortcutEnabled=!shortcutEnabled;
    else if(field=="barSize"&&value>=0&&value<=2)density=value;
    else if(field=="barEdge"&&value>=0&&value<=1)upper=value==1;
    else if(field=="barDisplay"&&value>=0&&size_t(value)<=displays.size()){
        displayIndex=value;preferred=value?displays[size_t(value)-1].id:wstring{};
    }
    else if(field=="barMove"&&index>=0&&index<3&&value>=0&&value<3)order=airrow::move(order,index,value);
    else return false;
    store();if(field=="barEnabled"||field=="barShortcut")bind();
    if(!enabled)shutdown();
    else{nextScanAt=0;fold();tick(true);}
    return true;
}
// Activation requires both the original HWND and the same process lifetime.
// Avoid WM_GETTEXT, app titles, document paths, UI automation and window hooks.
bool identify(HWND h,App& out,bool self=false){
    DWORD pid{};
    if(!IsWindowVisible(h)||h==GetShellWindow()||!GetWindowThreadProcessId(h,&pid)||!pid||
       (!self&&pid==GetCurrentProcessId()))return false;
    auto style=GetWindowLongPtrW(h,GWL_EXSTYLE);
    if((style&(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE))||(GetWindow(h,GW_OWNER)&&!(style&WS_EX_APPWINDOW)))return false;
    RECT rect{};
    if(!GetWindowRect(h,&rect)||IsRectEmpty(&rect))return false;
    wchar_t kind[128]{};if(!GetClassNameW(h,kind,128))return false;
    for(auto excluded:{L"Progman",L"WorkerW",L"Shell_TrayWnd",L"Shell_SecondaryTrayWnd",L"Windows.UI.Core.CoreWindow"})
        if(!wcscmp(kind,excluded))return false;
    DWORD cloaked{};
    if(SUCCEEDED(DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloaked,sizeof(cloaked)))&&cloaked)return false;
    Handle proc(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid));
    FILETIME start{},stop{},kernel{},user{};
    if(!proc.value||!GetProcessTimes(proc.value,&start,&stop,&kernel,&user))return false;
    DWORD check{};GetWindowThreadProcessId(h,&check);if(check!=pid)return false;
    out={h,pid,(ULONGLONG(start.dwHighDateTime)<<32)|start.dwLowDateTime,L'?'};
    auto path=dashboard::pathOf(proc.value);
    auto sep=path.find_last_of(L"\\/");
    if(sep!=wstring::npos&&sep+1<path.size()&&std::iswalnum(path[sep+1]))out.initial=wchar_t(std::towupper(path[sep+1]));
    return true;
}
BOOL CALLBACK collect(HWND h,LPARAM value){
    auto& out=*reinterpret_cast<std::vector<App>*>(value);
    App app;if(identify(h,app))out.push_back(app);
    return out.size()<3;
}
bool activate(const App& expected){
    App found;if(!identify(expected.h,found)||found!=expected)return false;
    if(IsIconic(found.h))ShowWindowAsync(found.h,SW_RESTORE);
    // Windows may decline the foreground request. Never override this policy.
    return SetForegroundWindow(found.h)!=FALSE;
}
// Keep only the position, never a private title, pointer into a JSON
// array, or an app handle. The projection stores its timestamp in e[0].
// Changes to the projection bump the feed revision. Expiry, snooze and a
// backwards clock change are independent of new mail.
struct ActivityIndex {
    static constexpr size_t none=size_t(-1);
    size_t index=none,count{};
    unsigned revision{};
    long long checkedAt{},due{};
    bool important{};
    bool refresh(const J& messages,unsigned newRevision,long long now){
        if(revision==newRevision&&messages.size()==count&&now>=checkedAt&&now<due)return false;
        revision=newRevision;count=messages.size();checkedAt=now;due=std::numeric_limits<long long>::max();
        important=false;index=none;
        long long recent=-1;
        for(size_t i=0;i<messages.size();++i){
            const auto& item=messages[i];
            if(!item.is_object()||!item.contains("expires")||!item["expires"].is_number_integer()||
               !item.contains("later")||!item["later"].is_number_integer())continue;
            const auto end=item["expires"].get<long long>();
            if(end<=now)continue;
            due=std::min(due,end);
            const auto later=item["later"].get<long long>();
            if(later>now){due=std::min(due,later);continue;}
            if(item.contains("urgent")&&item["urgent"]==true&&item.contains("read")&&item["read"]==false)
                important=true;
            if(!item.contains("progress")||!item["progress"].is_number_integer()||
               item["progress"]<0||item["progress"]>=100||!item.contains("title")||!item["title"].is_string()||
               !item.contains("e")||!item["e"].is_array()||item["e"].empty()||!item["e"][0].is_number_integer())continue;
            const auto at=item["e"][0].get<long long>();
            if(at>now){due=std::min(due,at);continue;}
            if(at>=recent){recent=at;index=i;}
        }
        return true;
    }
} activityIndex;
View values(bool sampleOnly=false){
    View v;v.cpu=sample.cpu;v.ram=sample.memory;v.guests=inventory.known?inventory.count():-1;
    v.language=russian;v.working=!desk::busy&&desk::working();v.quiet=bell::muted;
    v.unread=bell::unread;v.waiting=bell::waiting;v.privateView=desk::mail::feed.prefs.privateText;
    const auto& messages=desk::letterbox::cached;
    if(desk::mail::feed.prefs.keepMessage(desk::mail::agents)&&!messages.empty()){
        activityIndex.refresh(messages,desk::mail::feed.revision,graphs::now());
        v.important=activityIndex.important;
        if(!v.privateView&&!v.important&&!v.waiting&&activityIndex.index<messages.size()){
            const auto& item=messages[activityIndex.index];
            v.percentDone=item.at("progress").get<int>();
            if(sampleOnly)v.task=tr(L"In progress",L"В работе");
            else{
                v.task=dashboard::wide(item.at("title").get_ref<const std::string&>());
                for(auto& c:v.task)if(c<' '||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069))c=' ';
            }
        }
    }
    if(v.waiting){v.task=wstring(tr(L"Questions",L"Вопросы"))+L" · "+to_wstring(v.waiting);v.percentDone=-1;}
    else if(v.important){v.task=tr(L"Important",L"Важное");v.percentDone=-1;}
    else if(v.task.empty())v.task=v.working?tr(L"Task running",L"Идёт задача"):
        v.quiet?tr(L"Quiet",L"Без звука"):v.unread?tr(L"Inbox",L"Новые"):tr(L"All clear",L"Всё спокойно");
    if(GetTickCount64()<deniedUntil){v.task=tr(L"Unavailable",L"Недоступно");v.percentDone=-1;}
    return v;
}
void draw(Capsules& surface,const Frame& f,const View& currentView,const std::vector<App>& list,int hot,int focusIndex){
    using namespace Gdiplus;
    if(!surface.bits||f.w<=0)return;
    Bitmap image(surface.w,surface.h,surface.w*4,PixelFormat32bppPARGB,static_cast<BYTE*>(surface.bits));
    Graphics g(&image);
    g.ScaleTransform(surface.scale,surface.scale);g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    auto ink=[](COLORREF value,BYTE alpha=255){return Color(alpha,GetRValue(value),GetGValue(value),GetBValue(value));};
    Color base=ink(appearance.color(paper),appearance.glass?242:255);
    Color primary=ink(appearance.color(white,true)),mutedInk=ink(appearance.color(muted,true));
    Color accent=ink(appearance.color(blue,true)),active=ink(appearance.color(card));
    Color attention=ink(appearance.color(orange,true)),positive=ink(appearance.color(mint,true));
    auto rounded=[&](float x,float y,float spanX,float spanY,float r,Color color,bool line=false){
        GraphicsPath path;airShape(path,x,y,spanX,spanY,r);
        if(line){Pen edge(color,1.3f);g.DrawPath(&edge,&path);}
        else{SolidBrush fill(color);g.FillPath(&fill,&path);}
    };
    float h=float(f.h),mid=h*.5f;
    Gdiplus::Font strong(L"Segoe UI",float(12+f.size),FontStyleBold,UnitPixel);
    Gdiplus::Font caption(L"Segoe UI",float(11+f.size),FontStyleRegular,UnitPixel);
    auto text=[&](const wstring& s,float x,float y,float spanX,float spanY,Color color,bool large=false,bool center=false){
        if(spanX<=1)return;
        StringFormat fmt(StringFormat::GenericTypographic());fmt.SetFormatFlags(StringFormatFlagsNoWrap);
        fmt.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);fmt.SetLineAlignment(StringAlignmentCenter);
        fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        SolidBrush brush(color);g.DrawString(s.c_str(),-1,large?&strong:&caption,RectF(x,y,spanX,spanY),&fmt,&brush);
    };
    for(auto group:f.order){
        float x=float(f.left[group]),w=float(f.width[group]);
        rounded(x+.8f,.8f,w-1.6f,h-1.6f,mid-1,base);
        rounded(x+.8f,.8f,w-1.6f,h-1.6f,mid-1,ink(appearance.color(muted,true),appearance.contrast?255:74),true);
        if(appearance.glass&&!appearance.contrast){
            Pen reflection(ink(appearance.color(white,true),appearance.light()?12:18));
            g.DrawLine(&reflection,x+mid,2.f,x+w-mid,2.f);
        }
    }
    for(int k=0;k<8;++k)if(f.len[k]&&(k==hot||k==focusIndex)){
        float x=float(f.x[k]),w=float(f.len[k]);
        rounded(x+4,4,w-8,h-8,mid-4,active);
        if(k==focusIndex||appearance.contrast)rounded(x+4,4,w-8,h-8,mid-4,accent,true);
    }
    for(int n=0;n<=f.count;++n){
        float x=float(f.x[n]),w=float(f.len[n]),len=float(19+3*f.size);
        if(currentView.activeZone==n&&n>0)rounded(x+w*.5f-5.f,h-5.f,10.f,2.5f,1.25f,accent);
        HICON ico{};
        if(n&&size_t(n)<=list.size()&&list[n-1].h){
            auto hWnd=list[n-1].h;
            ico=reinterpret_cast<HICON>(GetClassLongPtrW(hWnd,GCLP_HICON));
            if(!ico)ico=reinterpret_cast<HICON>(GetClassLongPtrW(hWnd,GCLP_HICONSM));
        }
        bool painted=false;
        if(ico){
            Bitmap sprite(ico);
            if(sprite.GetLastStatus()==Ok)painted=g.DrawImage(&sprite,RectF(x+(w-len)*.5f,(h-len)*.5f,len,len))==Ok;
        }
        if(!painted&&!n){
            airMark(g,x+w*.5f,mid,len,accent,ink(appearance.contrast?GetSysColor(COLOR_WINDOWTEXT):RGB(15,159,246)));
            painted=true;
        }
        if(!painted&&n&&size_t(n)<=list.size()&&!list[n-1].h){
            Pen mark(n==1?attention:n==2?accent:positive,1.8f);mark.SetLineJoin(LineJoinRound);
            float cx=x+w*.5f,r=len*.4f;
            if(n==1){
                g.DrawRectangle(&mark,cx-r,mid-r*.55f,r*2.f,1.25f*r);
                g.DrawLine(&mark,cx-r,mid-r*.85f,cx-r*.27f,mid-r*.85f);
            }else if(n==2){
                g.DrawLine(&mark,cx-r*.77f,mid-r*.64f,cx-r*.16f,mid);
                g.DrawLine(&mark,cx-r*.16f,mid,cx-r*.77f,mid+r*.64f);
                g.DrawLine(&mark,cx,mid+r*.64f,cx+r*.85f,mid+r*.64f);
            }else{
                g.DrawEllipse(&mark,cx-r,mid-r,r*2.f,r*1.72f);
                g.DrawLine(&mark,cx-r*.56f,mid+r*.6f,cx-r*.95f,mid+r);
                g.DrawLine(&mark,cx-r*.4f,mid-r*.15f,cx+r*.4f,mid-r*.15f);
            }
            painted=true;
        }
        if(!painted){
            wchar_t c=n&&size_t(n)<=list.size()?list[n-1].initial:L'A';
            rounded(x+(w-len)*.5f,(h-len)*.5f,len,len,6,active);
            text(wstring(1,c),x,0,w,h,n%2?positive:accent,true,true);
        }
    }
    auto num=[](int v)->wstring{return v<0?L"—":to_wstring(v);};
    const auto& v=currentView;
    float x=float(f.x[airrow::Mail]),length=float(f.len[airrow::Mail]);
    auto label=v.unread>99?L"99+":num(v.unread);
    Color state=v.waiting||v.important?attention:v.unread?accent:mutedInk;
    float badge=30+float(f.size);
    rounded(x+7,mid-11,badge,22,11,active);
    if(v.waiting||v.important||appearance.contrast)
        rounded(x+7,mid-11,badge,22,11,state,true);
    text(label,x+7,mid-11,badge,22,state,false,true);
    const auto left=x+badge+12;
    const auto labelWidth=x+length-left-6;
    if(v.percentDone<0)text(v.task,left,0,labelWidth,h,state,true);
    else{
        auto value=num(v.percentDone)+L"%";
        float bound=labelWidth-33;
        text(v.task,left,1,bound,h-7,primary);
        text(value,left+bound,1,33,h-7,accent,false,true);
        rounded(left,h-10,labelWidth-3,3,1.5f,active);
        if(v.percentDone>0)rounded(left,h-10,std::max(3.f,(labelWidth-3)*std::min(v.percentDone,100)*.01f),3,1.5f,accent);
    }
    float guestX=float(f.x[airrow::Guests]);
    Pen rule(ink(appearance.color(muted,true),130));
    g.DrawLine(&rule,guestX,mid-7,guestX,mid+7);
    const float guestWidth=float(f.len[airrow::Guests])-4;
    text(L"WSL "+num(v.guests),guestX,0,guestWidth,h,v.guests>0?positive:mutedInk,false,true);
    if(v.guests>0)rounded(guestX+guestWidth*.5f-6.f,h-7.f,12.f,2.f,1.f,positive);
    for(auto k:{airrow::CPU,airrow::RAM}){
        auto value=k==airrow::CPU?v.cpu:v.ram;
        float start=float(f.x[k]),spanX=float(f.len[k]);
        auto name=k==airrow::CPU?L"CPU":L"RAM";
        auto s=num(value)+(value<0?L"":L"%");
        if(f.size==0){
            text(name,start,1,spanX,mid,mutedInk,false,true);
            text(s,start,mid-2,spanX,mid,value>=90?attention:primary,true,true);
        }else{
            text(name,start+11,0,34,h-5,mutedInk);
            text(s,start+42,0,spanX-48,h-5,value>=90?attention:primary,true,true);
            if(value>=0){
                const float track=spanX-23.f;
                const Color meter=value>=90?attention:k==airrow::CPU?accent:ink(appearance.color(teal,true));
                rounded(start+11.f,h-11.f,track,3.f,1.5f,active);
                if(value>0)rounded(start+11.f,h-11.f,std::max(3.f,track*std::min(value,100)*.01f),3.f,1.5f,meter);
            }
        }
    }
}
struct SampleState {
    View sample;
    Appearance theme;
    int size{},arrangement{};
    bool recent{};
    bool operator==(const SampleState&) const=default;
};
std::optional<SampleState> lastSample;
J preview(bool changesOnly){
    // Use the sanitized snapshot both as the cache key and as the painter
    // input. The preview never imports live app handles or private titles.
    auto v=values(true);
    SampleState state{v,appearance,density,order,apps};
    if(changesOnly&&lastSample==state)return nullptr;
    std::vector<App> fixture;
    if(apps)fixture={{nullptr,0,0,L'F'},{nullptr,0,0,L'T'},{nullptr,0,0,L'M'}};
    auto f=airrow::frame(density,order,int(fixture.size()));
    Capsules surface(144,f.w,false,f.h,false);if(!surface.bits)return nullptr;
    draw(surface,f,v,fixture,airrow::None,airrow::None);
    auto png=dashboard::encodePng(surface.w,surface.h,static_cast<BYTE*>(surface.bits),262144);
    if(png.empty())return nullptr;
    lastSample=std::move(state);
    // Use the native geometry for the five safe in-window destinations.
    // The sample app initials are decorative and never refer to live HWNDs.
    J targets=J::array(),groups=J::array();
    for(auto g:f.order){
        groups.push_back(J::array({f.left[g],f.width[g]}));
        if(g==airrow::Apps)
            targets.push_back(J::array({"home",f.x[airrow::Home],f.len[airrow::Home]}));
        if(g==airrow::Activity){
            targets.push_back(J::array({"inbox",f.x[airrow::Mail],f.len[airrow::Mail]}));
            targets.push_back(J::array({"guests",f.x[airrow::Guests],f.len[airrow::Guests]}));
        }
        if(g==airrow::Resources){
            targets.push_back(J::array({"cpu",f.x[airrow::CPU],f.len[airrow::CPU]}));
            targets.push_back(J::array({"ram",f.x[airrow::RAM],f.len[airrow::RAM]}));
        }
    }
    return {{"width",f.w},{"height",f.h},{"groups",std::move(groups)},{"image",png},{"size",density},{"order",f.order},{"apps",apps},{"targets",std::move(targets)}};
}
// Reuse the artwork during a short hover transition. No app enumeration,
// icon lookup, font creation, notification scan or PNG encoding per frame.
struct Paint {
    std::unique_ptr<Capsules> base,overlay;
    airrow::Hover glow;
    int resolution=0;
    bool scheduled=false;
    static constexpr int timer=2;
    void stop(){
        if(window&&scheduled)KillTimer(window,timer);
        scheduled=false;
    }
    void reset(){
        stop();glow={};base.reset();overlay.reset();resolution=0;
    }
    bool rebuild(){
        if(!base||!overlay||resolution!=dpi||base->w!=MulDiv(geometry.w,dpi,96)||base->h!=MulDiv(geometry.h,dpi,96)){
            reset();
            resolution=dpi;
            base=std::make_unique<Capsules>(dpi,geometry.w,false,geometry.h,false);
            overlay=std::make_unique<Capsules>(dpi,geometry.w,false,geometry.h,false);
            if(!base->bits||!overlay->bits){reset();return false;}
        }else ZeroMemory(base->bits,size_t(base->w)*base->h*4);
        draw(*base,geometry,model,windows,airrow::None,airrow::None);
        return true;
    }
    void paint(ULONGLONG now){
        if(!window||!base||!overlay||!geometry.w){stop();return;}
        glow.select(hover,now,appearance.motion&&!appearance.contrast);
        if(glow.running&&!scheduled){
            scheduled=SetTimer(window,timer,16,nullptr)!=0;
            if(!scheduled)glow.finish();
        }else if(!glow.running)stop();
        if(!usingKeys&&pressed==airrow::None&&hover==airrow::None&&!glow.running){
            base->display(window);return;
        }
        auto& dst=*overlay;
        std::copy_n(static_cast<BYTE*>(base->bits),size_t(dst.w)*dst.h*4,static_cast<BYTE*>(dst.bits));
        {
            using namespace Gdiplus;
            Bitmap image(dst.w,dst.h,dst.w*4,PixelFormat32bppPARGB,static_cast<BYTE*>(dst.bits));
            Graphics g(&image);
            g.ScaleTransform(dst.scale,dst.scale);
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            auto ink=appearance.color(blue,true);
            auto tone=[&](int a){return Color(BYTE(a),GetRValue(ink),GetGValue(ink),GetBValue(ink));};
            for(int i=0;i<airrow::None;++i){
                if(!geometry.len[i])continue;
                const bool keyHere=usingKeys&&cursor==i,held=pressed==i&&hover==i;
                const float strength=keyHere||held?1.f:glow.value[size_t(i)];
                if(strength<.004f)continue;
                const float inset=held?5.f:3.f+(1.f-strength)*2;
                float x=float(geometry.x[i])+inset,y=inset;
                const float w=float(geometry.len[i])-2*inset,h=float(geometry.h)-2*inset;
                GraphicsPath rim;airShape(rim,x,y,w,h,h*.5f);
                if(!appearance.contrast){
                    SolidBrush shade(tone(int((held?38.f:20.f)*strength)));
                    g.FillPath(&shade,&rim);
                }
                const bool focus=keyHere||appearance.contrast;
                Pen border(tone(focus?255:int(117.f*strength)),focus?1.8f:1.f);
                g.DrawPath(&border,&rim);
            }
        }
        dst.display(window);
    }
} paint;
void redraw(){
    if(!window||!geometry.w)return;
    if(paint.rebuild())paint.paint(GetTickCount64());
}
void highlight(){paint.paint(GetTickCount64());}
void hide(){
    fold();paint.reset();origin={};pressed=hover=cursor=airrow::None;usingKeys=false;previous=nullptr;
    if(window){KillTimer(window,1);if(IsWindowVisible(window))ShowWindow(window,SW_HIDE);}
}
void go(int index){
    if(!enabled||!desk::awake::unlocked||!window||!IsWindowVisible(window))return;
    if(index==airrow::Mail){
        KillTimer(window,1);
        if(desk::fly::onBar&&desk::fly::kind==desk::fly::Kind::Active)fold();
        else desk::fly::enter(desk::fly::Kind::Active,true,false,true);
        return;
    }
    fold();
    if(index>=airrow::Window1&&index<=airrow::Window3&&size_t(index)<=windows.size()){
        if(!activate(windows[size_t(index)-1])){deniedUntil=GetTickCount64()+2200;nextScanAt=0;tick(true);}
        return;
    }
    if(index==airrow::Home||index==airrow::Guests){
        const int barTarget=index==airrow::Home?0:2;
        if(!desk::primary.ready)desk::show(barTarget);
        else if(desk::show(-1))desk::primary.send({{"barPage",barTarget}});
    }
    if(index==airrow::CPU||index==airrow::RAM)desk::primary.chart(index==airrow::CPU?0:1);
}
LRESULT CALLBACK procedure(HWND h,UINT message,WPARAM wp,LPARAM lp){
    auto hit=[&]{return geometry.hit(MulDiv(short(LOWORD(lp)),96,dpi),MulDiv(short(HIWORD(lp)),96,dpi));};
    switch(message){
        case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
        case WM_NCHITTEST:{
            POINT pt{short(LOWORD(lp)),short(HIWORD(lp))};
            if(!ScreenToClient(h,&pt))return HTTRANSPARENT;
            return geometry.hit(MulDiv(pt.x,96,dpi),MulDiv(pt.y,96,dpi))==airrow::None?HTTRANSPARENT:HTCLIENT;
        }
        case WM_MOUSEMOVE:{
            auto next=hit();
            if(hover!=next){
                hover=next;highlight();KillTimer(h,1);
                if(next==airrow::Mail&&prefs.preview)SetTimer(h,1,hoverTimes[display.hover],nullptr);
                TRACKMOUSEEVENT tracking{sizeof(tracking),TME_LEAVE,h,0};TrackMouseEvent(&tracking);
            }
            return 0;
        }
        case WM_TIMER:
            if(wp==Paint::timer&&paint.scheduled){highlight();return 0;}
            if(wp==1){
                KillTimer(h,1);
                if(enabled&&hover==airrow::Mail&&IsWindowVisible(h))desk::fly::enter(desk::fly::Kind::Hover,true,false,true);
            }
            return 0;
        case WM_MOUSELEAVE:
            KillTimer(h,1);pressed=hover=airrow::None;highlight();return 0;
        case WM_LBUTTONDOWN:pressed=hit();highlight();return 0;
        case WM_LBUTTONUP:{
            int target=hit(),from=pressed;pressed=airrow::None;highlight();
            if(from==target&&target!=airrow::None)go(target);
            return 0;
        }
        case WM_RBUTTONUP:KillTimer(h,1);menu();return 0;
        case WM_ACTIVATE:if(LOWORD(wp)==WA_INACTIVE&&usingKeys){usingKeys=false;cursor=airrow::None;highlight();}break;
        case WM_KEYDOWN:
            if(wp==VK_ESCAPE){
                usingKeys=false;cursor=airrow::None;fold();highlight();
                if(previous&&IsWindow(previous)&&previous!=h)SetForegroundWindow(previous);
                previous=nullptr;return 0;
            }
            if(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_TAB){
                int delta=wp==VK_LEFT||(wp==VK_TAB&&(GetKeyState(VK_SHIFT)&0x8000))?-1:1;
                bool group=wp!=VK_TAB&&(GetKeyState(VK_CONTROL)&0x8000);
                usingKeys=true;cursor=group?geometry.groupStep(cursor,delta):geometry.next(cursor,delta);
                highlight();return 0;
            }
            if(wp==VK_HOME||wp==VK_END){
                usingKeys=true;cursor=geometry.next(airrow::None,wp==VK_HOME?1:-1);
                highlight();return 0;
            }
            if(wp==VK_SPACE||wp==VK_RETURN){if(!(lp&(1LL<<30)))go(cursor);return 0;}
            if(wp==VK_APPS){menu();return 0;}
            break;
        case WM_CLOSE:off();return 0;
        case WM_DPICHANGED:case WM_DISPLAYCHANGE:nextLayoutAt=0;origin={};return 0;
    }
    return DefWindowProcW(h,message,wp,lp);
}
bool create(){
    auto instance=GetModuleHandleW(nullptr);
    WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=procedure;cls.hCursor=LoadCursorW(nullptr,IDC_HAND);
    cls.lpszClassName=L"AirkeepIslands";RegisterClassW(&cls);
    window=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"Airkeep",
        WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
    return window!=nullptr;
}
void displayRow(const RECT& work,bool force,HWND foreground=nullptr){
    auto f=airrow::fit(density,order,int(windows.size()),MulDiv(work.right-work.left,96,dpi)-17);
    RECT r=airrow::placement(work,f,dpi,upper);
    stale=IsRectEmpty(&r);
    if(stale){hide();return;}
    bool moveWindow=!IsWindowVisible(window)||!EqualRect(&r,&origin);
    auto v=values();
    if(foreground)for(int i=0;i<f.count;++i)
        if(windows[size_t(i)].h==foreground)v.activeZone=i+1;
    if(moveWindow||force||geometry!=f||v!=model){
        model=std::move(v);
        if(geometry!=f||moveWindow){
            KillTimer(window,1);pressed=hover=airrow::None;geometry=f;
            paint.reset();
            if(cursor<8&&!geometry.len[cursor])cursor=airrow::Mail;
        }
        redraw();
    }
    if(moveWindow){
        if(!SetWindowPos(window,HWND_TOPMOST,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE|SWP_SHOWWINDOW)){
            stale=true;hide();return;
        }
        origin=r;
    }
}
void tick(bool force){
    if(!enabled)return;
    const auto now=GetTickCount64();
    if(!desk::awake::unlocked||desk::fly::presentation()||IsUserAnAdmin()){hide();return;}
    if(now>=nextLayoutAt)refreshScreens();
    if(displays.empty()||(!window&&!create())){stale=true;hide();return;}
    auto d=displays[size_t(std::clamp(displayIndex-1,0,int(displays.size()-1)))];
    auto front=GetForegroundWindow();
    if(front&&front!=window&&front!=desk::fly::pane.window&&front!=desk::window&&
       front!=GetShellWindow()&&!IsIconic(front)){
        RECT rect{};
        if(GetWindowRect(front,&rect)&&rect.left<=d.work.left&&rect.top<=d.work.top&&
           rect.right>=d.work.right&&rect.bottom>=d.work.bottom){
            auto mon=MonitorFromRect(&d.work,MONITOR_DEFAULTTONEAREST);
            MONITORINFO m{sizeof(m)};
            if(GetMonitorInfoW(mon,&m)&&rect.left<=m.rcMonitor.left&&rect.top<=m.rcMonitor.top&&
               rect.right>=m.rcMonitor.right&&rect.bottom>=m.rcMonitor.bottom){
                wchar_t kind[80]{};GetClassNameW(front,kind,80);
                if(wcscmp(kind,L"WorkerW")&&wcscmp(kind,L"Progman")){hide();return;}
            }
        }
    }
    if(!apps&&!windows.empty()){windows.clear();force=true;}
    if(apps&&now>=nextScanAt&&hover==airrow::None&&!usingKeys){
        nextScanAt=now+2000;
        std::vector<App> list;
        EnumWindows(collect,reinterpret_cast<LPARAM>(&list));
        if(list!=windows){windows=std::move(list);force=true;}
    }
    displayRow(d.work,force,front);
}
void focus(){
    if(!enabled)return;
    tick(true);
    if(!window||!IsWindowVisible(window))return;
    if(!usingKeys)previous=GetForegroundWindow();
    cursor=airrow::Mail;usingKeys=true;
    SetForegroundWindow(window);SetFocus(window);highlight();
}
}
