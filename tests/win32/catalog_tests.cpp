#include "GDIPredator.hpp"
#include "GDICurve.hpp"
#include "GDIList.hpp"
#include "GDIAction.hpp"
#include <cassert>
#include <array>
#include <cstdio>
using namespace gdi_engine;
namespace {
constexpr int side=128, center=64;
constexpr int sizes[]={14,16,18,20,24,32,40,48,92};
constexpr unsigned basics=static_cast<unsigned>(Glyph::Count),predators=static_cast<unsigned>(PredatorGlyph::Count),lists=static_cast<unsigned>(ListGlyph::Count),actions=12;
static_assert(static_cast<unsigned>(Glyph::Tree)==36&&static_cast<unsigned>(Glyph::Crosshair)==37);
static_assert(basics==127&&predators==56&&lists==17&&basics+predators+lists+actions==212);
static_assert(static_cast<unsigned>(Glyph::Globe)==112&&static_cast<unsigned>(Glyph::WifiOff)==113&&static_cast<unsigned>(Glyph::PinOff)==126);
void render(HDC dc,unsigned family,unsigned i,int n,COLORREF ink,COLORREF paper){
 if(family==0){auto g=static_cast<Glyph>(i);assert(basic_glyph_available(g)&&*glyph_name(g));draw_ui_glyph(dc,center,center,n,g,ink,paper);}
 else if(family==1){auto g=static_cast<PredatorGlyph>(i);assert(*predator_glyph_name(g));draw_predator(dc,center,center,n,g,ink,paper,75);}
 else if(family==2){auto g=static_cast<ListGlyph>(i);assert(*list_glyph_name(g));draw_list_glyph(dc,g,{center-n/2,center-n/2,center-n/2+n,center-n/2+n},ink,paper);}
 else{auto a=static_cast<Action>(i);assert(action_available(a)&&*action_spec(a).label);GlyphCanvas c(dc,center,center,n,ink,paper);action_geometry::action_glyph(c,action_spec(a).icon);}
}
void audit(HDC dc,const std::uint32_t* pixels){
 const unsigned counts[]={basics,predators,lists,actions};
 for(bool dark:{false,true})for(unsigned family=0;family<4;++family)for(unsigned i=0;i<counts[family];++i)for(int n:sizes){
  auto paper=dark?RGB(32,32,32):RGB(255,255,255),ink=dark?RGB(240,240,240):RGB(0,0,0);const auto bg=dark?0x202020u:0xffffffu;
  fill(dc,{0,0,side,side},paper);render(dc,family,i,n,ink,paper);GdiFlush();
  unsigned visible=0,strong=0;bool outside=false;int low=center-n/2,high=low+n;
  for(int y=0;y<side;++y)for(int x=0;x<side;++x){auto v=pixels[y*side+x]&0xffffffu;if(v==bg)continue;++visible;int diff=static_cast<int>(v&255)-static_cast<int>(bg&255);if(diff>40||diff<-40)++strong;if(x<low||x>=high||y<low||y>=high)outside=true;}
  if(!visible||!strong||outside)std::fprintf(stderr,"Glyph family=%u id=%u size=%d dark=%d visible=%u strong=%u outside=%d\n",family,i,n,static_cast<int>(dark),visible,strong,static_cast<int>(outside));
  assert(visible&&strong&&!outside);
 }
}
}
int main(){
 DibSurface surface;assert(surface.ensure(nullptr,side));auto dc=surface.dc();auto pixels=surface.bits();
 // Warm up the GDI paths before comparing exact process resource counts.
 audit(dc,pixels);audit(dc,pixels);const auto warm_objects=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);audit(dc,pixels);assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==warm_objects);
 shared_icon_workspace().clear();const auto objects=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
 // Ensure semantic counterparts cannot collapse to identical pixel masks at small sizes.
 for(int n:{16,20,24})for(auto pair:{std::array<Glyph,2>{Glyph::Lock,Glyph::Unlock},std::array<Glyph,2>{Glyph::Add,Glyph::Remove},std::array<Glyph,2>{Glyph::Copy,Glyph::Paste},std::array<Glyph,2>{Glyph::Wifi,Glyph::WifiOff},std::array<Glyph,2>{Glyph::Bluetooth,Glyph::BluetoothOff},std::array<Glyph,2>{Glyph::Taskbar,Glyph::TaskbarHide},std::array<Glyph,2>{Glyph::Ethernet,Glyph::EthernetOff},std::array<Glyph,2>{Glyph::System,Glyph::MonitorOff},std::array<Glyph,2>{Glyph::Camera,Glyph::CameraOff},std::array<Glyph,2>{Glyph::Bell,Glyph::BellOff},std::array<Glyph,2>{Glyph::Pin,Glyph::PinOff}}){
  std::array<std::uint32_t,24*24> first{};fill(dc,{0,0,side,side},RGB(255,255,255));draw(dc,center,center,n,pair[0],RGB(0,0,0),RGB(255,255,255));GdiFlush();int low=center-n/2;for(int y=0;y<n;++y)for(int x=0;x<n;++x)first[y*n+x]=pixels[(low+y)*side+low+x]&0xffffffu;
  fill(dc,{0,0,side,side},RGB(255,255,255));draw(dc,center,center,n,pair[1],RGB(0,0,0),RGB(255,255,255));GdiFlush();bool different=false;for(int y=0;y<n;++y)for(int x=0;x<n;++x)if(first[y*n+x]!=(pixels[(low+y)*side+low+x]&0xffffffu))different=true;assert(different);
 }
 // The basic and Predator GPU entries now use the same geometry at every size.
 for(int n:{16,20,24,32,40,48}){
  const auto ink=RGB(0,0,0),paper=RGB(255,255,255);const int low=center-n/2;
  std::array<std::uint32_t,48*48> first{};
  fill(dc,{0,0,side,side},paper);draw(dc,center,center,n,Glyph::Graphics,ink,paper);GdiFlush();
  for(int y=0;y<n;++y)for(int x=0;x<n;++x)first[y*n+x]=pixels[(low+y)*side+low+x]&0xffffffu;
  fill(dc,{0,0,side,side},paper);draw_predator(dc,center,center,n,PredatorGlyph::PowerGpu,ink,paper);GdiFlush();
  for(int y=0;y<n;++y)for(int x=0;x<n;++x)assert(first[y*n+x]==(pixels[(low+y)*side+low+x]&0xffffffu));
 }
 // Exercise specialized cache hits, recolor and family isolation against the direct path.
 auto& shared=shared_icon_workspace();shared.clear();const auto budget=shared.cache_budget();
 DibSurface reference;assert(reference.ensure(nullptr,side));
 for(int n:{16,40,96})for(unsigned family=0;family<=2;++family){
  const unsigned count=family==0?basics:family==1?predators:lists;
  for(unsigned i=family==0?113u:0u;i<count;++i){
   shared.set_cache_budget(0);fill(reference.dc(),{0,0,side,side},RGB(34,45,56));render(reference.dc(),family,i,n,RGB(20,180,90),RGB(34,45,56));GdiFlush();
   shared.set_cache_budget(budget);shared.clear();
   fill(dc,{0,0,side,side},RGB(255,255,255));render(dc,family,i,n,RGB(0,0,0),RGB(255,255,255));
   const auto before=shared.stats();fill(dc,{0,0,side,side},RGB(34,45,56));render(dc,family,i,n,RGB(20,180,90),RGB(34,45,56));GdiFlush();
   for(int k=0;k<side*side;++k)assert((pixels[k]&0xffffffu)==(reference.bits()[k]&0xffffffu));
   if(family==2&&i==static_cast<unsigned>(ListGlyph::CircleCheck)){assert(!before.misses&&!shared.stats().hits);}
   else {assert(before.misses>0&&shared.stats().hits>=before.misses&&shared.stats().misses==before.misses);}
   assert(shared.coverage_bytes()<=budget);
  }
 }
 // Battery 100% and unknown must not alias; geometry is keyed by visible fill level.
 shared.clear();draw_predator(dc,center,center,48,PredatorGlyph::ExtraBatteryLevel,RGB(0,0,0),RGB(255,255,255),100);GdiFlush();
 draw_predator(dc,center,center,48,PredatorGlyph::ExtraBatteryLevel,RGB(0,0,0),RGB(255,255,255),101);GdiFlush();assert(shared.stats().misses==2);
 shared.set_cache_budget(0);draw_predator(reference.dc(),center,center,48,PredatorGlyph::ExtraBatteryLevel,RGB(0,0,0),RGB(255,255,255),101);GdiFlush();
 for(int y=40;y<88;++y)for(int x=40;x<88;++x)assert((pixels[y*side+x]&0xffffffu)==(reference.bits()[y*side+x]&0xffffffu));
 shared.set_cache_budget(budget);shared.clear();reference.reset();assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==objects);
 assert(Glyph::Monitor==Glyph::System&&Glyph::Ram==Glyph::Memory);assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==objects);
 auto p=CreateWindowW(L"STATIC",L"test",WS_OVERLAPPEDWINDOW,0,0,500,400,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(p);ThermalCurve first,second;auto curve=create_curve_editor(p,22,first,second);assert(curve);place(curve,0,0,400,300);SendMessageW(curve,WM_KEYDOWN,VK_RIGHT,0);SendMessageW(curve,WM_KEYDOWN,VK_UP,0);assert(get_curve_editor(curve,first,second)&&first.points[0].v==1);assert(set_curve_editor(curve,first,second,true));int calls=0;auto alternate=[](HDC dc,RECT r,unsigned,HFONT,const Theme& t,void* data) noexcept {++*static_cast<int*>(data);fill(dc,r,t.accent);};assert(set_curve_editor_alternate(curve,alternate,&calls));SendMessageW(curve,WM_KEYDOWN,VK_RIGHT,0);SendMessageW(curve,WM_KEYDOWN,VK_UP,0);ThermalCurve aa,bb;assert(get_curve_editor(curve,aa,bb)&&bb.points[0].v==second.points[0].v);DibSurface overlay;assert(overlay.ensure_rect(nullptr,400,300));SendMessageW(curve,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(overlay.dc()),PRF_CLIENT);assert(calls==1);assert(set_curve_editor_alternate(curve,nullptr));SendMessageW(curve,WM_KEYDOWN,VK_RIGHT,0);SendMessageW(curve,WM_KEYDOWN,VK_UP,0);assert(get_curve_editor(curve,aa,bb)&&bb.points[0].v==second.points[0].v+1);// Hit testing must use the same updated bounds as painting.
 RECT bounds{};GetClientRect(curve,&bounds);const auto plot=thermal_plot(bounds,window_dpi(curve));const auto layout=thermal_chart_layout(bounds.left,bounds.top,bounds.right,bounds.bottom,window_dpi(curve));assert(plot.left==layout.left&&plot.top==layout.top&&plot.right==layout.right&&plot.bottom==layout.bottom);
 const int x=plot.x(60),y=plot.y(50);SendMessageW(curve,WM_LBUTTONDBLCLK,0,MAKELPARAM(x,y));assert(get_curve_editor(curve,aa,bb)&&bb.count==3);SendMessageW(curve,WM_RBUTTONUP,0,MAKELPARAM(x,y));assert(get_curve_editor(curve,aa,bb)&&bb.count==2);DestroyWindow(curve);DestroyWindow(p);
}
