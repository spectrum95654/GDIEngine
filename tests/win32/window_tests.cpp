#include "LedoGDIWindow.hpp"
#include <cassert>
using namespace ledo_gdi;
namespace {
unsigned clicked=0;LRESULT CALLBACK host_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_COMMAND&&HIWORD(w)==BN_CLICKED&&LOWORD(w)==123){++clicked;return 0;}
 return DefWindowProcW(h,m,w,l);
}
void draw_test(HDC dc,RECT r,COLORREF ink,COLORREF paper,void*){GlyphCanvas c(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,r.right-r.left,ink,paper);c.circle(12,12,8);}
}
int main(){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 WNDCLASSW wc{};wc.lpfnWndProc=host_proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"LedoGDI.Header.Test";assert(RegisterClassW(&wc));
 auto h=CreateWindowW(wc.lpszClassName,L"Test",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,0,0,600,300,nullptr,nullptr,wc.hInstance,nullptr);assert(h);
 HeaderButton actions[]={{123,L"Actualizar",HeaderCommand::Action,draw_test},{0,L"Cerrar",HeaderCommand::Close}};
 WindowHeader header;HeaderConfig cfg{L"PredatorNative x64",L"By Abel Elias Ledo Amachi",LoadIconW(nullptr,IDI_APPLICATION),false,actions,2};
 assert(header.create(h,cfg));header.place(500,96);assert(header.height()==44);
 RECT r{};assert(GetClientRect(header.hwnd(),&r)&&r.bottom==44);
 assert(header.button(0)&&header.button(1));assert(GetClientRect(header.button(1),&r)&&r.right==34&&r.bottom==32);
 SendMessageW(header.button(0),BM_CLICK,0,0);assert(clicked==1);
 header.set_enabled(0,false);assert(!IsWindowEnabled(header.button(0)));header.set_enabled(0,true);assert(IsWindowEnabled(header.button(0)));
 header.place(100,96);assert(!(GetWindowLongPtrW(header.button(0),GWL_STYLE)&WS_VISIBLE));assert(GetWindowLongPtrW(header.button(1),GWL_STYLE)&WS_VISIBLE);
 header.place(500,144);assert(header.height()==66);assert(GetClientRect(header.button(1),&r)&&r.right==51&&r.bottom==48);
 header.set_dark(true);header.set_dark(false);
 // Exercise paint into an offscreen DC, independent of monitor visibility.
 auto dc=CreateCompatibleDC(nullptr);assert(dc);auto bmp=CreateBitmap(80,80,1,32,nullptr);assert(bmp);auto old=SelectObject(dc,bmp);assert(old&&old!=HGDI_ERROR);
 DRAWITEMSTRUCT di{};di.CtlID=2;di.CtlType=ODT_BUTTON;di.hwndItem=header.button(1);di.hDC=dc;di.rcItem={0,0,51,48};
 SendMessageW(header.hwnd(),WM_DRAWITEM,2,reinterpret_cast<LPARAM>(&di));
 const auto before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
 for(int i=0;i<100;++i){di.itemState=(i%2)?ODS_SELECTED:0;SendMessageW(header.hwnd(),WM_DRAWITEM,2,reinterpret_cast<LPARAM>(&di));}
 assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<=before+2);
 SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
 // Parent destruction clears all borrowed HWNDs before the C++ owner dies.
 DestroyWindow(h);assert(!header.hwnd()&&!header.button(0));
}
