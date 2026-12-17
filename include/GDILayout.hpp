#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <limits>
#include "GDIVisualMetrics.hpp"
namespace gdi_engine {
// Logical 96-DPI units; no allocations or platform dependency.
constexpr int scale(int logical, unsigned dpi) noexcept {
    const auto v=static_cast<std::int64_t>(logical)*(dpi?dpi:96u);
    const auto r=(v>=0?v+48:v-48)/96;
    return r>INT32_MAX?INT32_MAX:r<INT32_MIN?INT32_MIN:static_cast<int>(r);
}
struct ButtonState { bool selected=false, pressed=false, disabled=false, focused=false; };
enum class VisualState { Normal, Selected, Pressed, Disabled };
constexpr VisualState visual_state(ButtonState s) noexcept {
    return s.disabled?VisualState::Disabled:s.pressed?VisualState::Pressed:s.selected?VisualState::Selected:VisualState::Normal;
}
// Track endpoints are thumb centres, not the edges of its visible circle.
struct SliderTrack {int left=0,right=0,y=0,radius=0;};
constexpr SliderTrack slider_track(int width,int height,int native_left,int native_right,int native_y,unsigned dpi) noexcept {
    if(width<5||height<4)return {};
    const int radius=std::min({scale(9,dpi),(width-3)/2,(height-2)/2});
    if(radius<1)return {};
    const int inset=radius+1,first=inset,last=width-inset;
    if(last<=first)return {};
    int left=std::clamp(native_left,first,last),right=std::clamp(native_right,first,last);
    if(right<=left){left=first;right=last;}
    return {left,right,std::clamp(native_y,inset,height-inset),radius};
}
constexpr int slider_offset(int value,int low,int high,int pixels) noexcept {
    if(high<=low||pixels<=0)return 0;
    const auto v=static_cast<std::int64_t>(std::clamp(value,low,high))-low;
    const auto range=static_cast<std::int64_t>(high)-low;
    return static_cast<int>((v*pixels+range/2)/range);
}
constexpr int slider_value_at(int offset,int low,int high,int pixels) noexcept {
 if(high<=low||pixels<=0)return low;
 const auto span=static_cast<std::int64_t>(high)-low;
 return static_cast<int>(static_cast<std::int64_t>(low)+(span*std::clamp(offset,0,pixels)+pixels/2)/pixels);
}
}

namespace gdi_engine {
struct Box {int x=0,y=0,width=0,height=0;};
constexpr bool operator==(Box a,Box b)noexcept{return a.x==b.x&&a.y==b.y&&a.width==b.width&&a.height==b.height;}
// The visible switch track is 40 x 20 DIP; callers own the larger hit target.
inline constexpr Box toggle_track_box(Box area,unsigned dpi) noexcept {
 if(area.width<=0||area.height<=0)return {};
 const int h=std::min({area.height,area.width/2,scale(switch_height,dpi)});
 if(h<4)return {};
 const int w=std::min(area.width, h*2);
 return {area.x+(area.width-w)/2,area.y+(area.height-h)/2,w,h};
}
struct LayoutItem {int logical_extent=0;unsigned weight=0;};
enum class Axis {Horizontal,Vertical};
// Bounds are physical pixels; fixed extents and gaps are 96-DPI logical units.
// Weighted items divide the remaining space; no allocations, last item absorbs
// rounding. On insufficient space fixed items are clipped; no negative sizes.
inline bool stack_layout(Box bounds,Axis axis,unsigned dpi,int logical_gap,
                         const LayoutItem* items,Box* out,std::size_t count) noexcept {
    if((count&&(!items||!out))||count>4096||bounds.width<0||bounds.height<0)return false;
    if(!count)return true;
    if(static_cast<std::int64_t>(bounds.x)+bounds.width>INT32_MAX||static_cast<std::int64_t>(bounds.y)+bounds.height>INT32_MAX)return false;
    int extent=axis==Axis::Horizontal?bounds.width:bounds.height;
    int gap=std::max(0,scale(logical_gap,dpi));if(count>1)gap=std::min(gap,extent/static_cast<int>(count-1));
    std::int64_t fixed=0;std::uint64_t weights=0;
    for(std::size_t i=0;i<count;++i){if(items[i].weight)weights+=items[i].weight;else fixed+=std::max(0,scale(items[i].logical_extent,dpi));}
    int available=extent-gap*static_cast<int>(count-1);
    int flex=static_cast<int>(std::max<std::int64_t>(0,available-fixed));int pos=0,remaining=available;
    // Incremental division avoids a large cumulative multiplication.
    for(std::size_t i=0;i<count;++i){int size=0;if(items[i].weight){size=weights?static_cast<int>(static_cast<std::uint64_t>(flex)*items[i].weight/weights):0;flex-=size;weights-=items[i].weight;}
        else size=std::max(0,scale(items[i].logical_extent,dpi));
        size=std::min(remaining,size);remaining-=size;
        out[i]=axis==Axis::Horizontal?Box{bounds.x+pos,bounds.y,size,bounds.height}:Box{bounds.x,bounds.y+pos,bounds.width,size};
        pos+=size;if(i+1<count)pos+=gap;
    }return true;
}
}

