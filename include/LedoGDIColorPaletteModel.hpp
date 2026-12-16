#pragma once
#include <algorithm>
#include <cstdint>
namespace ledo_gdi {
enum class ColorSwatchShape { Rectangle, Square, Circle };
struct ColorPaletteStyle { int columns=10, height=24, gap=4, radius=5; ColorSwatchShape shape=ColorSwatchShape::Rectangle; };
struct PaletteCell { int x=0,y=0,w=0,h=0; constexpr bool contains(int a,int b) const noexcept {return a>=x&&b>=y&&a-x<w&&b-y<h;} };
// Physical dimensions supplied by the caller; no allocations or Win32 dependency.
constexpr PaletteCell palette_cell(int width,int count,int index,int columns,int height,int gap,ColorSwatchShape shape) noexcept {
 if(width<=0||count<=0||index<0||index>=count||height<=0||columns<=0)return {};
 columns=std::min(columns,count);gap=std::clamp(gap,0,width/columns);
 const int free=std::max(0,width-gap*(columns-1));const int col=index%columns,row=index/columns;
 const int a=static_cast<int>(static_cast<std::int64_t>(free)*col/columns),b=static_cast<int>(static_cast<std::int64_t>(free)*(col+1)/columns);
 const int w=b-a,x=a+col*gap,y=row*(height+gap);if(shape==ColorSwatchShape::Rectangle)return {x,y,w,height};
 const int n=std::min(w,height);return {x+(w-n)/2,y+(height-n)/2,n,n};
}
constexpr bool palette_dark_mark(unsigned r,unsigned g,unsigned b) noexcept {
 // Approximate luminance with squared channels, biased toward readable contrast.
 return 2126u*r*r+7152u*g*g+722u*b*b>=120000000u;
}
}
