#pragma once
#include "interactive.hpp"
#include <algorithm>
#include <windowsx.h>

namespace pulse::interactive {
// The page is never asked to cancel a click. A child of our own dock covers
// just the private WebView in pick mode. Even a site with a capture listener
// receives no pointer press. No hooks, input injection or global mouse state.
struct BrowserPane {
    std::shared_ptr<WebGuide> data;
    HWND shield{},outline{},site{},legend{},toggle{},done{};
    bool picking=true,write=false,ru=false,hot=false,pressed=false,hover=false,switching=false;
    int wheel=0;
    POINT pointer{},selection{};
    RECT viewport{};
    unsigned generation=0;
    bool light()const{return data->light;}
    static HBRUSH bg(bool bright){
        static const HBRUSH day=CreateSolidBrush(RGB(238,247,255));
        static const HBRUSH night=CreateSolidBrush(RGB(19,39,58));
        return bright?day:night;
    }
    static HBRUSH line(){
        static const HBRUSH accent=CreateSolidBrush(RGB(16,157,243));
        return accent;
    }
    static LRESULT CALLBACK cover(HWND h,UINT m,WPARAM wp,LPARAM lp){
        const auto self=reinterpret_cast<BrowserPane*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(!self||!self->picking)return DefWindowProcW(h,m,wp,lp);
        if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
        if(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_MOUSEWHEEL){
            auto& at=self->pointer;
            at={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            if(m==WM_MOUSEWHEEL){
                ScreenToClient(h,&at);
                self->wheel=std::clamp(self->wheel-GET_WHEEL_DELTA_WPARAM(wp),-960,960);
            }
            if(!self->hot){
                TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,h,0};
                self->hot=!!TrackMouseEvent(&track);
            }
            if(m==WM_LBUTTONDOWN){
                self->selection=at;
                self->pressed=true;
                SetFocus(h);
            }
            self->hover=true;
            return 0;
        }
        if(m==WM_MOUSELEAVE){
            self->hot=self->hover=false;
            ShowWindow(self->outline,SW_HIDE);
            return 0;
        }
        if(m==WM_KEYDOWN&&wp==VK_ESCAPE){self->data->finish=true;return 0;}
        if(m==WM_LBUTTONUP||m==WM_LBUTTONDBLCLK||m==WM_RBUTTONDOWN||m==WM_RBUTTONUP||
           m==WM_CONTEXTMENU||m==WM_MBUTTONDOWN||m==WM_MBUTTONUP)return 0;
        return DefWindowProcW(h,m,wp,lp);
    }
    bool create(HWND parent){
        WNDCLASSW wc{};
        wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=cover;
        wc.hCursor=LoadCursorW(nullptr,IDC_CROSS);
        wc.hbrBackground=HBRUSH(GetStockObject(BLACK_BRUSH));
        wc.lpszClassName=L"AirkeepPageSelector";
        if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        outline=CreateWindowExW(WS_EX_NOACTIVATE,L"STATIC",L"",WS_CHILD|SS_NOPREFIX,
            0,0,1,1,parent,nullptr,wc.hInstance,nullptr);
        shield=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE,wc.lpszClassName,L"",
            WS_CHILD,0,0,1,1,parent,nullptr,wc.hInstance,nullptr);
        if(!outline||!shield||!SetLayeredWindowAttributes(shield,0,1,LWA_ALPHA))return false;
        SetWindowLongPtrW(shield,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        return true;
    }
    void hint(const wchar_t* en,const wchar_t* localized){
        SetWindowTextW(legend,ru?localized:en);
    }
    void reset(){
        ++generation;
        pressed=hover=hot=false;
        wheel=0;
        ShowWindow(outline,SW_HIDE);
    }
    void mode(bool select){
        reset();
        picking=select||!write;
        if(picking){
            SetWindowTextW(toggle,ru?L"На сайт":L"Use site");
            hint(L"Pick an element · no click sent",L"Выбор · без нажатия на сайте");
            SetWindowPos(shield,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
        }else{
            SetWindowTextW(toggle,ru?L"К выбору":L"Pick");
            hint(L"Live page · actions take effect",L"На сайте · действия реальны");
            ShowWindow(shield,SW_HIDE);
        }
        if(IsWindowVisible(toggle)&&picking)SetFocus(shield);

    }
    bool layout(HWND origin,HWND header,HWND resume,HWND stop,RECT& r,int dpi){
        site=origin;legend=header;toggle=resume;done=stop;
        const auto px=[dpi](int n){return MulDiv(n,dpi,96);};
        const int w=r.right,g=px(7);
        const int bw=std::min(px(90),std::max(1,(w-3*g)/2));
        bool narrow=w<px(write?445:338);
        const int tx=std::max(1,w-2*g-(narrow?0:(bw+g)*(write?2:1)));
        int y=narrow?px(51):px(10);
        SetWindowTextW(done,ru?L"Готово":L"Finish");
        for(auto pair:{std::pair{origin,5},std::pair{header,26}})
            if(!MoveWindow(pair.first,g,px(pair.second),tx,px(22),TRUE))return false;
        if(!MoveWindow(done,w-g-bw,y,bw,px(32),TRUE))return false;
        if(write&&!MoveWindow(toggle,w-2*g-2*bw,y,bw,px(32),TRUE))return false;
        if(!write)ShowWindow(toggle,SW_HIDE);
        r.top=std::min(r.bottom,LONG(px(narrow?90:53)));
        viewport=r;
        reset();
        return !!SetWindowPos(shield,HWND_TOP,0,r.top,w,r.bottom-r.top,SWP_NOACTIVATE|(picking?SWP_SHOWWINDOW:SWP_HIDEWINDOW));
    }
    void highlight(RECT r){
        OffsetRect(&r,viewport.left,viewport.top);
        RECT clip{};
        if(!IntersectRect(&clip,&r,&viewport)){ShowWindow(outline,SW_HIDE);return;}
        const int w=clip.right-clip.left,h=clip.bottom-clip.top;
        int edge=std::max(2,MulDiv(2,GetDpiForWindow(shield),96));
        HRGN outside=CreateRectRgn(0,0,w,h),inside=CreateRectRgn(edge,edge,w-edge,h-edge);
        if(!outside||!inside){
            if(outside)DeleteObject(outside);
            if(inside)DeleteObject(inside);
            return;
        }
        if(w>2*edge&&h>2*edge)CombineRgn(outside,outside,inside,RGN_DIFF);
        DeleteObject(inside);
        if(!SetWindowRgn(outline,outside,FALSE)){DeleteObject(outside);return;}
        SetWindowPos(outline,shield,clip.left,clip.top,w,h,SWP_SHOWWINDOW|SWP_NOACTIVATE);
        InvalidateRect(outline,nullptr,TRUE);
    }
};
} // namespace pulse::interactive
