#include "GDIPopup.hpp"
#include "GDIDropdownModel.hpp"
#include <cassert>
#include "GDIResources.hpp"
#include "detail/GDIPopupFrame.hpp"
using namespace gdi_engine;
static void assert_rounded(HWND h){RECT r{};assert(GetClientRect(h,&r));GdiOwner<HRGN> region(CreateRectRgn(0,0,0,0));assert(region&&GetWindowRgn(h,region.get())!=ERROR);assert(!PtInRegion(region.get(),0,0));assert(!PtInRegion(region.get(),r.right-1,0));assert(!PtInRegion(region.get(),0,r.bottom-1));assert(!PtInRegion(region.get(),r.right-1,r.bottom-1));assert(PtInRegion(region.get(),r.right/2,r.bottom/2));}

namespace {
constexpr UINT drive=WM_APP+1;
RECT cascade_parent{};HWND cascade_parent_hwnd=nullptr;
BOOL CALLBACK find_menu(HWND h,LPARAM l){if(is_action_popup(h)){*reinterpret_cast<HWND*>(l)=h;return FALSE;}return TRUE;}
LRESULT CALLBACK parent_proc(HWND h,UINT m,WPARAM w,LPARAM l){if(m==drive){HWND menu=nullptr;EnumThreadWindows(GetCurrentThreadId(),find_menu,reinterpret_cast<LPARAM>(&menu));assert(menu);assert_rounded(menu);auto key=[&](WPARAM k){SendMessageW(menu,WM_KEYDOWN,k,0);};if(w==4){cascade_parent_hwnd=menu;assert(GetWindowRect(menu,&cascade_parent));PostMessageW(h,drive,5,0);key(VK_RIGHT);}else if(w==5){auto active=GetFocus();assert(is_action_popup(active));assert_rounded(active);RECT child{};assert(GetWindowRect(active,&child));MONITORINFO mi{sizeof(mi)};assert(GetMonitorInfoW(MonitorFromWindow(cascade_parent_hwnd,MONITOR_DEFAULTTONEAREST),&mi));auto metrics=popup_row_metrics(window_dpi(cascade_parent_hwnd));Box work{int(mi.rcWork.left),int(mi.rcWork.top),int(mi.rcWork.right-mi.rcWork.left),int(mi.rcWork.bottom-mi.rcWork.top)};Box parent{int(cascade_parent.left),int(cascade_parent.top),int(cascade_parent.right-cascade_parent.left),int(cascade_parent.bottom-cascade_parent.top)};Box row=parent;row.y+=metrics.inset;auto expected=popup_cascade_bounds(work,parent,row,int(child.right-child.left),int(child.bottom-child.top),popup_row_metrics(window_dpi(active)));assert(child.top==expected.y&&child.left==expected.x);SendMessageW(active,WM_KEYDOWN,VK_RETURN,0);}else if(w==6){key(VK_SPACE);key(VK_DOWN);key(VK_SPACE);key(VK_ESCAPE);}else if(w==1){key(VK_RIGHT);key(VK_DOWN);key(VK_RETURN);}else if(w==2){key(VK_RIGHT);key(VK_LEFT);key(VK_DOWN);key(VK_RETURN);}else key(VK_ESCAPE);return 0;}return DefWindowProcW(h,m,w,l);}
}
int main(){
 DibSurface image;assert(image.ensure(nullptr,128));for(auto theme:{light_theme(),dark_theme()}){const auto edge=detail::popup_edge_color(theme);assert(edge!=theme.border&&edge!=theme.surface);detail::paint_popup_surface(image.dc(),{0,0,100,64},96,theme);GdiFlush();assert(GetPixel(image.dc(),50,0)==edge);assert(GetPixel(image.dc(),50,1)==theme.surface);assert(GetPixel(image.dc(),50,32)==theme.surface);theme.selected_text=RGB(255,255,255);assert(detail::popup_edge_color(theme)==theme.text);}
 WNDCLASSW wc{};wc.lpfnWndProc=parent_proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"GDI.PopupTest";assert(RegisterClassW(&wc));
 auto p=CreateWindowW(wc.lpszClassName,L"test",WS_OVERLAPPEDWINDOW,50,50,400,300,nullptr,nullptr,wc.hInstance,nullptr);assert(p);auto anchor=CreateWindowW(L"BUTTON",L"test",WS_CHILD|WS_VISIBLE,10,10,100,30,p,nullptr,wc.hInstance,nullptr);assert(anchor);ShowWindow(p,SW_SHOWNOACTIVATE);
 const PopupItem children[]={{0,nullptr},{9,L"Disabled",false},{42,L"Leaf"}};const PopupItem root[]={{0,L"Branch",true,false,nullptr,children,3},{13,L"Other"}};
 PostMessageW(p,drive,1,0);assert(popup_menu(anchor,root,2)==42);
 PostMessageW(p,drive,2,0);assert(popup_menu(anchor,root,2)==13);
 PostMessageW(p,drive,3,0);assert(popup_menu(anchor,root,2)==0);
 PostMessageW(p,drive,4,0);assert(popup_cascade(anchor,root,2)==42);
 const wchar_t* choices[]={L"A",L"B",L"C"};auto multi=create_multi_dropdown(p,5,choices,3);assert(multi);place(multi,10,60,150,28);assert(multi_dropdown_count(multi)==0);assert(multi_dropdown_set(multi,2,true));assert(multi_dropdown_get(multi,2));PostMessageW(p,drive,6,0);SendMessageW(multi,WM_KEYDOWN,VK_DOWN,0);assert(multi_dropdown_count(multi)==3);assert(!multi_dropdown_set(multi,3,true));
 PopupItem cycle{0,L"Cycle"};cycle.children=&cycle;cycle.child_count=1;assert(popup_menu(anchor,&cycle,1)==0);
 PopupItem invalid{0,L"Invalid",true,false,nullptr,nullptr,1};assert(popup_menu(anchor,&invalid,1)==0);
 DestroyWindow(p);UnregisterClassW(wc.lpszClassName,wc.hInstance);
}
