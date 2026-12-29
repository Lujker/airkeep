#pragma once
#include <array>
#include <algorithm>
#include <vector>

// The floating row never reserves work area or alters Explorer. All coordinates
// use the caller's DPI context, including negative secondary-screen origins.
namespace airrow {
enum Group { Apps, Activity, Resources };
enum Zone { Home, Window1, Window2, Window3, Mail, Guests, CPU, RAM, None };
constexpr std::array<std::array<int,3>,6> orders{{
    {{Apps,Activity,Resources}},{{Apps,Resources,Activity}},{{Resources,Apps,Activity}},
    {{Resources,Activity,Apps}},{{Activity,Resources,Apps}},{{Activity,Apps,Resources}}
}};
constexpr int move(int code,int from,int to){
    if(code<0||code>5||from<0||to<0||from>2||to>2||from==to)return code;
    auto list=orders[code];
    int v=list[from];
    for(int i=from;i!=to;i+=from<to?1:-1)list[i]=list[i+(from<to?1:-1)];
    list[to]=v;
    for(int i=0;i<6;++i)if(orders[i]==list)return i;
    return code;
}
// A single short timer only while the pointer is changing zones. Values
// can reverse at any time without restarting the opacity from zero.
struct Hover {
    static constexpr ULONGLONG duration=144;
    std::array<float,None> before{},value{};
    ULONGLONG since{};
    int target=None;
    bool running{};
    void finish(){
        value.fill(0);
        if(target!=None)value[size_t(target)]=1.f;
        before=value;running=false;
    }
    void advance(ULONGLONG now){
        if(!running)return;
        if(now<since||now-since>=duration){finish();return;}
        const float u=1.f-float(now-since)/float(duration);
        for(int i=0;i<None;++i){
            const auto goal=i==target?1.f:0.f;
            value[size_t(i)]=goal+(before[size_t(i)]-goal)*u*u*u;
        }
    }
    void select(int zone,ULONGLONG now,bool animate){
        if(zone<0||zone>None)zone=None;
        if(!animate){target=zone;finish();return;}
        advance(now);
        if(zone==target)return;
        target=zone;before=value;since=now;running=true;
    }
};
struct Frame {
    int w{},h{},size{},count{};
    std::array<int,3> left{},width{};
    std::array<int,8> x{},len{};
    std::array<int,3> order{};
    bool operator==(const Frame&)const=default;
    int hit(int dx,int dy)const{
        if(dx<0||dy<0||dx>=w||dy>=h)return None;
        // The transparent gaps and rounded ends must stay click-through.
        for(int k=0;k<8;++k)if(dx>=x[k]&&dx<x[k]+len[k]){
            const int g=k<Mail?Apps:k<CPU?Activity:Resources;
            const int r=h/2,x0=std::clamp(dx,left[g]+r,left[g]+width[g]-r);
            if((x0-dx)*(x0-dx)+(dy-r)*(dy-r)>r*r)return None;
            return k;
        }
        return None;
    }
    int groupStep(int from,int delta)const{
        if(from<0||from>=None)return next(None,delta);
        int group=from<Mail?Apps:from<CPU?Activity:Resources;
        int n=0;
        while(n<2&&order[n]!=group)++n;
        auto dest=order[(n+(delta<0?2:1))%3];
        return dest==Apps?Home:dest==Activity?Mail:CPU;
    }
    int next(int from,int delta)const{
        int choice=None,edge=None;
        for(int k=0;k<8;++k)if(len[k]){
            if(edge==None||delta*(x[k]-x[edge])<0)edge=k;
            if(from>=0&&from<8&&delta*(x[k]-x[from])>0&&(choice==None||delta*(x[k]-x[choice])<0))choice=k;
        }
        return choice==None?edge:choice;
    }
};
constexpr Frame frame(int index,int order,int windows){
    Frame f{};
    f.order=orders[std::clamp(order,0,5)];f.size=std::clamp(index,0,2);
    f.h=36+f.size*6;f.count=std::clamp(windows,0,3);
    const int unit=f.h;
    f.width[Apps]=(f.count+1)*unit+8;
    f.width[Activity]=192+f.size*56;
    f.width[Resources]=f.size?160+f.size*20:136;
    for(auto g:f.order){f.left[g]=f.w;f.w+=f.width[g]+8;}
    f.w-=8;
    for(int k=0;k<=f.count;++k){
        f.x[k]=f.left[Apps]+(k?k*unit+4:0);
        f.len[k]=unit+(!k?4:0)+(k==f.count?4:0);
    }
    f.x[Mail]=f.left[Activity];f.len[Guests]=60+f.size*8;f.len[Mail]=f.width[Activity]-f.len[Guests];
    f.x[Guests]=f.x[Mail]+f.len[Mail];f.x[CPU]=f.left[Resources];
    f.len[CPU]=f.len[RAM]=f.width[Resources]/2;f.x[RAM]=f.x[CPU]+f.len[CPU];
    return f;
}
inline Frame fit(int size,int order,int windows,int available){
    for(int t=std::clamp(size,0,2);t>=0;--t)
        for(int n=std::clamp(windows,0,3);n>=0;--n){
            auto f=frame(t,order,n);if(f.w<=available)return f;
        }
    return {};
}
inline RECT placement(RECT work,const Frame& f,int scale,bool top){
    if(!f.w||!f.h||scale<48||scale>768)return {};
    int margin=MulDiv(8,scale,96),w=MulDiv(f.w,scale,96),h=MulDiv(f.h,scale,96);
    if(w+margin*2>work.right-work.left||h+margin*2>work.bottom-work.top)return {};
    LONG x=work.left+(work.right-work.left-w)/2,y=top?work.top+margin:work.bottom-h-margin;
    return {x,y,x+w,y+h};
}
inline RECT placeMail(RECT anchor,RECT work,int scale,bool peek){
    LONG width=std::min<LONG>(MulDiv(396,scale,96),work.right-work.left-12);
    bool top=anchor.top+anchor.bottom<work.top+work.bottom;
    auto gap=MulDiv(6,scale,96);
    LONG room=top?work.bottom-6-anchor.bottom-gap:anchor.top-gap-work.top-6;
    auto height=std::min<LONG>(room,MulDiv(peek?385:585,scale,96));
    if(width<160||height<120)return {};
    auto x=std::clamp<LONG>(anchor.left+(anchor.right-anchor.left-width)/2,work.left+6,work.right-6-width);
    LONG y=top?anchor.bottom+gap:anchor.top-gap-height;
    return {x,y,x+width,y+height};
}
}
