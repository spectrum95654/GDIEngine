#pragma once
#include <windows.h>
#include "LedoGDICheckGeometry.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <new>

// Coverage rasterizer for small native controls. No persistent bitmap, timer,
// GDI+ or dependency; only the final-size DIB lives for the duration of a paint.
namespace ledo_gdi::smooth_controls {
inline int scale(HWND h,int n) noexcept {const auto dpi=GetDpiForWindow(h);return MulDiv(n,dpi?dpi:96,96);}
inline double clamp(double x,double lo,double hi) noexcept {return (std::max)(lo,(std::min)(hi,x));}
inline bool rounded(double x,double y,double w,double h,double rad) noexcept {
 if(x<0||y<0||x>=w||y>=h)return false;
 rad=(std::min)(rad,(std::min)(w,h)*0.5);
 const double dx=x-clamp(x,rad,w-rad),dy=y-clamp(y,rad,h-rad);
 return dx*dx+dy*dy<=rad*rad;
}
inline bool segment(double x,double y,double ax,double ay,double bx,double by,double radius) noexcept {
 const double dx=bx-ax,dy=by-ay,t=clamp(((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy),0.0,1.0);
 const double ex=x-ax-t*dx,ey=y-ay-t*dy;return ex*ex+ey*ey<=radius*radius;
}
template<class Paint> inline bool raster(HDC dc,int x,int y,int w,int h,Paint paint) noexcept {
 if(!dc||w<=0||h<=0||w>256||h>256)return false;
 std::array<std::uint32_t,1024> small;std::unique_ptr<std::uint32_t[]> large;const auto count=static_cast<size_t>(w)*h;
 auto* pixels=small.data();if(count>small.size()){large.reset(new(std::nothrow) std::uint32_t[count]);if(!large)return false;pixels=large.get();}
 constexpr int samples=4,total=samples*samples;
 for(int j=0;j<h;++j)for(int i=0;i<w;++i){unsigned r=0,g=0,b=0;
  for(int sy=0;sy<samples;++sy)for(int sx=0;sx<samples;++sx){const auto c=paint(i+(sx+0.5)/samples,j+(sy+0.5)/samples);r+=GetRValue(c);g+=GetGValue(c);b+=GetBValue(c);}
  pixels[static_cast<size_t>(j)*w+i]=((r+total/2)/total<<16)|((g+total/2)/total<<8)|((b+total/2)/total);
 }
 BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 return StretchDIBits(dc,x,y,w,h,0,0,w,h,pixels,&bi,DIB_RGB_COLORS,SRCCOPY)>0;
}
inline bool checkbox_state(HDC dc,int x,int y,int size,int state,COLORREF bg,COLORREF face,COLORREF border,COLORREF mark) noexcept {
 return raster(dc,x,y,size,size,[=](double a,double b){const double u=a*16/size,v=b*16/size;
  if(!rounded(u,v,16,16,4))return bg;
  constexpr auto q=[](int n){return 2.0+n*0.5;};using namespace check_geometry;
  if(state==1&&(segment(u,v,q(ax),q(ay),q(bx),q(by),1.0)||segment(u,v,q(bx),q(by),q(cx),q(cy),1.0)))return mark;
  if(state==2&&segment(u,v,4,8,12,8,1.0))return mark;
  return rounded(u-1,v-1,14,14,3)?face:border;
 });
}
inline bool checkbox(HDC dc,int x,int y,int size,bool checked,COLORREF bg,COLORREF face,COLORREF border,COLORREF mark) noexcept {
 return checkbox_state(dc,x,y,size,checked?1:0,bg,face,border,mark);
}
// Common antialiased switch, uses the same coverage rasterizer as the checkbox.
inline bool toggle(HDC dc,RECT rc,bool on,COLORREF bg,COLORREF track,COLORREF knob) noexcept {
 const int w=rc.right-rc.left,h=rc.bottom-rc.top;if(w<h||h<4)return false;
 return raster(dc,rc.left,rc.top,w,h,[=](double x,double y){
  if(!rounded(x,y,w,h,h*.5))return bg;
  const double dx=x-(on?w-h*.5:h*.5),dy=y-h*.5,rad=h*.35;
  return dx*dx+dy*dy<=rad*rad?knob:track;
 });
}
}
