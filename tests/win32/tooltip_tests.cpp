#include "GDIPopup.hpp"
#include <cassert>
using namespace gdi_engine;
namespace {BOOL CALLBACK find_tip(HWND h,LPARAM l){wchar_t c[80]{};GetClassNameW(h,c,80);if(!lstrcmpW(c,L"GDIEngine.Tooltip")){*reinterpret_cast<HWND*>(l)=h;return FALSE;}return TRUE;}HWND tip(){HWND h=nullptr;EnumThreadWindows(GetCurrentThreadId(),find_tip,reinterpret_cast<LPARAM>(&h));return h;}}
int main(){
 auto p=CreateWindowW(L"STATIC",L"test",WS_OVERLAPPEDWINDOW,50,50,400,300,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(p);
 auto b=CreateWindowW(L"BUTTON",L"test",WS_CHILD|WS_VISIBLE,10,10,100,30,p,nullptr,GetModuleHandleW(nullptr),nullptr);assert(b);ShowWindow(p,SW_SHOWNOACTIVATE);
 auto direct=show_gdi_engine_tooltip(b,L"direct",false);assert(direct&&tip()==direct);assert(GetWindowLongPtrW(direct,GWL_EXSTYLE)&WS_EX_NOACTIVATE);DestroyWindow(direct);
 assert(set_gdi_engine_tooltip(b,L"one"));assert(set_gdi_engine_tooltip(b,L"two"));assert(!tip());
 assert(set_gdi_engine_tooltip(b,nullptr));assert(set_gdi_engine_tooltip(b,nullptr));assert(set_gdi_engine_tooltip(b,L"three"));
 DestroyWindow(b);assert(!tip());DestroyWindow(p);
}
