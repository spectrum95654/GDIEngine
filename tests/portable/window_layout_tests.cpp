#include "GDIWindowLayout.hpp"
#include <cassert>
using namespace gdi_engine;
int main(){
 static_assert(header_content_top(96)==30&&header_content_top(144)==45);
 const int widths[]={26,26,26,26};
 auto a=header_layout(450,96,widths,4);
 assert(a.height==28);assert((a.icon==Box{5,3,22,22}));
 assert((a.buttons[3]==Box{419,2,26,24}));assert((a.buttons[0]==Box{335,2,26,24}));
 assert(a.title.y==0&&a.credits.height==0);assert(a.title.x==35);
 assert(a.title.x+a.title.width<=a.buttons[0].x);assert(a.credits.y+a.credits.height<=28);
 for(unsigned dpi: {96u,120u,144u,168u,192u,240u,288u}){
  for(int width=0;width<2400;width+=3){
   auto b=header_layout(width,dpi,widths,4);assert(b.height==scale(28,dpi));
   int last_right=0;bool seen=false;
   for(int i=0;i<4;++i){const auto q=b.buttons[i];if(!q.width){assert(!seen);continue;}seen=true;
    assert(q.x>=last_right&&q.x+q.width<=width&&q.y>=0&&q.y+q.height<=b.height);
    assert(q.width==scale(26,dpi)&&q.height==scale(24,dpi));
    assert(b.title.x+b.title.width<=q.x||b.title.width==0);last_right=q.x+q.width;
   }
   if(width>=scale(26,dpi)+2*scale(5,dpi))assert(b.buttons[3].width>0);
   if(b.icon.width){assert(b.icon.x+b.icon.width<=width);assert(b.icon.y+b.icon.height<=b.height);assert(b.icon.x+b.icon.width<=b.title.x);}
   if(b.title.width)assert(b.title.x+b.title.width<=width);
  }
 }
 auto narrow=header_layout(110,96,widths,4);assert(narrow.buttons[3].width==26&&!narrow.buttons[0].width&&!narrow.buttons[2].width);
 auto empty=header_layout(450,96,nullptr,0,false);assert(!empty.icon.width&&empty.title.width>400);
 const int mixed[]={80,120,34};auto m=header_layout(800,96,mixed,3);assert(m.buttons[0].width==80&&m.buttons[1].width==120&&m.buttons[2].width==34);
 assert(header_layout(500,96,nullptr,2).buttons[0].width==0);
 assert(header_layout(500,96,widths,header_max_buttons+1).buttons[0].width==0);
 assert(header_layout(500,0,widths,4).height==28);
 for(unsigned d:{96u,120u,144u,192u})for(int w=0;w<1200;w+=3){
  const auto old=header_layout(w,d,widths,4);
  const auto r=header_layout(w,d,widths,4,true,header_height,scale(145,d));
  assert(old.buttons==r.buttons&&old.icon==r.icon&&old.height==r.height);
  if(r.status.width){assert(std::abs(2*r.status.x+r.status.width-w)<=2);assert(r.title.width>=scale(100,d));assert(r.title.x+r.title.width<=r.status.x);assert(r.status.x+r.status.width<=w);for(auto b:r.buttons)if(b.width)assert(r.status.x+r.status.width<=b.x);}
  else assert(old.title==r.title);
 }
 auto visible_status=header_layout(618,96,widths,4,true,header_height,140);assert(visible_status.status.width==140);
 for(unsigned d:{96u,120u,144u,192u,288u})for(int w=0;w<1400;w+=3){
  auto old=header_layout(w,d,widths,4,true,28,scale(145,d));
  auto a=header_layout(w,d,widths,4,true,28,scale(145,d),scale(48,d));
  assert(a.buttons==old.buttons&&a.icon==old.icon&&a.height==old.height);
  if(a.right_text.width){assert(a.title.x+a.title.width<=a.right_text.x);if(a.status.width)assert(a.status.x+a.status.width<=a.right_text.x);for(auto b:a.buttons)if(b.width)assert(a.right_text.x+a.right_text.width<=b.x);}
  else assert(a.title==old.title&&a.status==old.status);
 }
 auto clock=header_layout(618,96,widths,4,true,28,140,48);assert(clock.right_text.width==48&&clock.status.width>=66);
 auto tall=header_layout(500,96,widths,4,true,44);assert(tall.height==44&&tall.icon.y==11&&tall.buttons[0].y==10);
 assert(frame_hit(0,0,500,300,5)==FrameHit::TopLeft);
 assert(frame_hit(499,299,500,300,5)==FrameHit::BottomRight);
 assert(frame_hit(200,4,500,300,5)==FrameHit::Top);
 assert(frame_hit(200,6,500,300,5)==FrameHit::Client);
 assert(frame_hit(-1,0,500,300,5)==FrameHit::Client);
}
