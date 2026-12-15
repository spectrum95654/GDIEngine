#include "LedoGDIActiveCardLayout.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){
 auto a=active_card_layout(586,96,96);
 assert((a.primary_icon==Box{8,5,36,36}));assert((a.primary_text==Box{51,5,164,18}));
 assert((a.source_icon==Box{358,13,20,20}));assert((a.level_icon==Box{491,13,20,20}));
 assert((a.divider==Box{8,44,570,1}));assert((a.metric_icons[2]==Box{399,54,32,32}));
 for(unsigned dpi:{96u,120u,144u,168u,192u})for(int w:{1,250,586,1000})for(int h:{1,48,96,130}){
  auto b=active_card_layout(scale(w,dpi),scale(h,dpi),dpi);
  auto check=[&](Box x){assert(x.x>=0&&x.y>=0&&x.width>=0&&x.height>=0&&x.x+x.width<=scale(w,dpi)&&x.y+x.height<=scale(h,dpi));};
  for(auto x:{b.primary_icon,b.primary_text,b.secondary_text,b.source_icon,b.source_text,b.level_icon,b.level_text,b.divider})check(x);
  assert(b.primary_icon.x+b.primary_icon.width<=b.primary_text.x);assert(b.source_icon.x+b.source_icon.width<=b.source_text.x);assert(b.source_text.x+b.source_text.width<=b.level_icon.x);assert(b.level_icon.x+b.level_icon.width<=b.level_text.x);
  for(unsigned i=0;i<3;++i){check(b.metric_icons[i]);check(b.metric_labels[i]);check(b.metric_values[i]);assert(b.metric_icons[i].x+b.metric_icons[i].width<=b.metric_labels[i].x);assert(b.metric_labels[i].y+b.metric_labels[i].height<=b.metric_values[i].y);if(i<2)assert(b.metric_values[i].x+b.metric_values[i].width<=b.metric_icons[i+1].x);}
 }
 assert(active_card_layout(0,96,96).primary_icon.width==0);
}