namespace gdi_engine {
// Insets and gaps use logical units; output boxes use physical pixels.
struct LayoutInsets {int left=0,top=0,right=0,bottom=0;};
constexpr bool valid_layout_box(Box b) noexcept {
    return b.width>=0&&b.height>=0&&static_cast<std::int64_t>(b.x)+b.width<=INT32_MAX&&static_cast<std::int64_t>(b.y)+b.height<=INT32_MAX;
}
inline Box inset_layout(Box b,LayoutInsets m,unsigned dpi) noexcept {
    if(!valid_layout_box(b))return {};
    int l=std::clamp(scale(m.left,dpi),0,b.width),t=std::clamp(scale(m.top,dpi),0,b.height);
    int r=std::clamp(scale(m.right,dpi),0,b.width-l),d=std::clamp(scale(m.bottom,dpi),0,b.height-t);
    return {b.x+l,b.y+t,b.width-l-r,b.height-t-d};
}
// Equal tracks with deterministic remainder distribution. No allocation or HWND.
struct GridLayout {
    Box bounds{}; unsigned dpi=96; int columns=1,rows=1,gap_x=0,gap_y=0; LayoutInsets margins{};
    Box cell(int column,int row,int column_span=1,int row_span=1) const noexcept {
        if(!valid_layout_box(bounds)||columns<=0||rows<=0||column<0||row<0||column>=columns||row>=rows||column_span<=0||row_span<=0||column_span>columns-column||row_span>rows-row)return {};
        const Box b=inset_layout(bounds,margins,dpi);
        auto track=[&](int total,int n,int gap,int i,int span,int& start,int& length){
            gap=n>1?std::clamp(scale(gap,dpi),0,total/(n-1)):0;
            const int space=total-gap*(n-1);
            auto edge=[&](int k){return static_cast<int>(static_cast<std::int64_t>(space)*k/n);};
            start=edge(i)+gap*i;
            length=edge(i+span)-edge(i)+gap*(span-1);
        };
        int x,y,w,h;track(b.width,columns,gap_x,column,column_span,x,w);track(b.height,rows,gap_y,row,row_span,y,h);
        return {b.x+x,b.y+y,w,h};
    }
};
enum LayoutAnchor : unsigned {AnchorLeft=1,AnchorTop=2,AnchorRight=4,AnchorBottom=8};
// Input child is relative to old parent; return relative to new parent.
// Both edges stretch, trailing edge alone preserves its distance, neither centers.
inline Box anchored_layout(Box child,Box old_parent,Box new_parent,unsigned anchors) noexcept {
    if(!valid_layout_box(child)||!valid_layout_box(old_parent)||!valid_layout_box(new_parent))return {};
    auto dimension=[](int pos,int size,int old_size,int new_size,bool leading,bool trailing,int& p,int& s){
        const auto delta=static_cast<std::int64_t>(new_size)-old_size;
        std::int64_t start=pos,length=size;
        if(leading&&trailing)length+=delta;else if(trailing)start+=delta;else if(!leading)start+=delta/2;
        start=std::clamp<std::int64_t>(start,0,new_size);
        length=std::clamp<std::int64_t>(length,0,new_size-start);
        p=static_cast<int>(start);s=static_cast<int>(length);
    };
    Box out;dimension(child.x,child.width,old_parent.width,new_parent.width,anchors&AnchorLeft,anchors&AnchorRight,out.x,out.width);
    dimension(child.y,child.height,old_parent.height,new_parent.height,anchors&AnchorTop,anchors&AnchorBottom,out.y,out.height);return out;
}
}
