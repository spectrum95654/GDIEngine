#pragma once
// GlyphCanvas extracted from PredatorNative v0.5.85, apps/PredatorSettings/dark_ui.hpp.
// By Abel Elias Ledo Amachi. Native GDI, 4x coverage mask, no external renderer.
#include <windows.h>
#include "GDIResources.hpp"
#include "detail/GDIIconCache.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <array>
namespace gdi_engine {
// Owns a single memory DC and its selected 32-bit top-down DIB.
// Used only on the owning UI thread.
class DibSurface {
 HDC dc_{}; HBITMAP bitmap_{}; HGDIOBJ previous_{}; std::uint32_t* bits_{}; int side_{};
public:
 DibSurface()=default;
 ~DibSurface(){reset();}
 DibSurface(const DibSurface&)=delete; DibSurface& operator=(const DibSurface&)=delete;
 void reset() noexcept {
  if(dc_){GdiFlush(); if(previous_)SelectObject(dc_,previous_); DeleteDC(dc_);}
  if(bitmap_)DeleteObject(bitmap_);
  dc_=nullptr; bitmap_=nullptr; previous_=nullptr; bits_=nullptr; side_=0;
 }
 bool ensure(HDC target,int side) noexcept {
  if(side<=0||side>1024)return false;
  if(dc_&&side_==side)return true;
  reset(); BITMAPINFO bi{}; bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth=side;bi.bmiHeader.biHeight=-side;bi.bmiHeader.biPlanes=1;
  bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
  dc_=CreateCompatibleDC(target); if(!dc_)return false;
  void* pixels=nullptr;bitmap_=CreateDIBSection(target,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
  if(!bitmap_||!pixels){reset();return false;}
  auto old=SelectObject(dc_,bitmap_);if(!old||old==HGDI_ERROR){reset();return false;}
  previous_=old;bits_=static_cast<std::uint32_t*>(pixels);side_=side;return true;
 }
 HDC dc() const noexcept{return dc_;}
 std::uint32_t* bits() const noexcept{return bits_;}
};
class DcState {
 HDC dc_;int saved_;
public:
 explicit DcState(HDC dc) noexcept:dc_(dc),saved_(dc?SaveDC(dc):0){}
 ~DcState(){if(saved_)RestoreDC(dc_,saved_);}
 DcState(const DcState&)=delete;DcState& operator=(const DcState&)=delete;
 explicit operator bool()const noexcept{return saved_!=0;}
};
class GlyphCanvas {
 HDC target{},dc{}; int saved=0,cx=0,cy=0,size=0,side=0;
 DibSurface local; GdiOwner<HPEN> pen; std::uint32_t* bits{};
 COLORREF ink{},paper{};std::uint8_t* coverage_out{};bool* complete{};
 static constexpr int samples=4,max_size=256;
 bool buffered=false,white_stroke=false;
public:
 // Scratch and coverage are optional; used by the common cached dispatcher.
 // Coverage buffer must have at least n*n bytes, with a distinct target DC.
 GlyphCanvas(HDC h,int x,int y,int n,COLORREF color,COLORREF background,int grid=24,int stroke=2,
            DibSurface* scratch=nullptr,std::uint8_t* coverage=nullptr,bool* success=nullptr)
  :target(h),cx(x),cy(y),size(n),ink(color),paper(background),coverage_out(coverage),complete(success){
  if(complete)*complete=false;
  if(!h||n<=0||n>max_size||grid<=0||stroke<=0)return;
  side=n*samples;
  auto* surface=scratch?scratch:&local;
  if(surface->ensure(h,side)){
   dc=surface->dc();bits=surface->bits();GdiFlush();
   std::fill_n(bits,static_cast<std::size_t>(side)*side,0u);buffered=true;
  }else{dc=target;}
  saved=SaveDC(dc);if(!saved)return;
  SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,grid,grid,nullptr);SetViewportExtEx(dc,buffered?side:size,buffered?side:size,nullptr);SetViewportOrgEx(dc,buffered?0:cx-size/2,buffered?0:cy-size/2,nullptr);
  LOGBRUSH lb{BS_SOLID,buffered?RGB(255,255,255):ink,0};
  pen.reset(ExtCreatePen(PS_GEOMETRIC|PS_SOLID|PS_ENDCAP_ROUND|PS_JOIN_ROUND,stroke,&lb,0,nullptr));
  if(pen)SelectObject(dc,pen.get());else {SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,buffered?RGB(255,255,255):ink);}
  SelectObject(dc,GetStockObject(NULL_BRUSH));
 }
 ~GlyphCanvas(){
  const bool painted=saved!=0;
  if(saved)RestoreDC(dc,saved);
  if(!buffered||!painted)return;
  GdiFlush();
  const auto rgb=[](COLORREF c){return (std::uint32_t(GetRValue(c))<<16)|(std::uint32_t(GetGValue(c))<<8)|GetBValue(c);};
  detail::CoveragePalette monochrome;
  const auto& palette=monochrome.get(rgb(ink),rgb(paper));
  const auto blend=[](unsigned a,unsigned b,unsigned weight,unsigned white){return (a*weight+255u*white+b*(samples*samples-weight-white)+samples*samples/2)/(samples*samples);};
  for(int y=0;y<size;++y)for(int x=0;x<size;++x){unsigned coverage=0,white=0;
   const auto* base=bits+static_cast<std::size_t>(y*samples)*side+x*samples;
   if(white_stroke){for(int j=0;j<samples;++j)for(int i=0;i<samples;++i){const auto v=base[j*side+i]&0xFFFFFFu;if(v==0xFF0000u)++white;else if(v)++coverage;}}
   else{for(int j=0;j<samples;++j){const auto* row=base+j*side;coverage+=unsigned((row[0]&0xffffffu)!=0)+unsigned((row[1]&0xffffffu)!=0)+unsigned((row[2]&0xffffffu)!=0)+unsigned((row[3]&0xffffffu)!=0);}}
   if(coverage_out)coverage_out[y*size+x]=static_cast<std::uint8_t>(coverage);
   bits[y*size+x]=white_stroke?((blend(GetRValue(ink),GetRValue(paper),coverage,white)<<16)|(blend(GetGValue(ink),GetGValue(paper),coverage,white)<<8)|blend(GetBValue(ink),GetBValue(paper),coverage,white)):palette[coverage];
  }
  BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=size;bi.bmiHeader.biHeight=-size;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
  StretchDIBits(target,cx-size/2,cy-size/2,size,size,0,0,size,size,bits,&bi,DIB_RGB_COLORS,SRCCOPY);
  if(complete)*complete=static_cast<bool>(pen);
 }
 GlyphCanvas(const GlyphCanvas&)=delete;GlyphCanvas& operator=(const GlyphCanvas&)=delete;
 int size_pixels() const noexcept{return size;}
 void line(int x,int y,int a,int b){if(saved){MoveToEx(dc,x,y,nullptr);LineTo(dc,a,b);}}
 void path(std::initializer_list<POINT> p){if(saved)Polyline(dc,p.begin(),static_cast<int>(p.size()));}
 void curve(int x,int y,std::initializer_list<POINT> p){if(saved){MoveToEx(dc,x,y,nullptr);PolyBezierTo(dc,p.begin(),static_cast<DWORD>(p.size()));}}
 void circle(int x,int y,int r){if(saved)Ellipse(dc,x-r,y-r,x+r,y+r);}
 void solid(std::initializer_list<POINT> p){if(saved){int s=SaveDC(dc);if(!s)return;SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));SetDCBrushColor(dc,buffered?RGB(255,255,255):ink);Polygon(dc,p.begin(),static_cast<int>(p.size()));RestoreDC(dc,s);}}
 void filled_circle(int x,int y,int r){if(saved){int s=SaveDC(dc);if(!s)return;SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));SetDCBrushColor(dc,buffered?RGB(255,255,255):ink);Ellipse(dc,x-r,y-r,x+r,y+r);RestoreDC(dc,s);}}
 // White foreground detail, only for transient (non-monochrome-cache) icons.
 void white_path(std::initializer_list<POINT> points){if(!saved||coverage_out)return;DcState state(dc);if(!state)return;LOGBRUSH b{BS_SOLID,buffered?RGB(255,0,0):RGB(255,255,255),0};GdiOwner<HPEN> p(ExtCreatePen(PS_GEOMETRIC|PS_SOLID|PS_ENDCAP_ROUND|PS_JOIN_ROUND,2,&b,0,nullptr));if(p){auto old=SelectObject(dc,p.get());if(old&&old!=HGDI_ERROR){Polyline(dc,points.begin(),static_cast<int>(points.size()));SelectObject(dc,old);white_stroke=true;}}}
 void slash(){if(saved){int s=SaveDC(dc);if(!s)return;LOGBRUSH b{BS_SOLID,buffered?RGB(0,0,0):paper,0};auto p=ExtCreatePen(PS_GEOMETRIC|PS_SOLID|PS_ENDCAP_ROUND|PS_JOIN_ROUND,8,&b,0,nullptr);if(p){SelectObject(dc,p);line(4,4,44,44);}RestoreDC(dc,s);if(p)DeleteObject(p);line(4,4,44,44);}}
 void rounded(int l,int t,int r,int b,int rad){if(saved)RoundRect(dc,l,t,r,b,rad,rad);}
};
enum class Glyph { System, Memory, Graphics, Report, Refresh, Save, Search, Filter, Copy, Paste, Add, Remove, Delete, Edit, Folder, FolderOpen, File, FileAdd, Wifi, Bluetooth, Ethernet, Usb, Drive, Mouse, BarChart, HistoryChart, CurveEditor, Activity, Temperature, Warning, Error, Success, Pause, Lock, Unlock, Terminal, Tree, Count, Monitor=System, Ram=Memory };
enum class GlyphCategory { Hardware, Actions, Navigation, Connectivity, Peripherals, Charts, States };
const wchar_t* glyph_name(Glyph) noexcept;
GlyphCategory glyph_category(Glyph) noexcept;
// Optional explicit workspace or shared UI-thread cache. Color-independent masks,
// allocated on demand. No large supersampling DIB retained after a large miss.
class IconWorkspace;
namespace detail {
using GeometryPainter=void(*)(GlyphCanvas&,const void*);
void draw_geometry(HDC,int,int,int,IconKey,COLORREF,COLORREF,GeometryPainter,const void*,IconWorkspace*);
}
class IconWorkspace {
 using Cache=detail::IconCache<detail::IconKey,32>;
public:
 static constexpr int max_icon=Cache::max_icon,slots=Cache::slots;
 static constexpr std::size_t default_budget=Cache::default_budget;
 struct Stats {std::uint64_t hits=0,misses=0;std::size_t coverage_bytes=0,composition_bytes=0;};
private:
 DibSurface scratch_;Cache cache_;Stats stats_{};detail::CoveragePalette palette_;bool retain_scratch_=true;
 std::unique_ptr<std::uint32_t[]> pixels_;std::size_t pixel_capacity_=0;
 friend void detail::draw_geometry(HDC,int,int,int,detail::IconKey,COLORREF,COLORREF,detail::GeometryPainter,const void*,IconWorkspace*);
 std::uint32_t* composition(std::size_t n) noexcept {
  if(n>pixel_capacity_){std::unique_ptr<std::uint32_t[]> p(new(std::nothrow) std::uint32_t[n]);if(!p)return nullptr;pixels_=std::move(p);pixel_capacity_=n;}
  return pixels_.get();
 }
public:
 explicit IconWorkspace(std::size_t budget=default_budget,bool retain_scratch=true) noexcept:cache_(budget),retain_scratch_(retain_scratch){}
 void clear() noexcept {release_scratch();cache_.clear();palette_.clear();stats_={};}
 void release_scratch() noexcept {scratch_.reset();pixels_.reset();pixel_capacity_=0;}
 void set_cache_budget(std::size_t bytes) noexcept {cache_.set_budget(bytes);release_scratch();}
 std::size_t cache_budget() const noexcept{return cache_.budget();}
 std::size_t coverage_bytes() const noexcept{return cache_.bytes();}
 std::size_t composition_bytes() const noexcept{return pixel_capacity_*sizeof(std::uint32_t);}
 bool can_cache(int size) const noexcept{return cache_.can_cache(size);}
 Stats stats() const noexcept{return {stats_.hits,stats_.misses,coverage_bytes(),composition_bytes()};}
};
// Lazily initialized on first GUI draw, shared by all monochrome icon families
// on this thread. No retained GDI DC/bitmap; payload bounded by cache_budget().
IconWorkspace& shared_icon_workspace() noexcept;
namespace detail {
template<class Painter> void cached_geometry(HDC dc,int cx,int cy,int size,IconKey key,COLORREF ink,COLORREF paper,const Painter& painter,IconWorkspace* workspace=nullptr) {
 draw_geometry(dc,cx,cy,size,key,ink,paper,[](GlyphCanvas& c,const void* p){(*static_cast<const Painter*>(p))(c);},&painter,workspace?workspace:&shared_icon_workspace());
}
}
bool basic_glyph_available(Glyph glyph) noexcept;
void draw(HDC dc, int cx, int cy, int size, Glyph glyph, COLORREF ink, COLORREF paper,IconWorkspace* workspace=nullptr);
// Explicit draw(...,nullptr) remains uncached for benchmarks and callers.
inline void draw_ui_glyph(HDC dc,int cx,int cy,int size,Glyph glyph,COLORREF ink,COLORREF paper,IconWorkspace* workspace=nullptr){draw(dc,cx,cy,size,glyph,ink,paper,workspace?workspace:&shared_icon_workspace());}
void fill(HDC dc, RECT r, COLORREF color);
void rounded(HDC dc, RECT r, int diameter, COLORREF paper, COLORREF outline);
}
