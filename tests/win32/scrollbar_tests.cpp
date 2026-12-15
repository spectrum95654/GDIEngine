#include "LedoGDIScrollBar.hpp"
#include "LedoGDIResources.hpp"
#include <cassert>
using namespace ledo_gdi;
namespace {int notices=0,last=0;LRESULT CALLBACK host(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_NOTIFY){auto* n=reinterpret_cast<ScrollNotification*>(l);if(n->hdr.code==LEDO_GDI_SCROLL_CHANGED){++notices;last=n->position;return 0;}}return DefWindowProcW(h,m,w,l);}}
int main(){
 WNDCLASSW wc{};wc.lpfnWndProc=host;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"LedoGDI.Scroll.Test";assert(RegisterClassW(&wc));
 auto parent=CreateWindowW(wc.lpszClassName,L"Test",WS_OVERLAPPEDWINDOW,0,0,500,300,nullptr,nullptr,wc.hInstance,nullptr);assert(parent);
 ScrollBar v,h;assert(v.create(parent,100,Axis::Vertical));assert(h.create(parent,101,Axis::Horizontal));
 v.place(300,0,200,96);h.place(0,200,300,144);RECT r{};GetClientRect(v.hwnd(),&r);assert(r.right==14&&r.bottom==200);GetClientRect(h.hwnd(),&r);assert(r.right==300&&r.bottom==21);
 assert(v.set_range(1000,200,20)==0);assert(GetWindowLongPtrW(v.hwnd(),GWL_STYLE)&WS_VISIBLE);
 SendMessageW(v.hwnd(),WM_KEYDOWN,VK_DOWN,0);assert(v.position()==20&&notices==1&&last==20);
 SendMessageW(v.hwnd(),WM_KEYDOWN,VK_END,0);assert(v.position()==800&&last==800);
 v.set_position(0);assert(notices==2);SendMessageW(v.hwnd(),WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(7,150));assert(v.position()==200&&last==200);
 h.set_range(1000,300,10);SendMessageW(h.hwnd(),WM_KEYDOWN,VK_RIGHT,0);assert(h.position()==10);
 v.set_range(100,200);assert(v.position()==0&&!(GetWindowLongPtrW(v.hwnd(),GWL_STYLE)&WS_VISIBLE));
 auto dc=CreateCompatibleDC(nullptr);assert(dc);GdiOwner<HBITMAP> bmp(CreateBitmap(320,240,1,32,nullptr));assert(bmp);auto old=SelectObject(dc,bmp.get());assert(old&&old!=HGDI_ERROR);
 paint_scrollbar(dc,{0,0,14,200},light_theme(),Axis::Vertical,96,{20,40});auto before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
 for(int i=0;i<100;++i){paint_scrollbar(dc,{0,0,14,200},light_theme(),Axis::Vertical,96,{i,40},i%2!=0);paint_scrollbar(dc,{0,200,300,221},dark_theme(),Axis::Horizontal,144,{i,60},true);}
 assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<=before+2);SelectObject(dc,old);DeleteDC(dc);
 DestroyWindow(parent);assert(!v.hwnd()&&!h.hwnd());
}
