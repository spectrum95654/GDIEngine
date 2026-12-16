#pragma once
#include "LedoGDILayout.hpp"
namespace ledo_gdi {
struct DropdownExtent { int rows=0, height=0; bool above=false; };
// Distances to monitor work-area edges; two physical-pixel borders.
constexpr DropdownExtent dropdown_extent(int count,int row,int below,int above,int max_rows=8) noexcept {
    if(count<=0||row<=0||max_rows<=0)return {};
    int desired=std::min(count,max_rows);
    int b=(below>2?below-2:0)/row,a=(above>2?above-2:0)/row;
    bool up=b<desired&&a>b;
    int n=std::min(desired,up?a:b);
    return {n,n?n*row+2:0,up};
}
constexpr int dropdown_reveal(int first,int selected,int count,int rows) noexcept {
    int limit=std::max(0,std::max(0,count)-std::max(0,rows));first=std::clamp(first,0,limit);
    if(selected<0||selected>=count||rows<=0)return first;
    if(selected<first)return selected;
    if(selected-first>=rows)return std::min(limit,selected-rows+1);
    return first;
}
// Placement in screen pixels; supports negative monitor coordinates and both edges.
struct AnchoredPopupPlacement {Box bounds{};int arrow_x=0;bool above=false;};
constexpr AnchoredPopupPlacement anchored_popup(Box work,Box anchor,int width,int height,int arrow_margin) noexcept {
 if(work.width<=0||work.height<=0||width<=0||height<=0)return {};
 width=std::min(width,work.width);height=std::min(height,work.height);
 const int center=anchor.x+anchor.width/2, bottom=anchor.y+anchor.height;
 const int below=work.y+work.height-bottom,above=anchor.y-work.y;
 const bool up=below<height&&above>below;
 const int x=std::clamp(center-width/2,work.x,work.x+work.width-width),y=std::clamp(up?anchor.y-height:bottom,work.y,work.y+work.height-height);
 const int margin=std::clamp(arrow_margin,0,width/2);
 return {{x,y,width,height},std::clamp(center-x,margin,width-margin),up};
}
}
