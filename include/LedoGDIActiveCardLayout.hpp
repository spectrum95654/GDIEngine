#pragma once
#include "LedoGDILayout.hpp"
#include <array>
namespace ledo_gdi {
// Original 586 x 96 logical composition. Scale to the supplied rectangle;
// caller chooses fonts for DPI. Narrow rectangles truncate text, never overlap slots.
inline constexpr int active_card_width=586,active_card_height=96;
enum class ActiveCardSlot : unsigned { Primary, Source, Level, Metric0, Metric1, Metric2 };
struct ActiveCardLayout {
 Box primary_icon,primary_text,secondary_text,source_icon,source_text,level_icon,level_text,divider;
 std::array<Box,3> metric_icons{},metric_labels{},metric_values{};
};
constexpr ActiveCardLayout active_card_layout(int width,int height,unsigned dpi) noexcept {
 ActiveCardLayout out{};if(width<=0||height<=0)return out;
 auto x=[width](int n){return static_cast<int>((static_cast<std::int64_t>(width)*n+293)/586);};
 auto y=[height](int n){return static_cast<int>((static_cast<std::int64_t>(height)*n+48)/96);};
 auto box=[&](int l,int t,int r,int b){return Box{x(l),y(t),x(r)-x(l),y(b)-y(t)};};
 auto icon=[&](int l,int t,int r,int b,int logical){auto a=box(l,t,r,b);int n=std::min({scale(logical,dpi),a.width,a.height});return Box{a.x+(a.width-n)/2,a.y+(a.height-n)/2,n,n};};
 out.primary_icon=icon(8,5,44,41,36);out.primary_text=box(51,5,215,23);out.secondary_text=box(51,23,215,41);
 out.source_icon=icon(358,13,378,33,20);out.source_text=box(383,7,488,39);
 out.level_icon=icon(491,13,511,33,20);out.level_text=box(517,6,581,39);
 out.divider=box(8,44,578,45);
 for(int i=0;i<3;++i){int l=8+195*i;out.metric_icons[i]=icon(l+1,54,l+33,86,32);out.metric_labels[i]=box(l+39,48,l+185,65);out.metric_values[i]=box(l+39,65,l+185,94);}
 return out;
}
}
