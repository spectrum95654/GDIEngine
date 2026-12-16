#include "LedoGDIWindowLayout.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){
 const int widths[]={32,32,32,32};
 auto a=header_layout(450,96,widths,4);
 assert(a.height==32);assert((a.icon==Box{5,1,30,30}));
 assert((a.buttons[3]==Box{413,1,32,30}));assert((a.buttons[0]==Box{308,1,32,30}));
 assert(a.title.y==0&&a.credits.height==0);assert(a.title.x==43);
 assert(a.title.x+a.title.width<=a.buttons[0].x);assert(a.credits.y+a.credits.height<=32);
 for(unsigned dpi: {96u,120u,144u,168u,192u,240u,288u}){
  for(int width=0;width<2400;width+=3){
   auto b=header_layout(width,dpi,widths,4);assert(b.height==scale(32,dpi));
   int last_right=0;bool seen=false;
   for(int i=0;i<4;++i){const auto q=b.buttons[i];if(!q.width){assert(!seen);continue;}seen=true;
    assert(q.x>=last_right&&q.x+q.width<=width&&q.y>=0&&q.y+q.height<=b.height);
    assert(q.width==scale(32,dpi)&&q.height==scale(30,dpi));
    assert(b.title.x+b.title.width<=q.x||b.title.width==0);last_right=q.x+q.width;
   }
   if(width>=scale(32,dpi)+2*scale(5,dpi))assert(b.buttons[3].width>0);
   if(b.icon.width){assert(b.icon.x+b.icon.width<=width);assert(b.icon.y+b.icon.height<=b.height);assert(b.icon.x+b.icon.width<=b.title.x);}
   if(b.title.width)assert(b.title.x+b.title.width<=width);
  }
 }
 auto narrow=header_layout(110,96,widths,4);assert(narrow.buttons[3].width==32&&!narrow.buttons[0].width&&!narrow.buttons[2].width);
 auto empty=header_layout(450,96,nullptr,0,false);assert(!empty.icon.width&&empty.title.width>400);
 const int mixed[]={80,120,34};auto m=header_layout(800,96,mixed,3);assert(m.buttons[0].width==80&&m.buttons[1].width==120&&m.buttons[2].width==34);
 assert(header_layout(500,96,nullptr,2).buttons[0].width==0);
 assert(header_layout(500,96,widths,header_max_buttons+1).buttons[0].width==0);
 assert(header_layout(500,0,widths,4).height==32);
 auto tall=header_layout(500,96,widths,4,true,44);assert(tall.height==44&&tall.icon.y==7&&tall.buttons[0].y==7);
 assert(frame_hit(0,0,500,300,5)==FrameHit::TopLeft);
 assert(frame_hit(499,299,500,300,5)==FrameHit::BottomRight);
 assert(frame_hit(200,4,500,300,5)==FrameHit::Top);
 assert(frame_hit(200,6,500,300,5)==FrameHit::Client);
 assert(frame_hit(-1,0,500,300,5)==FrameHit::Client);
}
