// Visual-only port from PredatorNative 0.5.85, by Abel Elias Ledo Amachi.
#pragma once
#include "LedoGDIProfileGeometry.hpp"
#include "LedoGDIEngine.hpp"
#include "LedoGDIActionGeometry.hpp"
#include "LedoGDIDropdown.hpp"
#include "LedoGDIInput.hpp"
// Native controls retain their keyboard/mouse handling. Only presentation is
// replaced; no timers, external renderer, or undocumented theme APIs.
#include <windows.h>
#include <commctrl.h>
#include <windowsx.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <string>
#include "LedoGDIRoundedCheckbox.hpp"
namespace ledo_gdi::predator_style {
using ledo_gdi::GlyphCanvas;
inline constexpr COLORREF bg=RGB(255,255,255), field=RGB(255,255,255), tab=RGB(243,243,243), line=RGB(218,218,218), fg=RGB(35,35,35), muted=RGB(105,105,105), disabled=RGB(170,170,170), blue=RGB(0,120,215), outline=RGB(0,120,215), white=RGB(255,255,255);
inline constexpr int text_px=13,help_px=11,value_px=22,battery_px=20;
inline HFONT make_font(int dpi,int size,int weight=FW_NORMAL){return CreateFontW(-MulDiv(size,dpi,96),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");}
inline int scale(HWND h,int n){const auto dpi=GetDpiForWindow(h);return MulDiv(n,static_cast<int>(dpi?dpi:96),96);}
inline HBRUSH brush(){return static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));}
inline HBRUSH field_brush(){return brush();}
inline void fill(HDC dc,RECT r,COLORREF c){ledo_gdi::fill(dc,r,c);}
inline void rounded(HDC dc,RECT r,int radius,COLORREF color,COLORREF border){ledo_gdi::rounded(dc,r,radius,color,border);}
// Shared rendering for all native owner-drawn switches.
inline void toggle(const DRAWITEMSTRUCT& d,bool on,bool known=true){
 auto rc=d.rcItem;auto dc=d.hDC;if(!known){fill(dc,rc,bg);return;}
 const bool enabled=(d.itemState&ODS_DISABLED)==0&&IsWindowEnabled(d.hwndItem);
 const auto dpi=GetDpiForWindow(d.hwndItem);const int w=scale(d.hwndItem,36),h=scale(d.hwndItem,20),x=(rc.left+rc.right-w)/2,y=(rc.top+rc.bottom-h)/2;
 const auto theme=window_theme(inherited_dark(d.hwndItem).value_or(false));ledo_gdi::fill(dc,rc,theme.background);DrawContext c(dc,dpi?dpi:96,theme);c.toggle({x,y,x+w,y+h},on,enabled);
 if(d.itemState&ODS_FOCUS){InflateRect(&rc,-scale(d.hwndItem,1),-scale(d.hwndItem,1));int saved=SaveDC(dc);SelectObject(dc,GetStockObject(NULL_BRUSH));SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,outline);RoundRect(dc,rc.left,rc.top,rc.right,rc.bottom,scale(d.hwndItem,8),scale(d.hwndItem,8));RestoreDC(dc,saved);}
}
inline void label(HDC dc,HWND h,const wchar_t* str,RECT r,UINT flags,COLORREF c=fg){int s=SaveDC(dc);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);if(auto f=SendMessageW(h,WM_GETFONT,0,0))SelectObject(dc,reinterpret_cast<HFONT>(f));DrawTextW(dc,str,-1,&r,flags|DT_NOPREFIX);RestoreDC(dc,s);}
inline void dot(HDC dc,RECT r,COLORREF color,COLORREF border){int s=SaveDC(dc);SelectObject(dc,GetStockObject(DC_BRUSH));SelectObject(dc,GetStockObject(DC_PEN));SetDCBrushColor(dc,color);SetDCPenColor(dc,border);Ellipse(dc,r.left,r.top,r.right,r.bottom);RestoreDC(dc,s);}
inline LRESULT colors(UINT msg,WPARAM w,LPARAM l){auto dc=reinterpret_cast<HDC>(w);auto h=reinterpret_cast<HWND>(l);bool edit=msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX; wchar_t cls[32]{};GetClassNameW(h,cls,32);if(lstrcmpiW(cls,L"Edit")==0)edit=true;SetTextColor(dc,IsWindowEnabled(h)?fg:disabled);SetBkColor(dc,edit?field:bg);SetBkMode(dc,OPAQUE);return reinterpret_cast<LRESULT>(edit?field_brush():brush());}
// Small monochrome vector icons; all geometry is drawn with native GDI.
// A single consistent 24-unit outline grid; native GDI, no font glyphs or assets.
// Render a small coverage mask at 4x the target pixel size, then average its
// pixels into the actual button background. No persistent bitmap or GDI+ DLL.
inline void module_icon(HDC dc,int cx,int cy,int size,int index,COLORREF ink=fg,COLORREF paper=bg){
 GlyphCanvas c(dc,cx,cy,size,ink,paper,40,2);
 if(index==0){c.circle(20,20,8);c.line(20,3,20,8);c.line(20,32,20,37);c.line(3,20,8,20);c.line(32,20,37,20);c.line(8,8,12,12);c.line(28,28,32,32);c.line(8,32,12,28);c.line(28,12,32,8);}
 else if(index==1){c.curve(17,16,{{9,14},{9,4},{16,3},{23,2},{30,9},{24,15}});c.line(24,15,22,17);c.curve(25,19,{{31,14},{39,19},{36,26},{34,33},{24,35},{22,27}});c.line(22,27,22,23);c.curve(17,25,{{19,33},{10,38},{5,31},{1,25},{4,16},{12,18}});c.line(12,18,16,20);c.circle(20,20,4);}
 else if(index==2){for(int i=0;i<3;++i){int y=9+11*i,x=i==0?14:i==1?27:18;c.line(4,y,x-4,y);c.line(x+4,y,36,y);c.circle(x,y,4);}}
 else if(index==3){c.curve(5,29,{{-1,16},{7,5},{20,5},{33,5},{41,16},{35,29},{35,32},{32,32},{32,32}});c.line(32,32,8,32);c.curve(8,32,{{5,32},{5,31},{5,29}});c.line(20,8,20,11);c.line(9,14,12,17);c.line(31,14,28,17);c.line(20,26,28,15);c.filled_circle(20,26,3);}
 else if(index==4){c.rounded(9,9,31,31,8);for(int p:{14,20,26}){c.line(p,4,p,9);c.line(p,31,p,36);c.line(4,p,9,p);c.line(31,p,36,p);}c.solid({{22,13},{15,21},{21,21},{18,27},{26,18},{20,18}});}

}
inline void emblem(HDC dc,int cx,int cy,int size,COLORREF ink,COLORREF paper){
 GlyphCanvas c(dc,cx,cy,size,ink,paper,64,1);
 c.solid({{3,2},{15,19},{30,32},{32,62},{21,47},{21,36},{14,29},{14,46},{3,35}});
 c.solid({{61,2},{49,19},{34,32},{32,62},{43,47},{43,36},{50,29},{50,46},{61,35}});
}
inline void cooling_icon(HDC dc,int cx,int cy,int size,int index,COLORREF ink,COLORREF paper){
 if(index==1){module_icon(dc,cx-size/4,cy,size/2,1,ink,paper);GlyphCanvas c(dc,cx+size/4,cy,size/2,ink,paper);c.path({{4,10},{12,2},{20,10}});c.line(12,2,12,22);return;}
 GlyphCanvas c(dc,cx,cy,size,ink,paper,24,2);
 if(index==0){c.curve(3,10,{{3,2},{13,1},{19,5}});c.path({{22,2},{22,8},{16,8}});c.line(19,5,22,8);c.curve(21,14,{{21,22},{11,23},{5,19}});c.path({{2,22},{2,16},{8,16}});c.line(5,19,2,16);}
 else if(index==2){for(int i=0;i<3;++i){int y=5+7*i,x=i==0?8:i==1?16:10;c.line(2,y,x-3,y);c.line(x+3,y,22,y);c.circle(x,y,3);}}
 else{c.rounded(5,2,11,17,6);c.circle(8,18,5);c.line(8,7,8,18);c.filled_circle(8,18,2);c.path({{15,20},{18,14},{21,15},{23,7}});}
}
// RGB destination icons share the same vector renderer as navigation.
inline void rgb_device_icon(HDC dc,int cx,int cy,int size,int index,COLORREF ink=fg,COLORREF paper=bg){
 if(index==2){{GlyphCanvas c(dc,cx,cy,size,ink,paper,32,2);c.rounded(5,3,27,24,3);c.path({{5,24},{1,29},{31,29},{27,24}});}emblem(dc,cx,cy-size/12,size*45/100,ink,paper);return;}
 GlyphCanvas c(dc,cx,cy,size,ink,paper,32,2);
 if(index==0){c.rounded(2,6,30,26,5);if(size<=20){for(int x:{8,16,24})c.line(x,12,x+2,12);}else{for(int y:{11,16})for(int x:{6,11,16,21,26})c.line(x,y,x+1,y);}c.line(8,21,24,21);}
 else if(index==1){c.rounded(5,5,27,27,7);c.curve(10,20,{{4,12},{11,8},{16,8},{21,8},{28,12},{22,20}});c.line(16,17,21,11);c.filled_circle(16,17,1);}

}
inline void rgb_label_icon(HDC dc,int cx,int cy,int size,unsigned kind,COLORREF ink=fg,COLORREF paper=bg){
 if(kind==3){module_icon(dc,cx,cy,size,0,ink,paper);return;}
 GlyphCanvas c(dc,cx,cy,size,ink,paper,24,2);
 if(kind==2){c.path({{10,2},{12,9},{19,11},{12,13},{10,20},{8,13},{1,11},{8,9},{10,2}});c.line(19,2,19,6);c.line(17,4,21,4);c.line(20,17,20,23);c.line(17,20,23,20);}
 else if(kind==4){c.path({{3,18},{12,6},{21,18}});c.line(12,6,12,22);}
 else{c.path({{2,12},{8,6},{8,18},{2,12}});c.path({{22,12},{16,6},{16,18},{22,12}});}
}
inline void power_icon(HDC dc,int cx,int cy,int size,int index,COLORREF paper,COLORREF ink=fg){GlyphCanvas c(dc,cx,cy,size,ink,paper,40,2);if(index<2){c.rounded(8,8,32,32,6);for(int p:{13,20,27}){c.line(p,3,p,8);c.line(p,32,p,37);c.line(3,p,8,p);c.line(32,p,37,p);}if(index==0)c.path({{12,22},{16,22},{19,15},{23,25},{26,18},{29,18}});else c.solid({{22,12},{14,22},{20,22},{17,29},{27,18},{21,18}});}else{c.rounded(3,9,37,32,6);for(int x:{13,27}){c.circle(x,20,7);c.filled_circle(x,20,2);if(size>20){c.line(x,16,x+2,14);c.line(x+4,20,x+6,22);c.line(x,24,x-2,26);c.line(x-4,20,x-6,18);}}c.path({{8,32},{8,36},{22,36},{22,32}});c.line(3,5,3,36);}}
inline void text_font(HDC dc,HFONT font,const wchar_t* value,RECT r,UINT flags,COLORREF color=fg){int s=SaveDC(dc);SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);DrawTextW(dc,value,-1,&r,flags|DT_NOPREFIX);RestoreDC(dc,s);}
using action_geometry::ActionIcon;
using action_geometry::action_glyph;
inline void paint_action(HWND h,HDC dc,ActionIcon icon){RECT r{};GetClientRect(h,&r);const auto state=SendMessageW(h,BM_GETSTATE,0,0);const auto paper=(state&BST_PUSHED)?RGB(225,225,225):tab;const auto ink=IsWindowEnabled(h)?fg:disabled;fill(dc,r,bg);rounded(dc,r,scale(h,7),paper,GetFocus()==h?outline:line);wchar_t t[256]{};GetWindowTextW(h,t,256);std::wstring title=t;bool header=false,expanded=false;if(!title.empty()&&(title.back()==L'▾'||title.back()==L'▴')){header=true;expanded=title.back()==L'▴';title.pop_back();if(!title.empty()&&title.back()==L' ')title.pop_back();}
 int save=SaveDC(dc);if(auto f=SendMessageW(h,WM_GETFONT,0,0))SelectObject(dc,reinterpret_cast<HFONT>(f));SIZE extent{};GetTextExtentPoint32W(dc,title.c_str(),static_cast<int>(title.size()),&extent);RestoreDC(dc,save);int n=scale(h,16),gap=scale(h,6),width=r.right-r.left,cy=(r.top+r.bottom)/2;int start=header?scale(h,10):(std::max)(scale(h,4),(width-static_cast<int>(extent.cx)-n-gap)/2);{GlyphCanvas c(dc,start+n/2,cy,n,ink,paper);action_glyph(c,icon);}RECT text=r;text.left=start+n+gap;text.right-=header?scale(h,27):scale(h,4);label(dc,h,title.c_str(),text,(header?DT_CENTER:DT_LEFT)|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS,ink);if(header){GlyphCanvas c(dc,width-scale(h,15),cy,scale(h,15),ink,paper);if(expanded)c.path({{5,15},{12,8},{19,15}});else c.path({{5,9},{12,16},{19,9}});}}
