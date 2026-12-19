#include "GDITheme.hpp"
#include "GDIDialog.hpp"
#include "GDIWindow.hpp"
#include <cassert>
using namespace gdi_engine;
namespace {
int updates=0;int choice=IDCANCEL;bool check_standalone=false;bool expected_dark=false;
LRESULT CALLBACK auto_answer(int code,WPARAM w,LPARAM l){
 if(code==HCBT_ACTIVATE){auto h=reinterpret_cast<HWND>(w);wchar_t name[32]{};GetClassNameW(h,name,32);if(lstrcmpW(name,L"#32770")==0){if(check_standalone){auto owner=GetWindow(h,GW_OWNER);assert(owner&&!IsWindowVisible(owner));assert(inherited_dark(h)==expected_dark);}PostMessageW(h,WM_COMMAND,MAKEWPARAM(choice,BN_CLICKED),0);}}
 return CallNextHookEx(nullptr,code,w,l);
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){if(m==gdi_engine_theme_changed()&&m){assert(inherited_dark(h)==(w!=0));++updates;return 0;}return DefWindowProcW(h,m,w,l);}
}
int main(){
 auto t=window_theme(false);auto normal=control_colors(t,{});auto hover=control_colors(t,{false,true,false,false,false});auto down=control_colors(t,{false,true,true,false,false});auto focus=control_colors(t,{false,false,false,true,false});auto disabled=control_colors(t,{true,true,true,true,true});auto selected=control_colors(t,{false,false,false,false,true});assert(normal.paper==t.surface&&hover.paper==mix_color(t.surface,t.text,6)&&down.paper!=hover.paper&&selected.paper==t.selected&&selected.border==t.accent&&hover.paper!=selected.paper&&focus.border==t.accent&&disabled.ink==t.muted&&disabled.paper==t.disabled);auto hc=t;hc.selected_text=RGB(255,255,255);assert(control_colors(hc,{false,true,true,false,false}).ink==hc.selected_text);

 WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"GDI.Theme.Test";assert(RegisterClassW(&wc));
 auto make=[&](DWORD style,HWND owner){return CreateWindowW(wc.lpszClassName,L"Test",style,0,0,400,250,owner,nullptr,wc.hInstance,nullptr);};
 auto a=make(WS_OVERLAPPEDWINDOW,nullptr),b=make(WS_OVERLAPPEDWINDOW,nullptr),owned=make(WS_POPUP,a),child=make(WS_CHILD,owned);assert(a&&b&&owned&&child);
 assert(!inherited_dark(a)&&!inherited_dark(owned));assert(set_window_theme(a,true));assert(updates==3);assert(inherited_dark(a)==true&&inherited_dark(child)==true&&!inherited_dark(b));
 assert(set_window_theme(owned,true)&&updates==3);auto late=make(WS_POPUP,owned);assert(late&&inherited_dark(late)==true);assert(set_window_theme(child,false));assert(updates==7&&inherited_dark(late)==false&&!inherited_dark(b));
 assert(set_window_theme(b,true)&&updates==8&&inherited_dark(a)==false);
 // Nearest explicit solid host color wins; popup owners are not client parents.
 const auto fallback=RGB(245,245,245),outer=RGB(210,220,230),inner=RGB(40,50,60);
 auto nested=make(WS_CHILD,child);assert(nested);
 assert(control_background(nested,fallback)==fallback);
 assert(set_container_background(owned,outer));assert(control_background(nested,fallback)==outer);
 assert(set_container_background(child,inner));assert(control_background(nested,fallback)==inner);
 assert(set_container_background(child,RGB(0,0,0)));assert(control_background(nested,fallback)==RGB(0,0,0));
 assert(set_container_background(child,CLR_INVALID));assert(control_background(nested,fallback)==outer);
 assert(set_container_background(a,inner));assert(control_background(owned,fallback)==fallback);
 assert(set_container_background(owned,CLR_INVALID));assert(control_background(nested,fallback)==fallback);
 DestroyWindow(nested);assert(show_dialog(nullptr,{})==DialogResult::Failed);
 // Test-only CBT hook supplies an answer when the native modal dialog activates.
 ShowWindow(b,SW_SHOW);auto hook=SetWindowsHookExW(WH_CBT,auto_answer,nullptr,GetCurrentThreadId());assert(hook);
 DialogConfig cfg{L"Confirmación",L"Test",L"¿Continuar?",DialogKind::Confirmation};
 assert(show_dialog(b,cfg)==DialogResult::Cancelled);assert(IsWindowEnabled(b));choice=IDOK;
 assert(show_dialog(b,cfg)==DialogResult::Accepted);assert(IsWindowEnabled(b));
 auto count=tracked_gui_count();check_standalone=true;expected_dark=false;
 assert(show_standalone_dialog(cfg,false)==DialogResult::Accepted);assert(tracked_gui_count()==count);
 expected_dark=true;choice=IDCANCEL;assert(show_standalone_dialog(cfg,true)==DialogResult::Cancelled);assert(tracked_gui_count()==count);
 choice=IDOK;DialogConfig error{L"Error",L"Test",L"Error de inicio",DialogKind::Error};
 assert(show_standalone_dialog(error,true)==DialogResult::Accepted);assert(tracked_gui_count()==count);
 UnhookWindowsHookEx(hook);
 DestroyWindow(a);DestroyWindow(b);
}
