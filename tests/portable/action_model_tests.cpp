#include "LedoGDIActionModel.hpp"
#include <cassert>
#include <cwchar>
#include <initializer_list>
using namespace ledo_gdi;
struct Point {int x,y;};
struct GeometryProbe {
 int ops=0;
 void path(std::initializer_list<Point> p){assert(p.size()>=2);++ops;}
 void curve(int,int,std::initializer_list<Point> p){assert(p.size()>=3&&p.size()%3==0);++ops;}
 void rounded(int,int,int,int,int){++ops;}
 void line(int,int,int,int){++ops;}
 void circle(int,int,int){++ops;}
};
int main(){
 using I=action_geometry::ActionIcon;using R=ActionRole;using S=ActionState;
 assert(action_spec(Action::Accept).icon==I::Check);assert(action_spec(Action::Cancel).icon==I::Cancel);
 assert(action_spec(Action::Yes).icon==I::Check&&action_spec(Action::No).icon==I::Cancel);
 assert(action_spec(Action::Apply).role==R::Primary&&action_spec(Action::Delete).role==R::Danger);
 assert(action_spec(Action::Close).role==R::Secondary&&action_spec(Action::Restore).icon==I::Reset);
 assert(action_spec(Action::Import).icon==I::Import&&action_spec(Action::Export).icon==I::Export);
 assert(action_spec(Action::Save).icon==I::Save&&action_spec(Action::Refresh).icon==I::Refresh&&action_spec(Action::Delete).icon==I::Trash);
 for(int n=0;n<12;++n){auto spec=action_spec(static_cast<Action>(n));assert(std::wcslen(spec.label)>0);GeometryProbe p;action_geometry::action_glyph(p,spec.icon);assert(p.ops>0);}
 assert(action_state(true,true,true)==S::Disabled&&action_state(false,true,true)==S::Pressed&&action_state(false,false,true)==S::Hover);
 for(bool dark:{false,true})for(R role:{R::Primary,R::Secondary,R::Danger}){
  auto a=action_palette(dark,role,S::Normal),b=action_palette(dark,role,S::Hover),c=action_palette(dark,role,S::Pressed),d=action_palette(dark,role,S::Disabled);
  assert(a.paper!=b.paper&&b.paper!=c.paper&&c.paper!=d.paper);
  assert(d.ink!=a.ink);
 }
 assert(action_palette(false,R::Primary,S::Normal).paper==0xE1EFFC);
 assert(action_palette(true,R::Primary,S::Normal).paper==0x243B50);
 for(unsigned dpi:{96u,120u,144u,168u,192u,240u,288u}){
  int text=scale(130,dpi),w=action_width(text,dpi),h=scale(action_height,dpi);
  assert(w>=scale(action_min_width,dpi));auto a=action_content({5,7,w,h},text,dpi);
  assert(a.icon.width==scale(action_icon_size,dpi)&&a.icon.height==a.icon.width);
  assert(a.icon.x>=5+scale(action_padding,dpi));assert(a.label.x-a.icon.x-a.icon.width==scale(action_gap,dpi));assert(a.label.width==text);
  assert(a.label.x+a.label.width<=5+w-scale(action_padding,dpi));
  auto b=action_content({0,0,scale(100,dpi),h},text,dpi);assert(b.label.width<text);assert(b.label.x+b.label.width<=scale(100,dpi));
  auto c=action_content({0,0,1,1},text,dpi);assert(c.icon.width==0&&c.label.width==0);
 }
}
