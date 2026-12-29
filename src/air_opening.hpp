// Primary window only. Show useful, already sampled information while the
// controller opens. No extra collection, extra windows or time-based progress.
// The first real page takes over as soon as its initial render is committed.
void drawOpening(const Canvas& canvas,int cx,int cy,bool restoring,bool known){
    const int w=MulDiv(cx,96,canvas.scale),h=MulDiv(cy,96,canvas.scale);
    const int area=std::min(w-36,486);
    if(area<164||h<84)return;
    const bool cards=known&&area>=342&&h>=210;
    const int x=(w-area)/2,y=(h-(cards?152:68))/2;
    const bool emblem=area>=236;
    const int inset=emblem?14:0,span=(area-2*inset+8)/3;
    const std::array inks={blue,teal,mint};
    if(emblem){
        Gdiplus::Graphics g(canvas.dc);
        const float sc=float(canvas.scale)/96;
        g.ScaleTransform(sc,sc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        auto tile=[&](int lx,int ly,int lw,int lh,int r,COLORREF color){
            Gdiplus::GraphicsPath path;
            airShape(path,float(lx),float(ly),float(lw),float(lh),float(r));
            Gdiplus::SolidBrush fill(airInk(appearance.color(color)));
            g.FillPath(&fill,&path);
        };
        tile(x,y,area,cards?152:68,23,paper);
        tile(x+inset,y+14,40,40,14,card);
        airMark(g,float(x+inset+20),float(y+34),25.f,airInk(appearance.color(blue,true)),
            airInk(appearance.contrast?GetSysColor(COLOR_WINDOWTEXT):RGB(15,159,246)));
        if(cards)for(int i=0;i<3;i++){
            const int px=x+inset+i*span;
            tile(px,y+67,span-8,71,15,card);
            tile(px+12,y+84,6,6,3,inks[i]);
        }
    }
    const int left=x+(emblem?66:0);
    const auto status=restoring?tr(L"Resuming",L"Возобновление"):tr(L"Opening",L"Открытие");
    const bool wideEnough=area>=342;
    canvas.text(left,y+5,x+area-left-inset,wideEnough?58:32,L"Airkeep",21,white,true);
    canvas.text(left,y+(wideEnough?6:34),x+area-left-inset-4,wideEnough?58:28,status,13,muted,false,wideEnough?DT_RIGHT:DT_LEFT);
    if(!cards)return;
    const std::array names={L"CPU",tr(L"Memory",L"Память"),L"WSL"};
    const std::array values={percent(sample.cpu),percent(sample.memory),metricValue(0)};
    for(int i=0;i<3;i++){
        const int px=x+inset+i*span;
        canvas.text(px+25,y+75,span-37,23,names[i],12,muted);
        canvas.text(px+12,y+95,span-23,34,values[i],21,white,true);
    }
}
void Surface::beginOpening(){
    if(!window||auxiliary)return;
    opening=true;
    InvalidateRect(window,nullptr,TRUE);
    if(IsWindowVisible(window)&&!IsIconic(window))UpdateWindow(window);
    SetTimer(window,openingTimer,15000,nullptr);
}
void Surface::present(DWORD token){
    if(!opening||!window||!controller||!ready||token!=incarnation)return;
    KillTimer(window,openingTimer);
    opening=false;
    if(!backgrounded&&!IsIconic(window))controller->put_IsVisible(TRUE);
    InvalidateRect(window,nullptr,TRUE);
}
