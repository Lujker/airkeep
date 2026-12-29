// An optional seventh item. Never evict, reorder or merge an existing tile.
// Width and positions are device independent pixels until the final hit test.
namespace bell {
constexpr int width=53, gap=4;
constexpr auto keyTile=L"InboxTile",keyHot=L"InboxHotkey";
constexpr UINT shortcut=5132;
bool enabled=false,highlight=false,conflict=false,muted=false;
int hotkey=0,start=-1,unread=0,waiting=0;
int reserve(int room,int used){
    int x=used?used+gap:0;
    return room>=x+width?x:-1;
}
bool hit(int physical){
    return start>=0&&physical>=MulDiv(start,dpi,96)&&physical<MulDiv(start+width,dpi,96);
}
void bind(int mode){
    if(hotkey&&!conflict)UnregisterHotKey(panel,shortcut);
    hotkey=mode;conflict=false;
    if(!mode)return;
    const UINT modifiers=MOD_NOREPEAT|MOD_ALT|(mode==2?MOD_SHIFT:MOD_CONTROL);
    conflict=!RegisterHotKey(panel,shortcut,modifiers,mode==3?'I':'N');
}
void init(){
    enabled=setting(keyTile,0)==1;
    auto mode=setting(keyHot,0);bind(mode<=3?int(mode):0);
}
RECT placement(const RECT& anchor,const RECT& work,int scale,bool peek){
    LONG w=std::min<LONG>(MulDiv(396,scale,96),work.right-work.left-12),
        h=std::min<LONG>(MulDiv(peek?385:585,scale,96),work.bottom-work.top-12);
    if(w<160||h<120)return {};
    LONG x=std::clamp(anchor.right-w,work.left+6,work.right-w-6);
    LONG y=anchor.top+anchor.bottom>work.top+work.bottom?work.bottom-6-h:work.top+6;
    return {x,y,x+w,y+h};
}
void draw(Capsules& art,int pos,bool hot,int count,int questions,bool quiet){
    using namespace Gdiplus;
    if(!art.bits||pos<0)return;
    Color fg=questions?art.light?Color(168,72,0):Color(255,200,97):
        art.light?Color(9,88,122):Color(116,213,255);
    auto label=count>99?wstring(L"99+"):std::to_wstring(count);
    art.hover=hot;art.pill(float(pos),float(width),fg,L"",label,questions!=0,true,true,true);
    Bitmap surface(art.w,art.h,art.w*4,PixelFormat32bppPARGB,static_cast<BYTE*>(art.bits));
    Graphics g(&surface);g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.ScaleTransform(art.scale,art.scale);g.TranslateTransform(8.f+pos,5.f);
    Pen stroke(fg,1.35f);stroke.SetLineJoin(LineJoinRound);stroke.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    GraphicsPath outline;outline.AddArc(3.f,1.f,10.f,10.f,180.f,180.f);
    outline.AddLine(13.f,6.f,13.f,9.f);outline.AddLine(13.f,9.f,15.f,12.f);
    outline.AddLine(15.f,12.f,1.f,12.f);outline.AddLine(1.f,12.f,3.f,9.f);outline.CloseFigure();
    g.DrawPath(&stroke,&outline);g.DrawLine(&stroke,7.f,15.f,9.f,15.f);
    if(quiet)g.DrawLine(&stroke,1.f,1.f,15.f,15.f);
    if(questions){
        SolidBrush spot(fg);g.FillEllipse(&spot,12.f,-1.f,5.f,5.f);
    }
}
}
namespace desk::fly {
extern bool onBar;
void hide(bool force=false);
void toggle(bool fromKey=false);
void peek();
void context();
void tick();
void release();
}
