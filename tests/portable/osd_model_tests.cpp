#include "GDIOsdModel.hpp"
#include "GDILayout.hpp"
#include "GDIProfileGeometry.hpp"
#include <cassert>
#include <cwchar>
#include <initializer_list>
using namespace gdi_engine;
namespace {
struct Point {int x,y;};
struct Recorder {
 unsigned lines=0,paths=0,curves=0,rects=0,circles=0,solid_shapes=0,slashes=0;
 void line(int,int,int,int){++lines;}
 void path(std::initializer_list<Point> p){assert(p.size()>=2);++paths;}
 void curve(int,int,std::initializer_list<Point> p){assert(p.size()%3==0);++curves;}
 void rounded(int,int,int,int,int){++rects;}
 void circle(int,int,int){++circles;}
 void solid(std::initializer_list<Point> p){assert(p.size()>=3);++solid_shapes;}
 void slash(){++slashes;}
};
}
int main(){
 static_assert(osd_state_count==19&&static_cast<unsigned>(OsdState::ScrollOn)==17);
 static_assert(static_cast<unsigned>(OsdState::Turbo)==0&&static_cast<unsigned>(OsdState::TouchpadOn)==12);
 static_assert(static_cast<unsigned>(OsdState::Battery)==13&&static_cast<unsigned>(OsdState::AlsOff)==16);
 static_assert(osd_width==156&&osd_height==156&&osd_radius==7);
 static_assert(osd_text_size==14&&osd_name_size==14&&osd_state_size==14&&osd_value_size==14);
 static_assert(standard_visual_metrics.text_size==12&&font_value==22); // Other UI is unchanged.
 static_assert(osd_original_icon_size==96&&osd_device_icon_size==80&&osd_icon_center_y==55);
 static_assert(osd_icon_center_y-osd_original_icon_size/2==7);
 static_assert(osd_icon_center_y-osd_device_icon_size/2==15);
 static_assert(osd_icon_center_y+osd_original_icon_size/2<osd_main_top);
 static_assert(osd_main_bottom<osd_secondary_top&&osd_secondary_bottom<int(osd_height));
 static_assert(osd_icon_center_y+osd_original_icon_size/2<osd_single_top&&osd_single_bottom<int(osd_height));
 for(unsigned dpi:{96u,120u,144u,192u}){
  assert(scale(osd_main_top,dpi)>scale(osd_icon_center_y,dpi)+scale(osd_original_icon_size,dpi)/2);
  assert(scale(osd_main_bottom,dpi)<scale(osd_secondary_top,dpi));
  assert(scale(osd_secondary_bottom,dpi)<scale(osd_height,dpi));
  assert(scale(osd_main_bottom-osd_main_top,dpi)>=scale(osd_text_size,dpi));
 }
 for(unsigned i=0;i<osd_state_count;++i){
  const auto s=static_cast<OsdState>(i);assert(valid_osd_value(s,85));
  const auto p=osd_presentation(s);assert(*p.name);
  assert((*p.subtitle!=0)==(i>=5));assert(p.numeric==(i==13||i==14));
  assert(osd_uses_predator_geometry(s)==(i<13||i>=17));
  if(i<13){Recorder r;predator_geometry::osd(r,static_cast<int>(i));assert(r.lines+r.paths+r.curves+r.rects>0);}
 }
 for(auto s:{OsdState::Battery,OsdState::BatteryCharging}){
  assert(valid_osd_value(s,0)&&valid_osd_value(s,100));
  assert(!valid_osd_value(s,-1)&&!valid_osd_value(s,101));
 }
 assert(!valid_osd(OsdState::Count)&&!valid_osd_value(static_cast<OsdState>(255),0));
 assert(std::wcscmp(osd_presentation(OsdState::ScrollOn).subtitle,L"Activado")==0);
 assert(std::wcscmp(osd_presentation(OsdState::ScrollOff).subtitle,L"Desactivado")==0);
 Recorder on,off;predator_geometry::scroll_lock_osd(on,true);predator_geometry::scroll_lock_osd(off,false);
 assert(on.rects==1&&off.rects==1&&on.curves==1&&off.curves==1&&on.paths==1&&off.paths==1);
 assert(on.lines==off.lines+1);
 // Existing lock geometry still differs only by its original closing segment.
 for(int i:{5,7}){Recorder a,b;predator_geometry::osd(a,i);predator_geometry::osd(b,i+1);assert(a.lines==b.lines+1&&a.paths==b.paths&&a.curves==b.curves&&a.rects==b.rects);}
}
