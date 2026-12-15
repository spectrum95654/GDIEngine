#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <limits>
namespace ledo_gdi {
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
constexpr int slider_offset(int value,int low,int high,int pixels) noexcept {
    if(high<=low||pixels<=0)return 0;
    const auto v=static_cast<std::int64_t>(std::clamp(value,low,high))-low;
    const auto range=static_cast<std::int64_t>(high)-low;
    return static_cast<int>((v*pixels+range/2)/range);
}
}

namespace ledo_gdi {
struct Box {int x=0,y=0,width=0,height=0;};
constexpr bool operator==(Box a,Box b)noexcept{return a.x==b.x&&a.y==b.y&&a.width==b.width&&a.height==b.height;}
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
