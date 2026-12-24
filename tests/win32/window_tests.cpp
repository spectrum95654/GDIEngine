#include "GDIWindow.hpp"
#include "GDITheme.hpp"
#include <cassert>
using namespace gdi_engine;
static_assert(header_height==28&&header_icon_size==22&&header_button_width==26&&header_button_height==24&&header_button_radius==6&&header_action_icon_size==14&&header_gap==2);
namespace {
unsigned clicked=0;LRESULT CALLBACK host_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_COMMAND&&HIWORD(w)==BN_CLICKED&&LOWORD(w)==123){++clicked;return 0;}
 return DefWindowProcW(h,m,w,l);
}
void draw_test(HDC dc,RECT r,COLORREF ink,COLORREF paper,void*){GlyphCanvas c(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,r.right-r.left,ink,paper);c.circle(12,12,8);}
}
int main(){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 WNDCLASSW wc{};wc.lpfnWndProc=host_proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"GDI.Header.Test";assert(RegisterClassW(&wc));
 auto h=CreateWindowW(wc.lpszClassName,L"Test",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,0,0,600,300,nullptr,nullptr,wc.hInstance,nullptr);assert(h);
 HeaderButton actions[]={{123,L"Actualizar",HeaderCommand::Action,draw_test},{0,L"Cerrar",HeaderCommand::Close}};
 WindowHeader header;HeaderConfig cfg{L"PredatorNative x64",L"By Abel Elias Ledo Amachi",LoadIconW(nullptr,IDI_APPLICATION),false,actions,2};
 assert(header.create(h,cfg));assert(tracked_gui_count()==1);assert(track_gui_lifetime(h)&&tracked_gui_count()==1);
 auto second=CreateWindowW(wc.lpszClassName,L"Second",WS_OVERLAPPEDWINDOW,0,0,200,200,nullptr,nullptr,wc.hInstance,nullptr);assert(second&&track_gui_lifetime(second)&&tracked_gui_count()==2);DestroyWindow(second);assert(tracked_gui_count()==1);header.place(500,96);assert(header.height()==28&&header.content_top()==30);
 RECT r{};assert(GetClientRect(header.hwnd(),&r)&&r.bottom==28);
 assert(header.button(0)&&header.button(1));
 for(unsigned i=0;i<2;++i)assert(GetClientRect(header.button(i),&r)&&r.right==scale(header_button_width,96)&&r.bottom==scale(header_button_height,96));
 const auto first_button=header.button(0),close_button=header.button(1);
 header.set_status(NoticeKind::Success,L"Perfil aplicado");assert(header.button(0)==first_button&&header.button(1)==close_button);
 ValidateRect(header.hwnd(),nullptr);header.set_status(NoticeKind::Success,L"Perfil aplicado");assert(!GetUpdateRect(header.hwnd(),nullptr,FALSE));
 header.set_status(NoticeKind::Error,L"Error de lectura");header.set_status(NoticeKind::Info,nullptr);
 header.set_right_text(L"12:34",48);ValidateRect(header.hwnd(),nullptr);header.set_right_text(L"12:34",48);assert(!GetUpdateRect(header.hwnd(),nullptr,FALSE));
 header.set_right_text(L"12:35",48);assert(header.button(0)==first_button&&header.button(1)==close_button);header.set_right_text(nullptr);
 SendMessageW(header.button(0),BM_CLICK,0,0);assert(clicked==1);
 header.set_enabled(0,false);assert(!IsWindowEnabled(header.button(0)));header.set_enabled(0,true);assert(IsWindowEnabled(header.button(0)));
 header.place(100,96);assert(!(GetWindowLongPtrW(header.button(0),GWL_STYLE)&WS_VISIBLE));assert(GetWindowLongPtrW(header.button(1),GWL_STYLE)&WS_VISIBLE);
 header.place(500,144);assert(header.height()==42&&header.content_top()==45);
 for(unsigned i=0;i<2;++i)assert(GetClientRect(header.button(i),&r)&&r.right==scale(header_button_width,144)&&r.bottom==scale(header_button_height,144));
 // Group independent sibling moves and hide/show without changing their Z order.
 {auto a=CreateWindowW(L"STATIC",L"A",WS_CHILD,0,0,1,1,h,nullptr,wc.hInstance,nullptr);
  auto b=CreateWindowW(L"STATIC",L"B",WS_CHILD,0,0,1,1,h,nullptr,wc.hInstance,nullptr);assert(a&&b);
  {LiveLayoutScope live;ChildLayoutBatch batch(h);batch.set(a,10,70,100,30);batch.set(b,120,70,120,30);batch.commit();place(b,130,75,130,31);}
  RECT ar{},br{};GetClientRect(a,&ar);GetClientRect(b,&br);assert(ar.right==100&&ar.bottom==30&&br.right==130&&br.bottom==31);
  assert((GetWindowLongPtrW(a,GWL_STYLE)&WS_VISIBLE)&&(GetWindowLongPtrW(b,GWL_STYLE)&WS_VISIBLE));
  {ChildLayoutBatch batch(h);batch.hide(a);batch.set(b,130,75,130,31);batch.commit();}
  assert(!(GetWindowLongPtrW(a,GWL_STYLE)&WS_VISIBLE)&&(GetWindowLongPtrW(b,GWL_STYLE)&WS_VISIBLE));DestroyWindow(a);DestroyWindow(b);
 }
 header.set_dark(true);header.set_dark(false);
 // Exercise paint into an offscreen DC, independent of monitor visibility.
 auto dc=CreateCompatibleDC(nullptr);assert(dc);auto bmp=CreateBitmap(80,80,1,32,nullptr);assert(bmp);auto old=SelectObject(dc,bmp);assert(old&&old!=HGDI_ERROR);
 DRAWITEMSTRUCT di{};di.CtlID=2;di.CtlType=ODT_BUTTON;di.hwndItem=header.button(1);di.hDC=dc;assert(GetClientRect(header.button(1),&di.rcItem));
 SendMessageW(header.hwnd(),WM_DRAWITEM,2,reinterpret_cast<LPARAM>(&di));
 // Header corners use the explicit host background, not the generic window palette.
 if(effective_window_theme(false).selected_text==CLR_INVALID){
  const auto fallback=window_theme(false).background;
  assert(GetPixel(dc,0,0)==fallback);
  assert(set_container_background(h,RGB(255,255,255)));
  assert(control_background(header.hwnd(),fallback)==RGB(255,255,255));
  SendMessageW(header.hwnd(),WM_DRAWITEM,2,reinterpret_cast<LPARAM>(&di));
  assert(GetPixel(dc,0,0)==RGB(255,255,255));
  assert(set_container_background(h,RGB(25,25,25)));header.set_dark(true);
  SendMessageW(header.hwnd(),WM_DRAWITEM,2,reinterpret_cast<LPARAM>(&di));
  assert(GetPixel(dc,0,0)==RGB(25,25,25));
  assert(set_container_background(h,CLR_INVALID));header.set_dark(false);
  SendMessageW(header.hwnd(),WM_DRAWITEM,2,reinterpret_cast<LPARAM>(&di));
  assert(GetPixel(dc,0,0)==fallback);
 }
 const auto before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
 for(int i=0;i<100;++i){di.itemState=(i%2)?ODS_SELECTED:0;SendMessageW(header.hwnd(),WM_DRAWITEM,2,reinterpret_cast<LPARAM>(&di));}
 assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<=before+2);
 SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
 // Parent destruction clears all borrowed HWNDs before the C++ owner dies.
 header.set_right_text(L"23:59",48);
 DestroyWindow(h);assert(!header.hwnd()&&!header.button(0)&&tracked_gui_count()==0);assert(shared_icon_workspace().coverage_bytes()==0&&shared_icon_workspace().composition_bytes()==0);
 // Reuse the same C++ owner: WM_NCDESTROY must clear the optional right text.
 h=CreateWindowW(wc.lpszClassName,L"Recreated",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,0,0,600,300,nullptr,nullptr,wc.hInstance,nullptr);assert(h);
 assert(header.create(h,cfg));header.place(500,96);
 // Win32 does not guarantee a pending update region for a hidden window tree.
 // Show the recreated host before testing invalidation, just as for other controls.
 ShowWindow(h,SW_SHOWNOACTIVATE);assert(IsWindowVisible(header.hwnd()));
 UpdateWindow(h);UpdateWindow(header.hwnd());
 assert(ValidateRect(header.hwnd(),nullptr));
 assert(!GetUpdateRect(header.hwnd(),nullptr,FALSE));
 // The same text from the previous lifetime must be treated as new.
 header.set_right_text(L"23:59",48);assert(GetUpdateRect(header.hwnd(),nullptr,FALSE));
 assert(ValidateRect(header.hwnd(),nullptr));
 header.set_right_text(L"23:59",48);assert(!GetUpdateRect(header.hwnd(),nullptr,FALSE));
 // Fixed-width clock updates must invalidate only the reserved text rectangle.
 const int widths[]={header_button_width,header_button_width};
 const auto clock=header_layout(500,96,widths,2,true,header_height,0,48).right_text;
 assert(clock.width==48);
 header.set_right_text(L"00:00",48);RECT dirty{};
 assert(GetUpdateRect(header.hwnd(),&dirty,FALSE));
 assert(dirty.left==clock.x&&dirty.top==clock.y&&dirty.right==clock.x+clock.width&&dirty.bottom==clock.y+clock.height);
 assert(ValidateRect(header.hwnd(),nullptr));
 header.set_right_text(nullptr);assert(GetUpdateRect(header.hwnd(),nullptr,FALSE));
 header.destroy();assert(!header.hwnd()&&!header.button(0));
 DestroyWindow(h);assert(tracked_gui_count()==0);
}
