#include "LedoGDIColorPaletteModel.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){
 for(int d:{96,120,144,192}){int width=690*d/96,height=24*d/96,gap=4*d/96;for(auto shape:{ColorSwatchShape::Rectangle,ColorSwatchShape::Square,ColorSwatchShape::Circle})for(int i=0;i<20;++i){auto a=palette_cell(width,20,i,10,height,gap,shape);assert(a.w>0&&a.h>0&&a.x>=0&&a.x+a.w<=width);assert(a.contains(a.x,a.y)&&!a.contains(a.x+a.w,a.y));if(i%10){auto b=palette_cell(width,20,i-1,10,height,gap,shape);assert(b.x+b.w+gap<=a.x);}if(i>=10){auto b=palette_cell(width,20,i-10,10,height,gap,shape);assert(b.y+b.h+gap<=a.y);}if(shape!=ColorSwatchShape::Rectangle)assert(a.w==a.h);}}
 assert(palette_cell(0,20,0,10,24,4,ColorSwatchShape::Rectangle).w==0);assert(palette_cell(80,2,2,2,24,4,ColorSwatchShape::Rectangle).w==0);
 for(int dpi:{96,120,144,192,288})for(int width:{20,80,166})for(auto style:{ColorButtonStyle::Full,ColorButtonStyle::Sample,ColorButtonStyle::BottomStripe,ColorButtonStyle::SideStripe}){
  const int w=width*dpi/96,h=30*dpi/96;auto g=color_button_geometry(w,h,4*dpi/96,2*dpi/96,30*dpi/96,6*dpi/96,style);
  for(auto a:{g.content,g.sample})assert(a.x>=0&&a.y>=0&&a.w>=0&&a.h>=0&&a.x+a.w<=w&&a.y+a.h<=h);
  if(style==ColorButtonStyle::Full)assert(g.content.w==w&&g.content.h==h&&g.sample.w==0);
  else if(style==ColorButtonStyle::BottomStripe)assert(g.content.y+g.content.h<=g.sample.y);
  else assert(g.sample.x+g.sample.w<=g.content.x);
 }
 assert(palette_dark_mark(255,255,255)&&palette_dark_mark(255,255,0)&&palette_dark_mark(0,255,0));assert(!palette_dark_mark(0,0,0)&&!palette_dark_mark(0,0,255));
}
