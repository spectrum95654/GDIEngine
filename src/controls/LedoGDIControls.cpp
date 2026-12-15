#include "LedoGDIPopup.hpp"
#include "LedoGDIControls.hpp"
#include <iterator>
#include <new>
#include <memory>
namespace ledo_gdi {
namespace {
HWND child(HWND parent,int id,const wchar_t* klass,const wchar_t* label,DWORD style){
    if(!parent||id<=0)return nullptr;
    return CreateWindowExW(0,klass,label,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,0,0,1,1,parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent,GWLP_HINSTANCE)),nullptr);
}
constexpr UINT_PTR toggle_subclass_id=1;
void paint_toggle(HWND w,HDC dc,const ToggleStyle& style){
    if(!dc||!style.theme)return;RECT r{};GetClientRect(w,&r);auto dpi=GetDpiForWindow(w);if(!dpi)dpi=96;
    DrawContext c(dc,dpi,*style.theme);c.background(r);
    const int h=std::min<int>(r.bottom,scale(22,dpi)),width=scale(42,dpi),top=(r.bottom-h)/2;
    if(r.right>=width&&h>0)c.toggle({0,top,width,top+h},toggle_value(w),IsWindowEnabled(w)!=FALSE);
    wchar_t label[256]{};GetWindowTextW(w,label,static_cast<int>(std::size(label)));
    RECT text=r;text.left=width+scale(8,dpi);
    auto font=style.font?style.font:reinterpret_cast<HFONT>(SendMessageW(w,WM_GETFONT,0,0));
    c.text(text,label,font,IsWindowEnabled(w)?style.theme->text:style.theme->muted);
    if(GetFocus()==w&&!(SendMessageW(w,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)){InflateRect(&r,-1,-1);DrawFocusRect(dc,&r);}
}
LRESULT CALLBACK toggle_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR ref){
    auto theme=effective_window_theme(inherited_dark(w).value_or(false));const ToggleStyle fallback{&theme,nullptr};const auto* style=ref?reinterpret_cast<const ToggleStyle*>(ref):&fallback;
    switch(msg){
    case WM_NCDESTROY:RemoveWindowSubclass(w,toggle_proc,id);return DefSubclassProc(w,msg,wp,lp);
    case WM_PAINT:{PaintScope paint(w);paint_toggle(w,paint.dc(),*style);return 0;}
    case WM_PRINTCLIENT:paint_toggle(w,reinterpret_cast<HDC>(wp),*style);return 0;
    case WM_ERASEBKGND:return 1;
    default:break;
    }
    auto result=DefSubclassProc(w,msg,wp,lp);
    switch(msg){case BM_SETCHECK:case BM_SETSTATE:case BM_CLICK:case WM_LBUTTONUP:case WM_KEYUP:case WM_ENABLE:case WM_SETFOCUS:case WM_KILLFOCUS:case WM_UPDATEUISTATE:case WM_SETTEXT:case WM_SETFONT:case WM_SIZE:case WM_THEMECHANGED:
        if(IsWindow(w))InvalidateRect(w,nullptr,FALSE);break;default:if(msg==ledo_gdi_theme_changed()&&IsWindow(w))InvalidateRect(w,nullptr,FALSE);break;}
    return result;
}
}
HWND create_toggle(HWND parent,int id,const wchar_t* label,bool checked){
    auto w=child(parent,id,L"BUTTON",label,BS_AUTOCHECKBOX);if(w){if(!SetWindowSubclass(w,toggle_proc,toggle_subclass_id,0)){DestroyWindow(w);return nullptr;}set_toggle(w,checked);}return w;
}
HWND create_slider(HWND parent,int id,int low,int high,int value){
    if(high<=low)return nullptr;INITCOMMONCONTROLSEX init{sizeof(init),ICC_BAR_CLASSES};if(!InitCommonControlsEx(&init))return nullptr;
    auto w=child(parent,id,TRACKBAR_CLASSW,L"",TBS_HORZ|TBS_NOTICKS);
    if(w){if(low>100){SendMessageW(w,TBM_SETRANGEMAX,FALSE,high);SendMessageW(w,TBM_SETRANGEMIN,FALSE,low);}else{SendMessageW(w,TBM_SETRANGEMIN,FALSE,low);SendMessageW(w,TBM_SETRANGEMAX,FALSE,high);}SendMessageW(w,TBM_SETPOS,TRUE,std::clamp(value,low,high));}return w;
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
LRESULT paint_slider(NMCUSTOMDRAW& d,const Theme& theme)noexcept{
    if(d.dwDrawStage!=CDDS_PREPAINT)return CDRF_DODEFAULT;
    HWND w=d.hdr.hwndFrom;RECT r{},thumb{},channel{};GetClientRect(w,&r);
    SendMessageW(w,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));SendMessageW(w,TBM_GETCHANNELRECT,0,reinterpret_cast<LPARAM>(&channel));
    if(channel.right<=channel.left||thumb.right<=thumb.left||thumb.bottom<=thumb.top)return CDRF_DODEFAULT;
    DcState guard(d.hdc);if(!guard)return CDRF_DODEFAULT;
    fill(d.hdc,r,theme.background);auto dpi=GetDpiForWindow(w);const int h=std::max(1,scale(2,dpi)),cy=(thumb.top+thumb.bottom)/2,cx=(thumb.left+thumb.right)/2;
    const auto ink=IsWindowEnabled(w)?theme.accent:theme.muted;
    RECT track{channel.left,cy-h,channel.right,cy+h};fill(d.hdc,track,theme.border);
    track.right=std::clamp<int>(cx,track.left,track.right);if(track.right>track.left)fill(d.hdc,track,ink);
    int rad=std::min<int>((thumb.right-thumb.left)/2,(thumb.bottom-thumb.top)/2);rad=std::max(1,std::min(rad,scale(7,dpi)));
    SelectObject(d.hdc,GetStockObject(NULL_PEN));SelectObject(d.hdc,GetStockObject(DC_BRUSH));SetDCBrushColor(d.hdc,ink);Ellipse(d.hdc,cx-rad,cy-rad,cx+rad,cy+rad);
    if(GetFocus()==w&&!(SendMessageW(w,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)){InflateRect(&r,-1,-1);DrawFocusRect(d.hdc,&r);}return CDRF_SKIPDEFAULT;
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
