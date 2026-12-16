#include "LedoGDIPredator.hpp"
#include "LedoGDICurve.hpp"
#include "LedoGDIList.hpp"
#include "LedoGDIAction.hpp"
#include <cassert>
#include <array>
#include <cstdio>
using namespace ledo_gdi;
namespace {
constexpr int side=128, center=64;
constexpr int sizes[]={16,20,24,32,40,48,92};
constexpr unsigned basics=static_cast<unsigned>(Glyph::Count),predators=static_cast<unsigned>(PredatorGlyph::Count),lists=static_cast<unsigned>(ListGlyph::Count),actions=12;
static_assert(basics==37&&predators==56&&lists==17&&basics+predators+lists+actions==122);
void render(HDC dc,unsigned family,unsigned i,int n,COLORREF ink,COLORREF paper){
 if(family==0){auto g=static_cast<Glyph>(i);assert(basic_glyph_available(g)&&*glyph_name(g));draw(dc,center,center,n,g,ink,paper);}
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
 audit(dc,pixels);const auto objects=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);audit(dc,pixels);assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==objects);
 // Ensure semantic counterparts cannot collapse to identical pixel masks at small sizes.
 for(int n:{16,20,24})for(auto pair:{std::array<Glyph,2>{Glyph::Lock,Glyph::Unlock},std::array<Glyph,2>{Glyph::Add,Glyph::Remove},std::array<Glyph,2>{Glyph::Copy,Glyph::Paste}}){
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
 assert(Glyph::Monitor==Glyph::System&&Glyph::Ram==Glyph::Memory);assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==objects);
 auto p=CreateWindowW(L"STATIC",L"test",WS_OVERLAPPEDWINDOW,0,0,500,400,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(p);ThermalCurve first,second;auto curve=create_curve_editor(p,22,first,second);assert(curve);place(curve,0,0,400,300);SendMessageW(curve,WM_KEYDOWN,VK_RIGHT,0);SendMessageW(curve,WM_KEYDOWN,VK_UP,0);assert(get_curve_editor(curve,first,second)&&first.points[0].v==1);assert(set_curve_editor(curve,first,second,true));DestroyWindow(curve);DestroyWindow(p);
}
