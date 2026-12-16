#include "LedoGDILoading.hpp"
#include <commctrl.h>
#include <vector>
namespace ledo_gdi {
namespace {
constexpr UINT_PTR subclass_id=0x4C474C44;
struct Entry {HWND hwnd;RECT region;unsigned interval;ULONGLONG next;};
thread_local std::vector<Entry> entries;
thread_local UINT_PTR timer=0;
thread_local unsigned period=0;
bool visible(HWND h) noexcept {return IsWindowVisible(h)&&IsWindowEnabled(h)&&!IsIconic(GetAncestor(h,GA_ROOT));}
void sync() noexcept;
void CALLBACK tick(HWND,UINT,UINT_PTR id,DWORD) {
 if(id!=timer)return;auto now=GetTickCount64();
 for(auto& e:entries)if(visible(e.hwnd)&&now>=e.next){InvalidateRect(e.hwnd,&e.region,FALSE);e.next=now+e.interval;}
 sync();
}
void sync() noexcept {
 unsigned next=0;for(const auto& e:entries)if(visible(e.hwnd))next=next?std::min(next,e.interval):e.interval;
 if(next==period&&timer)return;
 if(timer){KillTimer(nullptr,timer);timer=0;}period=0;
 if(next){timer=SetTimer(nullptr,0,next,tick);if(timer)period=next;}
}
void remove(HWND h) noexcept {entries.erase(std::remove_if(entries.begin(),entries.end(),[=](const Entry& e){return e.hwnd==h;}),entries.end());if(entries.empty())std::vector<Entry>().swap(entries);sync();}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
 if(m==WM_NCDESTROY){RemoveWindowSubclass(h,proc,id);remove(h);return DefSubclassProc(h,m,w,l);}
 if(m==WM_PAINT||m==WM_SHOWWINDOW||m==WM_ENABLE||m==WM_WINDOWPOSCHANGED)sync();
 return DefSubclassProc(h,m,w,l);
}
}
bool set_loading_animation(HWND h,bool active,RECT region,LoadingStyle style) noexcept {
 if(!h||GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return false;
 DWORD_PTR ref=0;if(!active&&!GetWindowSubclass(h,proc,subclass_id,&ref))return true;
 auto it=std::find_if(entries.begin(),entries.end(),[=](const Entry& e){return e.hwnd==h;});
 if(!active){if(it!=entries.end()){RemoveWindowSubclass(h,proc,subclass_id);remove(h);}return true;}
 if(region.right<=region.left||region.bottom<=region.top)return false;
 auto interval=loading_interval(style);
 if(it==entries.end()){try{entries.push_back({h,region,interval,0});}catch(...){return false;}if(!SetWindowSubclass(h,proc,subclass_id,0)){remove(h);return false;}}
 else{it->region=region;it->interval=interval;}
 sync();return !visible(h)||timer!=0;
}
bool loading_animation_active() noexcept{return timer!=0;}
bool loading_animation_active(HWND h) noexcept {return timer&&h&&visible(h)&&std::any_of(entries.begin(),entries.end(),[=](const Entry& e){return e.hwnd==h;});}
}
