// Generalized from EliteHotkeys v0.2.40 Osd.cpp, by Abel Elias Ledo Amachi.
#include "LedoGDIToast.hpp"
#include "LedoGDIResources.hpp"
#include "LedoGDIOsdPosition.hpp"
#include <algorithm>
#include <cwchar>
namespace ledo_gdi {
namespace { constexpr wchar_t name[]=L"LedoGDIEngine.TextToast.v1"; constexpr UINT_PTR expiry=1; }
LRESULT CALLBACK TextToast::proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
 if(m==WM_NCCREATE){auto self=static_cast<TextToast*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));self->hwnd_=w;}
 auto self=reinterpret_cast<TextToast*>(GetWindowLongPtrW(w,GWLP_USERDATA));
 switch(m){
 case WM_TIMER: if(self&&wp==expiry){const auto now=GetTickCount64();if(now>=self->deadline_)self->close();else if(!SetTimer(w,expiry,static_cast<UINT>(self->deadline_-now),nullptr))self->close();return 0;}break;
 case WM_NCHITTEST:return HTTRANSPARENT;
 case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PaintScope paint(w);if(!paint.dc())return 0;RECT r{};GetClientRect(w,&r);auto dc=paint.dc();if(self&&self->painter_){self->painter_(dc,r,GetDpiForWindow(w),self->state_);return 0;}SetDCBrushColor(dc,RGB(30,30,30));FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(245,245,245));auto old=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));wchar_t text[256]{};GetWindowTextW(w,text,256);InflateRect(&r,-10,-4);DrawTextW(dc,text,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);if(old)SelectObject(dc,old);return 0;}
 case WM_NCDESTROY:KillTimer(w,expiry);if(self&&self->hwnd_==w){self->hwnd_=nullptr;self->region_width_=self->region_height_=self->region_radius_=0;}SetWindowLongPtrW(w,GWLP_USERDATA,0);break;
 }
 return DefWindowProcW(w,m,wp,lp);
}
bool TextToast::show(HWND reference,const wchar_t* msg,unsigned duration) noexcept {return show_impl(reference,msg,duration,nullptr,0);}
bool TextToast::show_icon(HWND reference,const wchar_t* label,IconPainter painter,int state,unsigned duration) noexcept {return painter&&show_impl(reference,label,duration,painter,state);}
bool TextToast::show_impl(HWND reference,const wchar_t* msg,unsigned duration,IconPainter painter,int state) noexcept {
 if(!msg||!*msg||duration==0||duration>60000)return false;
 MONITORINFO mi{};mi.cbSize=sizeof(mi);auto monitor=reference?MonitorFromWindow(reference,MONITOR_DEFAULTTOPRIMARY):MonitorFromPoint(POINT{0,0},MONITOR_DEFAULTTOPRIMARY);if(!GetMonitorInfoW(monitor,&mi))return false;
 const auto dpi=reference?GetDpiForWindow(reference):GetDpiForSystem();const auto px=[&](int n){return MulDiv(n,dpi?dpi:96,96);};
 const auto bounds=osd_bounds(mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,px(painter?156:240),px(painter?156:48));
 const auto x=bounds.x,y=bounds.y,width=bounds.width,height=bounds.height;if(width<=0||height<=0)return false;
 const bool visual_change=painter_!=painter||state_!=state;painter_=painter;state_=state;
 wchar_t text[256]{};lstrcpynW(text,msg,256);
 if(!hwnd_){WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=name;if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
  auto w=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED,name,text,WS_POPUP,x,y,width,height,nullptr,nullptr,wc.hInstance,this);if(!w)return false;
  if(!SetLayeredWindowAttributes(w,0,245,LWA_ALPHA)){close();return false;}
 }else{wchar_t current[256]{};GetWindowTextW(hwnd_,current,256);if(std::wcscmp(current,text)!=0){SetWindowTextW(hwnd_,text);InvalidateRect(hwnd_,nullptr,FALSE);}else if(visual_change)InvalidateRect(hwnd_,nullptr,FALSE);}
 RECT before{};if(GetWindowRect(hwnd_,&before)&&(before.left!=x||before.top!=y||before.right-before.left!=width||before.bottom-before.top!=height))SetWindowPos(hwnd_,nullptr,x,y,width,height,SWP_NOZORDER|SWP_NOACTIVATE);
 // Update region only when dimensions differ or a new window has no region.
 const int radius=px(14);
 if(region_width_!=width||region_height_!=height||region_radius_!=radius){auto region=CreateRoundRectRgn(0,0,width+1,height+1,radius,radius);if(region){if(SetWindowRgn(hwnd_,region,FALSE)){region_width_=width;region_height_=height;region_radius_=radius;}else DeleteObject(region);}}
 deadline_=GetTickCount64()+duration;if(!SetTimer(hwnd_,expiry,duration,nullptr)){close();return false;}if(!IsWindowVisible(hwnd_))ShowWindow(hwnd_,SW_SHOWNOACTIVATE);return true;
}
void TextToast::close() noexcept {if(hwnd_)DestroyWindow(hwnd_);}
}