inline LRESULT CALLBACK action_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){if(m==WM_NCDESTROY){RemoveWindowSubclass(h,action_proc,id);return DefSubclassProc(h,m,w,l);}if(m==WM_PAINT){PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);paint_action(h,dc,static_cast<ActionIcon>(data));EndPaint(h,&ps);return 0;}if(m==WM_PRINTCLIENT){paint_action(h,reinterpret_cast<HDC>(w),static_cast<ActionIcon>(data));return 0;}if(m==WM_ERASEBKGND)return TRUE;auto result=DefSubclassProc(h,m,w,l);switch(m){case WM_SETTEXT:case WM_SETFONT:case WM_ENABLE:case WM_SETFOCUS:case WM_KILLFOCUS:case WM_SIZE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_KEYDOWN:case WM_KEYUP:case BM_SETSTATE:if(IsWindow(h))InvalidateRect(h,nullptr,FALSE);break;}return result;}
inline void action_button(HWND h,ActionIcon icon){SetWindowSubclass(h,action_proc,77,static_cast<DWORD_PTR>(icon));InvalidateRect(h,nullptr,FALSE);}
inline void profile_icon(HDC dc,int cx,int cy,int size,int index,COLORREF ink=fg,COLORREF paper=bg){
 GlyphCanvas c(dc,cx,cy,size,ink,paper,predator_geometry::grid,predator_geometry::stroke);predator_geometry::profile(c,index);
}
inline void osd_icon(HDC dc,int cx,int cy,int size,int state,COLORREF ink,COLORREF paper){GlyphCanvas c(dc,cx,cy,size,ink,paper,predator_geometry::grid,predator_geometry::stroke);predator_geometry::osd(c,state);}
enum Kind:UINT_PTR {Combo=1, Slider, Tabs, Divider, Edit, Text};
inline void draw_combo_item(const DRAWITEMSTRUCT& d){draw_rounded_dropdown_item(d);}
inline LRESULT CALLBACK paint(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR kind,DWORD_PTR data){
 if(m==WM_NCDESTROY){RemoveWindowSubclass(h,paint,kind);return DefSubclassProc(h,m,w,l);}
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);RECT r{};GetClientRect(h,&r);fill(dc,r,bg);const bool enabled=IsWindowEnabled(h)!=FALSE;const auto ink=enabled?(kind==Text&&data==1?muted:fg):disabled;const int p=scale(h,1);wchar_t s[256]{};GetWindowTextW(h,s,256);
  if(kind==Slider){RECT thumb{},channel{};SendMessageW(h,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));SendMessageW(h,TBM_GETCHANNELRECT,0,reinterpret_cast<LPARAM>(&channel));int x=(thumb.left+thumb.right)/2,y=(thumb.top+thumb.bottom)/2;int left=channel.left,right=channel.right;RECT bar{left,y-scale(h,2),right,y+scale(h,2)};rounded(dc,bar,scale(h,4),line,line);bar.right=(std::max)(left,(std::min)(right,x));if(bar.right>bar.left)rounded(dc,bar,scale(h,4),enabled?RGB(225,225,225):RGB(245,245,245),enabled?RGB(225,225,225):RGB(245,245,245));int rad=scale(h,8);dot(dc,{x-rad,y-rad,x+rad,y+rad},white,GetFocus()==h?outline:line);}
  else if(kind==Tabs){int cur=TabCtrl_GetCurSel(h);for(int i=0;i<TabCtrl_GetItemCount(h);++i){RECT t{};if(!TabCtrl_GetItemRect(h,i,&t))continue;InflateRect(&t,-p,-p);TCITEMW item{};item.mask=TCIF_TEXT;item.pszText=s;item.cchTextMax=256;TabCtrl_GetItem(h,i,&item);const auto paper=i==cur&&(data==2||data==3)?RGB(231,242,251):tab;rounded(dc,t,scale(h,9),paper,i==cur?outline:line);if(data==2||data==3){int saved=SaveDC(dc);if(auto f=SendMessageW(h,WM_GETFONT,0,0))SelectObject(dc,reinterpret_cast<HFONT>(f));SIZE e{};GetTextExtentPoint32W(dc,s,lstrlenW(s),&e);RestoreDC(dc,saved);int icon=scale(h,data==3?20:26),gap=scale(h,5);int left=t.left+(std::max)(scale(h,3),(static_cast<int>(t.right-t.left-e.cx)-icon-gap)/2);if(data==3)cooling_icon(dc,left+icon/2,(t.top+t.bottom)/2,icon,i,enabled?(i==cur?blue:fg):disabled,paper);else rgb_device_icon(dc,left+icon/2,(t.top+t.bottom)/2,icon,i,enabled?(i==cur?blue:fg):disabled,paper);t.left=left+icon+gap;label(dc,h,s,t,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS,ink);}else label(dc,h,s,t,DT_CENTER|DT_VCENTER|DT_SINGLELINE,ink);}}
  else if(kind==Divider){fill(dc,r,line);}
  else if(kind==Text){const auto style=GetWindowLongPtrW(h,GWL_STYLE);const auto type=style&SS_TYPEMASK;const UINT align=type==SS_RIGHT?DT_RIGHT:type==SS_CENTER?DT_CENTER:DT_LEFT;if(data>=2){int n=scale(h,16);rgb_label_icon(dc,r.left+n/2,(r.top+r.bottom)/2,n,static_cast<unsigned>(data),ink);r.left+=n+scale(h,5);}label(dc,h,s,r,align|((style&SS_NOPREFIX)?DT_WORDBREAK|DT_NOPREFIX:DT_SINGLELINE)|((style&SS_ENDELLIPSIS)?DT_END_ELLIPSIS:0),ink);}
  EndPaint(h,&ps);return 0;
 }
 auto result=DefSubclassProc(h,m,w,l);
 switch(m){case WM_SETTEXT:case WM_SETFONT:case WM_ENABLE:case WM_SETFOCUS:case WM_KILLFOCUS:case WM_SIZE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_KEYDOWN:case WM_KEYUP:case BM_SETCHECK:case CB_SETCURSEL:case TBM_SETPOS:case TCM_SETCURSEL:if(IsWindow(h))InvalidateRect(h,nullptr,FALSE);break;case WM_MOUSEMOVE:if(w&MK_LBUTTON)if(IsWindow(h))InvalidateRect(h,nullptr,FALSE);break;}
 return result;
}
inline DWORD style_for(const wchar_t* cls,DWORD style){if(lstrcmpiW(cls,dropdown_class_name)==0)return rounded_dropdown_style(style);return style;}
inline void attach(HWND h,const wchar_t* cls,DWORD style){if(lstrcmpiW(cls,L"Button")==0&&(style&BS_TYPEMASK)==BS_AUTOCHECKBOX){rounded_checkbox::attach(h);return;}UINT_PTR k=0;if(is_rounded_dropdown(h)){style_rounded_dropdown(h);return;}else if(lstrcmpiW(cls,TRACKBAR_CLASSW)==0)k=Slider;else if(lstrcmpiW(cls,WC_TABCONTROLW)==0)k=Tabs;else if(lstrcmpiW(cls,L"Static")==0){const auto type=style&SS_TYPEMASK;if(type==SS_ETCHEDHORZ||type==SS_ETCHEDVERT)k=Divider;else if(type==SS_LEFT||type==SS_CENTER||type==SS_RIGHT)k=Text;}else if(lstrcmpiW(cls,L"Edit")==0&&!(style&ES_MULTILINE)){style_input(h);return;}if(k)SetWindowSubclass(h,paint,k,0);}

inline void help_label(HWND h,HFONT font){SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);SetWindowSubclass(h,paint,Text,1);InvalidateRect(h,nullptr,FALSE);}
}
