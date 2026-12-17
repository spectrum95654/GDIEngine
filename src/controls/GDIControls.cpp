#include "GDIPopup.hpp"
#include "GDIControls.hpp"
#include <iterator>
#include <new>
#include <memory>
#include <windowsx.h>
#include "GDISmoothControls.hpp"
namespace gdi_engine {
namespace {
HWND child(HWND parent,int id,const wchar_t* klass,const wchar_t* label,DWORD style){
    if(!parent||id<=0)return nullptr;
    return CreateWindowExW(0,klass,label,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,0,0,1,1,parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent,GWLP_HINSTANCE)),nullptr);
}
constexpr UINT_PTR toggle_subclass_id=1;
constexpr UINT_PTR slider_id=0x5E8;
SliderTrack track_geometry(HWND h) noexcept {
 RECT client{},channel{},thumb{};GetClientRect(h,&client);
 SendMessageW(h,TBM_GETCHANNELRECT,0,reinterpret_cast<LPARAM>(&channel));
 SendMessageW(h,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));
 return slider_track(client.right,client.bottom,channel.left,channel.right,(thumb.top+thumb.bottom)/2,window_dpi(h));
}
LRESULT CALLBACK slider_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ref){
 if(m==WM_NCDESTROY){RemoveWindowSubclass(h,slider_proc,id);return DefSubclassProc(h,m,w,l);}
 if(m==WM_ERASEBKGND)return 1;
 // Native trackbar mouse painting can bypass WM_PAINT. Keep its range/position API,
 // but own the drag and never request the native redraw path during movement.
 auto move=[&](int x){const auto channel=track_geometry(h);
  const int lo=static_cast<int>(SendMessageW(h,TBM_GETRANGEMIN,0,0)),hi=static_cast<int>(SendMessageW(h,TBM_GETRANGEMAX,0,0));
  const int width=channel.right-channel.left;if(width<=0||hi<=lo)return;
  const int next=slider_value_at(x-static_cast<int>(channel.left),lo,hi,width);
  if(next!=static_cast<int>(SendMessageW(h,TBM_GETPOS,0,0))){SendMessageW(h,TBM_SETPOS,FALSE,next);if(!IsWindow(h))return;SendMessageW(GetParent(h),WM_HSCROLL,MAKEWPARAM(TB_THUMBTRACK,next),reinterpret_cast<LPARAM>(h));}
 };
 if((m==WM_LBUTTONDOWN||m==WM_LBUTTONDBLCLK)&&IsWindowEnabled(h)){SetFocus(h);if(!IsWindow(h))return 0;SetCapture(h);if(GetCapture()==h){InvalidateRect(h,nullptr,FALSE);move(GET_X_LPARAM(l));}return 0;}
 if(m==WM_MOUSEMOVE&&GetCapture()==h){move(GET_X_LPARAM(l));return 0;}
 if(m==WM_LBUTTONUP&&GetCapture()==h){move(GET_X_LPARAM(l));if(IsWindow(h)){ReleaseCapture();if(IsWindow(h)){InvalidateRect(h,nullptr,FALSE);SendMessageW(GetParent(h),WM_HSCROLL,MAKEWPARAM(TB_ENDTRACK,0),reinterpret_cast<LPARAM>(h));}}return 0;}
 if(m==WM_CANCELMODE&&GetCapture()==h){ReleaseCapture();return 0;}
 if(m==TBM_SETPOS){const auto before=SendMessageW(h,TBM_GETPOS,0,0);auto result=DefSubclassProc(h,m,FALSE,l);if(IsWindow(h)&&before!=SendMessageW(h,TBM_GETPOS,0,0))InvalidateRect(h,nullptr,FALSE);return result;}
 if(m==WM_MOUSEMOVE&&!(ref&2)){TRACKMOUSEEVENT e{sizeof(e),TME_LEAVE,h,0};if(TrackMouseEvent(&e)){SetWindowSubclass(h,slider_proc,id,ref|2);InvalidateRect(h,nullptr,FALSE);}}
 if(m==WM_MOUSELEAVE&&(ref&2)){SetWindowSubclass(h,slider_proc,id,ref&~DWORD_PTR(2));InvalidateRect(h,nullptr,FALSE);}
 if(m==WM_PAINT||m==WM_PRINTCLIENT){auto render=[&](HDC dc){NMCUSTOMDRAW d{};d.hdr.hwndFrom=h;d.dwDrawStage=CDDS_PREPAINT;d.hdc=dc;SliderStyle st{!(ref&1),(ref&4)!=0};paint_slider(d,control_theme_for_window(h),st);};if(m==WM_PAINT){PaintScope p(h);paint_frame(h,p.dc(),render);}else render(reinterpret_cast<HDC>(w));return 0;}
 auto result=DefSubclassProc(h,m,w,l);if(m==WM_DPICHANGED_AFTERPARENT&&IsWindow(h))SendMessageW(h,TBM_SETTHUMBLENGTH,scale(18,GetDpiForWindow(h)),0);switch(m){case WM_ENABLE:case WM_SETFOCUS:case WM_KILLFOCUS:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_CAPTURECHANGED:case WM_KEYDOWN:case WM_KEYUP:case WM_SIZE:case WM_DPICHANGED_AFTERPARENT:if(IsWindow(h))InvalidateRect(h,nullptr,FALSE);break;default:if(m==gdi_engine_theme_changed()&&IsWindow(h))InvalidateRect(h,nullptr,FALSE);break;}return result;
}
void paint_toggle(HWND w,HDC dc,const ToggleStyle& style){
    if(!dc||!style.theme)return;RECT r{};GetClientRect(w,&r);auto dpi=window_dpi(w);
    DrawContext c(dc,dpi,*style.theme);c.background(r);
    wchar_t label[256]{};GetWindowTextW(w,label,static_cast<int>(std::size(label)));
    const int width=std::min<int>(r.right,scale(switch_width,dpi));
    const auto track=toggle_track_box({0,0,*label?width:int(r.right),int(r.bottom)},dpi);
    if(track.width){RECT box{track.x,track.y,track.x+track.width,track.y+track.height};
      const bool on=toggle_value(w),enabled=IsWindowEnabled(w)!=FALSE;const auto t=*style.theme;
      if(keyboard_focus_visible(w)){
        const auto ink=on?t.accent:t.muted;const auto edge=on?t.text:t.accent;
        if(!smooth_controls::toggle(dc,box,on,t.background,ink,RGB(255,255,255),edge,std::max(1,scale(2,dpi))))c.toggle(box,on,enabled);
      }else c.toggle(box,on,enabled);
    }
    RECT text=r;text.left=width+scale(8,dpi);
    auto font=style.font?style.font:reinterpret_cast<HFONT>(SendMessageW(w,WM_GETFONT,0,0));
    c.text(text,label,font,IsWindowEnabled(w)?style.theme->text:style.theme->muted);

}
LRESULT CALLBACK toggle_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR ref){
    auto theme=control_theme_for_window(w);const ToggleStyle fallback{&theme,nullptr};const auto* style=ref?reinterpret_cast<const ToggleStyle*>(ref):&fallback;
    switch(msg){
    case WM_NCDESTROY:RemoveWindowSubclass(w,toggle_proc,id);return DefSubclassProc(w,msg,wp,lp);
    case WM_PAINT:{PaintScope paint(w);paint_frame(w,paint.dc(),[&](HDC dc){paint_toggle(w,dc,*style);});return 0;}
    case WM_PRINTCLIENT:paint_toggle(w,reinterpret_cast<HDC>(wp),*style);return 0;
    case WM_ERASEBKGND:return 1;
    default:break;
    }
    // Native BUTTON may paint synchronously during input/state changes, bypassing
    // WM_PAINT. Suppress that intermediate native rendering, then queue our paint.
    struct RedrawScope { HWND hwnd; RedrawScope* previous; };
    static thread_local RedrawScope* active=nullptr;
    bool state_message=false;
    switch(msg){case BM_SETCHECK:case BM_SETSTATE:case BM_CLICK:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:case WM_MOUSEMOVE:case WM_CAPTURECHANGED:case WM_CANCELMODE:case WM_KEYDOWN:case WM_KEYUP:case WM_SETFOCUS:case WM_KILLFOCUS:state_message=true;break;}
    if(msg==WM_MOUSEMOVE&&GetCapture()!=w)state_message=false;
    bool suppress=state_message&&(GetWindowLongPtrW(w,GWL_STYLE)&WS_VISIBLE)!=0;
    for(auto* p=active;p;p=p->previous)if(p->hwnd==w)suppress=false;
    RedrawScope scope{w,active};
    if(suppress){active=&scope;DefWindowProcW(w,WM_SETREDRAW,FALSE,0);}
    auto result=DefSubclassProc(w,msg,wp,lp);
    if(suppress){active=scope.previous;if(IsWindow(w)){DefWindowProcW(w,WM_SETREDRAW,TRUE,0);InvalidateRect(w,nullptr,FALSE);}}
    switch(msg){case BM_SETCHECK:case BM_SETSTATE:case BM_CLICK:case WM_LBUTTONUP:case WM_KEYUP:case WM_ENABLE:case WM_SETFOCUS:case WM_KILLFOCUS:case WM_UPDATEUISTATE:case WM_SETTEXT:case WM_SETFONT:case WM_SIZE:case WM_THEMECHANGED:
        if(IsWindow(w))InvalidateRect(w,nullptr,FALSE);break;default:if(msg==gdi_engine_theme_changed()&&IsWindow(w))InvalidateRect(w,nullptr,FALSE);break;}
    return result;
}
}
HWND create_toggle(HWND parent,int id,const wchar_t* label,bool checked){
    auto w=child(parent,id,L"BUTTON",label,BS_AUTOCHECKBOX);if(w){if(!SetWindowSubclass(w,toggle_proc,toggle_subclass_id,0)){DestroyWindow(w);return nullptr;}set_toggle(w,checked);}return w;
}
HWND create_slider(HWND parent,int id,int low,int high,int value){
    if(high<=low)return nullptr;INITCOMMONCONTROLSEX init{sizeof(init),ICC_BAR_CLASSES};if(!InitCommonControlsEx(&init))return nullptr;
    auto w=child(parent,id,TRACKBAR_CLASSW,L"",TBS_HORZ|TBS_NOTICKS|TBS_FIXEDLENGTH);
    if(w){if(low>100){SendMessageW(w,TBM_SETRANGEMAX,FALSE,high);SendMessageW(w,TBM_SETRANGEMIN,FALSE,low);}else{SendMessageW(w,TBM_SETRANGEMIN,FALSE,low);SendMessageW(w,TBM_SETRANGEMAX,FALSE,high);}SendMessageW(w,TBM_SETPOS,TRUE,std::clamp(value,low,high));SendMessageW(w,TBM_SETTHUMBLENGTH,scale(18,GetDpiForWindow(w)),0);if(!SetWindowSubclass(w,slider_proc,slider_id,0)){DestroyWindow(w);return nullptr;}}return w;
}
HWND create_dropdown(HWND parent,int id,const wchar_t* const* items,int count,int selected){
    return create_dropdown(parent,id,items,count,selected,dropdown_light_theme());
}
HWND create_dropdown(HWND parent,int id,const wchar_t* const* items,int count,int selected,const Theme& theme){
    if(count<0||(count&&!items))return nullptr;
    auto w=create_rounded_dropdown(parent,id,theme);
    if(w){
        for(int i=0;i<count;++i){if(!items[i]||SendMessageW(w,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(items[i]))<0){DestroyWindow(w);return nullptr;}}set_dropdown(w,selected);}return w;
}
bool toggle_value(HWND w)noexcept{return w&&SendMessageW(w,BM_GETCHECK,0,0)==BST_CHECKED;}
void set_toggle(HWND w,bool v)noexcept{if(w&&toggle_value(w)!=v){SendMessageW(w,BM_SETCHECK,v?BST_CHECKED:BST_UNCHECKED,0);InvalidateRect(w,nullptr,FALSE);}}
int slider_value(HWND w)noexcept{return w?static_cast<int>(SendMessageW(w,TBM_GETPOS,0,0)):0;}
void set_slider(HWND w,int v)noexcept{if(!w)return;const auto lo=static_cast<int>(SendMessageW(w,TBM_GETRANGEMIN,0,0)),hi=static_cast<int>(SendMessageW(w,TBM_GETRANGEMAX,0,0));v=std::clamp(v,lo,hi);if(slider_value(w)!=v)SendMessageW(w,TBM_SETPOS,TRUE,v);}
int dropdown_value(HWND w)noexcept{return w?static_cast<int>(SendMessageW(w,CB_GETCURSEL,0,0)):-1;}
void set_dropdown(HWND w,int v)noexcept{if(w&&dropdown_value(w)!=v)SendMessageW(w,CB_SETCURSEL,v,0);}
bool style_toggle(HWND w,ToggleStyle& s)noexcept{return w&&s.theme&&SetWindowSubclass(w,toggle_proc,toggle_subclass_id,reinterpret_cast<DWORD_PTR>(&s));}
void unstyle_toggle(HWND w)noexcept{if(w){RemoveWindowSubclass(w,toggle_proc,toggle_subclass_id);InvalidateRect(w,nullptr,TRUE);}}
bool set_slider_style(HWND h,const SliderStyle& style) noexcept {DWORD_PTR data=0;if(!h||!GetWindowSubclass(h,slider_proc,slider_id,&data))return false;if(!SetWindowSubclass(h,slider_proc,slider_id,(data&~DWORD_PTR(5))|(style.filled?0:1)|(style.on_surface?4:0)))return false;InvalidateRect(h,nullptr,FALSE);return true;}
LRESULT paint_slider(NMCUSTOMDRAW& d,const Theme& theme)noexcept{return paint_slider(d,theme,{});}
LRESULT paint_slider(NMCUSTOMDRAW& d,const Theme& theme,const SliderStyle& style)noexcept{
 if(d.dwDrawStage!=CDDS_PREPAINT||!d.hdc)return CDRF_DODEFAULT;
 HWND w=d.hdr.hwndFrom;RECT r{};GetClientRect(w,&r);const auto channel=track_geometry(w);
 DcState guard(d.hdc);if(!guard)return CDRF_DODEFAULT;const auto bg=style.on_surface?theme.surface:theme.background;fill(d.hdc,r,bg);auto dpi=window_dpi(w);const int cy=channel.y;
 // The native thumb rectangle can lag TBM_SETPOS(FALSE). Use the same
 // channel and value mapping as the custom mouse handler instead.
 const int lo=static_cast<int>(SendMessageW(w,TBM_GETRANGEMIN,0,0)),hi=static_cast<int>(SendMessageW(w,TBM_GETRANGEMAX,0,0));
 const int cx=channel.left+slider_offset(slider_value(w),lo,hi,channel.right-channel.left);
 const int rad=channel.radius;const bool enabled=IsWindowEnabled(w)!=FALSE;const bool focus=keyboard_focus_visible(w);DWORD_PTR data=0;GetWindowSubclass(w,slider_proc,slider_id,&data);const auto ink=enabled?theme.accent:theme.muted;
 smooth_controls::slider(d.hdc,channel.left,channel.right,cy,channel.left,cx,rad,std::max(1,scale(2,dpi)),bg,theme.border,ink,enabled?theme.surface:theme.disabled,enabled&&(data&2)?theme.accent:theme.border,false,style.filled,focus,GetCapture()==w);return CDRF_SKIPDEFAULT;
}
int popup_dropdown(HWND anchor,const wchar_t* const* items,int count,int selected)noexcept{
    if(!anchor||!items||count<1||count>4096)return 0;
    auto rows=std::unique_ptr<PopupItem[]>(new(std::nothrow) PopupItem[count]);if(!rows)return 0;
    for(int i=0;i<count;++i){if(!items[i])return 0;rows[i]={static_cast<unsigned>(i+1),items[i],true,selected==i};}
    return static_cast<int>(popup_menu(anchor,rows.get(),count));
}
void apply_layout(HWND parent,const HWND* controls,const Box* boxes,std::size_t count)noexcept{
    if(!parent||!controls||!boxes)return;
    for(std::size_t i=0;i<count;++i){auto w=controls[i];if(!w||GetParent(w)!=parent)continue;RECT r{};if(!GetWindowRect(w,&r))continue;MapWindowPoints(nullptr,parent,reinterpret_cast<POINT*>(&r),2);const auto b=boxes[i];int width=std::max(0,b.width),height=std::max(0,b.height);
        // The popup has its own geometry; only place the closed field here.
        int old_height=r.bottom-r.top;if(is_rounded_dropdown(w))height=std::min(height,scale(27,GetDpiForWindow(w)));
        if(r.left!=b.x||r.top!=b.y||r.right-r.left!=width||old_height!=height)SetWindowPos(w,nullptr,b.x,b.y,width,height,SWP_NOZORDER|SWP_NOACTIVATE);
    }
}
void invalidate_rect_transition(HWND hwnd,RECT a,RECT b)noexcept{if(!hwnd||EqualRect(&a,&b))return;if(a.right>a.left&&a.bottom>a.top)InvalidateRect(hwnd,&a,FALSE);if(b.right>b.left&&b.bottom>b.top)InvalidateRect(hwnd,&b,FALSE);}
}
