#include "LedoGDIDesktop.hpp"
#include "LedoGDIDropdown.hpp"
#include "LedoGDIToast.hpp"
#include "LedoGDIPredator.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){auto inst=GetModuleHandleW(nullptr);
 HWND parent=CreateWindowW(L"STATIC",L"Test",WS_OVERLAPPEDWINDOW,0,0,320,240,nullptr,nullptr,inst,nullptr);assert(parent);
 HWND combo=create_rounded_dropdown(parent,1,dropdown_light_theme(),WS_TABSTOP|CBS_SORT);assert(combo);
 assert(add_option(combo,L"Z",100));assert(add_option(combo,L"A",0xffffffffu));std::uint32_t value=0;assert(select_option(combo,100));assert(selected_option(combo,value)&&value==100);assert(select_option(combo,0xffffffffu));assert(selected_option(combo,value)&&value==0xffffffffu);assert(!select_option(combo,9));assert(!selected_option(combo,value));
 WindowFonts fonts(96);fonts.apply(parent);int ids[]={1};show_group(parent,ids,1,false);assert(!(GetWindowLongPtrW(combo,GWL_STYLE)&WS_VISIBLE));show_group(parent,ids,1,true);assert(GetWindowLongPtrW(combo,GWL_STYLE)&WS_VISIBLE);assert(resize_client(parent,300,200));
 TextToast toast;assert(toast.show(parent,L"Test",1500));assert(toast.visible());assert(toast.show(parent,L"Test",1500));assert(toast.show_icon(parent,L"Eco",draw_osd_surface,4));assert(toast.visible());toast.close();assert(!toast.visible());FloatingNotice notice;FloatingNoticeConfig cfg;cfg.title=L"Prueba";cfg.message=L"Notificación persistente";cfg.duration_ms=0;cfg.progress=40;assert(notice.show(parent,cfg)&&notice.visible());notice.set_progress(75);notice.close();assert(!notice.visible());cfg.height=1;assert(!notice.show(parent,cfg));cfg.height=124;cfg.position=NoticePosition::Anchored;cfg.anchor=combo;cfg.progress=-1;ShowWindow(parent,SW_SHOWNOACTIVATE);place(combo,10,10,200,27);assert(notice.show(parent,cfg));assert(notice.hwnd());RECT a{},b{};assert(GetWindowRect(combo,&a)&&GetWindowRect(notice.hwnd(),&b));assert(b.right>b.left&&b.bottom>b.top);SendMessageW(notice.hwnd(),WM_KEYDOWN,VK_ESCAPE,0);assert(!notice.visible());DestroyWindow(parent);return 0;
}
