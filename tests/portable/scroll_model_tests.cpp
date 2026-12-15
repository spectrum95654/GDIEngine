#include "LedoGDIScrollModel.hpp"
#include <cassert>
#include <climits>
using namespace ledo_gdi;
int main(){
 ScrollModel m;assert(!m.visible()&&!m.set(1));m.range(1000,200,20);assert(m.visible()&&m.maximum()==800);
 auto t=m.thumb(200,24);assert(t.top==0&&t.height==40);assert(m.set(400));assert(m.thumb(200,24).top==80);
 assert(m.drag(160,200,24)&&m.position()==800);assert(m.drag(0,200,24)&&m.position()==0);
 assert(m.line(1)&&m.position()==20);assert(m.page(1)&&m.position()==220);
 assert(!m.wheel(60,3));assert(m.wheel(60,3)&&m.position()==280);assert(m.wheel(-120,3)&&m.position()==220);
 assert(m.wheel(120,0,true)&&m.position()==420);assert(!m.wheel(120,0));
 assert(m.move(INT64_MAX)&&m.position()==800);assert(m.move(INT64_MIN)&&m.position()==0);
 m.range(INT_MAX,1,INT_MAX);assert(m.wheel(INT_MAX,UINT_MAX)&&m.position()==INT_MAX-1);
 m.range(100,200);assert(!m.visible()&&m.position()==0&&m.thumb(200,24).height==0);
 m.range(-1,-1);assert(!m.visible()&&!m.wheel(120,3));
 m.range(10000,100);assert(m.thumb(100,24).height==24);assert(m.drag(76,100,24)&&m.position()==9900);
 assert(!m.drag(0,1,24));
 for(unsigned dpi:{96u,120u,144u,168u,192u,240u,288u}){
  int cross=scale(14,dpi),len=scale(200,dpi);ScrollThumb a{scale(30,dpi),scale(24,dpi)};
  auto v=scroll_geometry(Axis::Vertical,cross,len,dpi,false,a);assert(v.track.width==scale(6,dpi)&&v.track.height==len);assert(v.thumb.y==a.top&&v.thumb.height==a.height);
  auto h=scroll_geometry(Axis::Horizontal,len,cross,dpi,true,a);assert(h.track.height==scale(10,dpi)&&h.thumb.x==a.top&&h.thumb.width==a.height);
 }
 for(int content=1;content<300;content+=7)for(int view=1;view<content;view+=5)for(int track=2;track<80;track+=9){
   int min=std::min(24,track-1);auto t0=scroll_thumb(content,view,0,track,min),t1=scroll_thumb(content,view,content-view,track,min);
   assert(t0.height>=min&&t0.top==0&&t1.top+t1.height==track);assert(scroll_from_thumb(content,view,t1.top,track,min)==content-view);
 }
}
