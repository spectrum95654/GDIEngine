#include "LedoGDIColorPaletteModel.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){
 for(int d:{96,120,144,192}){int width=690*d/96,height=24*d/96,gap=4*d/96;for(auto shape:{ColorSwatchShape::Rectangle,ColorSwatchShape::Square,ColorSwatchShape::Circle})for(int i=0;i<20;++i){auto a=palette_cell(width,20,i,10,height,gap,shape);assert(a.w>0&&a.h>0&&a.x>=0&&a.x+a.w<=width);assert(a.contains(a.x,a.y)&&!a.contains(a.x+a.w,a.y));if(i%10){auto b=palette_cell(width,20,i-1,10,height,gap,shape);assert(b.x+b.w+gap<=a.x);}if(i>=10){auto b=palette_cell(width,20,i-10,10,height,gap,shape);assert(b.y+b.h+gap<=a.y);}if(shape!=ColorSwatchShape::Rectangle)assert(a.w==a.h);}}
 assert(palette_cell(0,20,0,10,24,4,ColorSwatchShape::Rectangle).w==0);assert(palette_cell(80,2,2,2,24,4,ColorSwatchShape::Rectangle).w==0);
 assert(palette_dark_mark(255,255,255)&&palette_dark_mark(255,255,0)&&palette_dark_mark(0,255,0));assert(!palette_dark_mark(0,0,0)&&!palette_dark_mark(0,0,255));
}
