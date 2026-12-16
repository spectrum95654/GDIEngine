#include "LedoGDILoading.hpp"
#include "LedoGDISmoothControls.hpp"
#include <commctrl.h>
#include <vector>
namespace ledo_gdi {
namespace {
constexpr double pi=3.14159265358979323846;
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
void paint_loading_indicator(HDC dc,RECT r,unsigned dpi,COLORREF ink,COLORREF paper,COLORREF track,LoadingStyle style,unsigned phase) noexcept {
 const int n=std::min({256,static_cast<int>(r.right-r.left),static_cast<int>(r.bottom-r.top)});if(!dc||n<4||!RectVisible(dc,&r))return;
 const int x=r.left+(r.right-r.left-n)/2,y=r.top+(r.bottom-r.top-n)/2;RECT art{x,y,x+n,y+n};
 const int thick=std::clamp(scale(std::clamp(style.thickness,1,12),dpi),1,std::max(1,n/3));const double a=(phase%1000)*2*pi/1000;
 if(style.shape==LoadingShape::Ring||style.shape==LoadingShape::Arc||style.shape==LoadingShape::Segments){fill(dc,art,paper);smooth_controls::ring(dc,art,thick,style.shape==LoadingShape::Segments?.3:.25,a,false,style.shape==LoadingShape::Segments?12:1,true,paper,style.shape==LoadingShape::Ring?track:paper,ink);return;}
 // Small final-size tiles; precompute points once per frame, not per subpixel.
 const double c=n*.5,rad=std::max(1.0,c-thick),dot=std::max(.75,thick*.65);std::array<double,12> xs{},ys{},radii{};std::array<COLORREF,12> colors{};unsigned count=style.shape==LoadingShape::Pulse?3u:12u;
 for(unsigned i=0;i<count;++i){const double angle=2*pi*i/count;double weight=(1+std::cos(angle-a))/2;
  if(style.shape==LoadingShape::Pulse){xs[i]=c+(static_cast<int>(i)-1)*n/3.5;ys[i]=c;radii[i]=dot*(.65+.35*weight);}
  else{xs[i]=c+rad*std::sin(angle);ys[i]=c-rad*std::cos(angle);radii[i]=dot;}
  colors[i]=mix_color(paper,ink,static_cast<unsigned>(20+80*weight));}
 if(style.shape==LoadingShape::DoubleArc){smooth_controls::raster(dc,x,y,n,n,[=](double u,double v){double dx=u-c,dy=c-v,rr=dx*dx+dy*dy;const double outer=c-1,inner=std::max(0.0,outer-thick);if(rr>outer*outer||rr<inner*inner)return paper;double t=std::fmod(std::atan2(dx,dy)-a+4*pi,pi);return t<pi*.45?ink:paper;});return;}
 smooth_controls::raster(dc,x,y,n,n,[=](double u,double v){for(unsigned i=0;i<count;++i){double dx=u-xs[i],dy=v-ys[i];if(dx*dx+dy*dy<=radii[i]*radii[i])return colors[i];}return paper;});
}
}
