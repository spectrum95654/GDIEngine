#include "GDIDesktop.hpp"
#include "GDIDropdown.hpp"
#include "GDIToast.hpp"
#include "GDIOsd.hpp"
#include "GDIPredator.hpp"
#include "GDIShellIcon.hpp"
#include <cassert>
using namespace gdi_engine;
int main(){auto inst=GetModuleHandleW(nullptr);
 HWND parent=CreateWindowW(L"STATIC",L"Test",WS_OVERLAPPEDWINDOW,0,0,320,240,nullptr,nullptr,inst,nullptr);assert(parent);
 HWND combo=create_rounded_dropdown(parent,1,dropdown_light_theme(),WS_TABSTOP|CBS_SORT);assert(combo);
 assert(add_option(combo,L"Z",100));assert(add_option(combo,L"A",0xffffffffu));std::uint32_t value=0;assert(select_option(combo,100));assert(selected_option(combo,value)&&value==100);assert(select_option(combo,0xffffffffu));assert(selected_option(combo,value)&&value==0xffffffffu);assert(!select_option(combo,9));assert(!selected_option(combo,value));
 WindowFonts fonts(96);fonts.apply(parent);LOGFONTW actual{};auto font=reinterpret_cast<HFONT>(SendMessageW(combo,WM_GETFONT,0,0));assert(font&&GetObjectW(font,sizeof(actual),&actual)==sizeof(actual));assert(actual.lfHeight==-12&&actual.lfWeight==FW_NORMAL&&lstrcmpW(actual.lfFaceName,default_font_face)==0);int ids[]={1};show_group(parent,ids,1,false);assert(!(GetWindowLongPtrW(combo,GWL_STYLE)&WS_VISIBLE));show_group(parent,ids,1,true);assert(GetWindowLongPtrW(combo,GWL_STYLE)&WS_VISIBLE);assert(resize_client(parent,300,200));
 TextToast toast;assert(toast.show(parent,L"Test",1500));assert(toast.visible());assert(toast.show(parent,L"Test",1500));assert(toast.show_icon(parent,L"Eco",draw_osd_surface,4));assert(toast.visible());assert(toast.show_battery(parent,85,false));assert(toast.show_battery(parent,85,true));assert(toast.show_battery_source(parent,72,false,L"En batería"));assert(toast.show_battery_source(parent,72,true,L"USB-PD"));assert(!toast.show_battery_source(parent,101,true,L"USB-PD"));assert(!toast.show_battery_source(parent,72,true,L""));assert(!toast.show_battery(parent,101,false));assert(toast.show_als(parent,true));assert(toast.show_als(parent,false));assert(toast.show_scroll_lock(parent,true));assert(toast.show_scroll_lock(parent,false));
 assert(!toast.show_osd(parent,OsdState::Count));assert(!toast.show_osd(parent,OsdState::Battery,-1));
 DibSurface preview;assert(preview.ensure(nullptr,192));ShellIcon shell_icon;assert(shell_icon.load_type(L".exe"));assert(shell_icon.draw(preview.dc(),{8,8,40,40}));
 for(bool dark:{false,true}){assert(set_window_theme(parent,dark));auto t=effective_window_theme(dark);
  for(unsigned i=0;i<osd_state_count;++i){auto state=static_cast<OsdState>(i);assert(toast.show_osd(parent,state,85));assert(toast.visible());
   fill(preview.dc(),{0,0,192,192},RGB(1,2,3));paint_osd(preview.dc(),{0,0,156,156},96,state,85,dark);GdiFlush();
   assert(GetPixel(preview.dc(),78,0)==t.border&&GetPixel(preview.dc(),15,78)==t.surface&&GetPixel(preview.dc(),180,180)==RGB(1,2,3));
   // Icons cannot be blank in either theme. Allow antialiased pixels.
   bool icon=false;for(int y=15;y<78&&!icon;++y)for(int x=43;x<113;++x)if(GetPixel(preview.dc(),x,y)!=t.surface){icon=true;break;}assert(icon);
  }
 }
 set_window_theme(parent,false);toast.close();assert(!toast.visible());FloatingNotice notice;FloatingNoticeConfig cfg;cfg.title=L"Prueba";cfg.message=L"Notificación persistente";cfg.duration_ms=0;cfg.progress=40;assert(notice.show(parent,cfg)&&notice.visible());ValidateRect(notice.hwnd(),nullptr);notice.set_progress(75);RECT dirty{},client{};assert(GetUpdateRect(notice.hwnd(),&dirty,FALSE));assert(GetClientRect(notice.hwnd(),&client));assert(dirty.top>0&&dirty.bottom<client.bottom&&dirty.left>0&&dirty.right<client.right);ValidateRect(notice.hwnd(),nullptr);notice.set_progress(75);assert(!GetUpdateRect(notice.hwnd(),nullptr,FALSE));notice.set_progress(-1);assert(GetUpdateRect(notice.hwnd(),nullptr,FALSE));notice.close();assert(!notice.visible());cfg.height=1;assert(!notice.show(parent,cfg));cfg.height=124;cfg.position=NoticePosition::Anchored;cfg.anchor=combo;cfg.progress=-1;ShowWindow(parent,SW_SHOWNOACTIVATE);place(combo,10,10,200,27);assert(notice.show(parent,cfg));assert(notice.hwnd());RECT a{},b{};assert(GetWindowRect(combo,&a)&&GetWindowRect(notice.hwnd(),&b));assert(b.right>b.left&&b.bottom>b.top);SendMessageW(notice.hwnd(),WM_KEYDOWN,VK_ESCAPE,0);assert(!notice.visible());// Manual dimensions remain the default; auto sizing is opt-in.
 cfg.position=NoticePosition::OwnerCenter;cfg.width=340;cfg.height=152;cfg.title=L"Créditos";cfg.message=L"Una línea";
 assert(notice.show(parent,cfg));RECT fixed{};assert(GetWindowRect(notice.hwnd(),&fixed));notice.close();
 cfg.auto_width=true;cfg.auto_height=true;assert(notice.show(parent,cfg));RECT small{};assert(GetWindowRect(notice.hwnd(),&small));notice.close();
 assert(small.right-small.left<fixed.right-fixed.left);assert(small.bottom-small.top<fixed.bottom-fixed.top);
 cfg.message=L"Una línea\nSegunda línea\nTercera línea\nCuarta línea\nQuinta línea\nSexta línea";
 assert(notice.show(parent,cfg));RECT tall{};assert(GetWindowRect(notice.hwnd(),&tall));assert(tall.bottom-tall.top>small.bottom-small.top);notice.close();
 cfg.message=L"Una línea de créditos considerablemente más larga para verificar la medición del ancho";
 assert(notice.show(parent,cfg));RECT wide{};assert(GetWindowRect(notice.hwnd(),&wide));assert(wide.right-wide.left>small.right-small.left);notice.close();
 cfg.position=NoticePosition::Anchored;cfg.anchor=combo;assert(notice.show(parent,cfg));RECT anchored{};assert(GetWindowRect(notice.hwnd(),&anchored));MONITORINFO mi{sizeof(mi)};assert(GetMonitorInfoW(MonitorFromWindow(parent,MONITOR_DEFAULTTONEAREST),&mi));assert(anchored.left>=mi.rcWork.left&&anchored.top>=mi.rcWork.top&&anchored.right<=mi.rcWork.right&&anchored.bottom<=mi.rcWork.bottom);notice.close();
 DestroyWindow(parent);return 0;
}
