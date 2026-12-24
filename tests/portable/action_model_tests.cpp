#include "GDIActionModel.hpp"
#include <cassert>
#include <cwchar>
#include <initializer_list>
#include "../../examples/catalogs/icon_catalog_layout.hpp"
using namespace gdi_engine;
struct Point {int x,y;};
struct GeometryProbe {
 int ops=0;
 static void point(int x,int y){assert(x>=1&&x<=23&&y>=1&&y<=23);}
 void path(std::initializer_list<Point> p){assert(p.size()>=2);for(auto v:p)point(v.x,v.y);++ops;}
 void solid(std::initializer_list<Point> p){assert(p.size()>=3);for(auto v:p)point(v.x,v.y);++ops;}
 void curve(int x,int y,std::initializer_list<Point> p){assert(p.size()>=3&&p.size()%3==0);point(x,y);for(auto v:p)point(v.x,v.y);++ops;}
 void rounded(int x,int y,int a,int b,int r){point(x,y);point(a,b);assert(a>x&&b>y&&r>=0);++ops;}
 void line(int x,int y,int a,int b){point(x,y);point(a,b);++ops;}
 void circle(int x,int y,int r){point(x-r,y-r);point(x+r,y+r);++ops;}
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
 for(unsigned i=1;i<=static_cast<unsigned>(I::Trash);++i){GeometryProbe p;action_geometry::action_glyph(p,static_cast<I>(i));assert(p.ops>0);}
 for(bool compare:{false,true})for(unsigned n=0;n<=198;++n){auto cap=studio::icon_catalog::capacity(compare),pages=studio::icon_catalog::page_count(n,compare);assert(pages>=1&&pages*cap>=n);assert(pages==1||(pages-1)*cap<n);}
 assert(action_state(true,true,true)==S::Disabled&&action_state(false,true,true)==S::Pressed&&action_state(false,false,true)==S::Hover);
 for(bool dark:{false,true})for(R role:{R::Primary,R::Secondary,R::Danger}){
  auto a=action_palette(dark,role,S::Normal),b=action_palette(dark,role,S::Hover),c=action_palette(dark,role,S::Pressed),d=action_palette(dark,role,S::Disabled);
  assert(a.paper!=b.paper&&b.paper!=c.paper&&c.paper!=d.paper);
  assert(d.ink!=a.ink);
 }
 assert(selected_action_palette(false,S::Normal).paper==0xE1F0FC);
 assert(selected_action_palette(true,S::Normal).ink==0x60B8F4);
 assert(selected_action_palette(false,S::Disabled).ink==action_palette(false,R::Secondary,S::Disabled).ink);
 assert(action_palette(false,R::Primary,S::Normal).paper==0xE1EFFC);
 assert(action_palette(true,R::Primary,S::Normal).paper==0x243B50);
 for(unsigned dpi:{96u,120u,144u,168u,192u,240u,288u}){
  int text=scale(130,dpi),w=action_width(text,dpi),h=scale(action_height,dpi);
  assert(w>=scale(action_min_width,dpi));auto a=action_content({5,7,w,h},text,scale(13,dpi),dpi,ActionLayout{},true,true);
  assert(a.icon.width==scale(action_icon_size,dpi)&&a.icon.height==a.icon.width);
  assert(a.icon.x>=5+scale(action_padding,dpi));assert(a.label.x-a.icon.x-a.icon.width==scale(action_gap,dpi));assert(a.label.width==text);
  assert(a.label.x+a.label.width<=5+w-scale(action_padding,dpi));
  auto b=action_content({0,0,scale(100,dpi),h},text,scale(13,dpi),dpi,ActionLayout{},true,true);assert(b.label.width<text);assert(b.label.x+b.label.width<=scale(100,dpi));
  auto c=action_content({0,0,1,1},text,scale(13,dpi),dpi,ActionLayout{},true,true);assert(c.icon.width==0&&c.label.width==0);
 }
 for(auto pos:{ActionIconPosition::Left,ActionIconPosition::Right,ActionIconPosition::Top,ActionIconPosition::Bottom})for(auto align:{ActionAlignment::Start,ActionAlignment::Center,ActionAlignment::End})for(unsigned dpi:{96u,144u,192u}){
  ActionLayout l;l.position=pos;l.alignment=align;l.icon_size=20;Box b{0,0,scale(150,dpi),scale(70,dpi)};
  auto preferred=action_preferred_size(scale(50,dpi),scale(15,dpi),dpi,l,true,true);auto exact=action_content(preferred,scale(50,dpi),scale(15,dpi),dpi,l,true,true);assert(exact.icon.width==scale(20,dpi)&&exact.label.width==scale(50,dpi));
  auto c=action_content(b,scale(50,dpi),scale(15,dpi),dpi,l,true,true);assert(c.icon.width==scale(20,dpi)&&c.label.width>0);
  for(auto r:{c.icon,c.label})assert(r.x>=0&&r.y>=0&&r.x+r.width<=b.width&&r.y+r.height<=b.height);
  if(pos==ActionIconPosition::Left)assert(c.icon.x+c.icon.width<=c.label.x);if(pos==ActionIconPosition::Right)assert(c.label.x+c.label.width<=c.icon.x);
  if(pos==ActionIconPosition::Top)assert(c.icon.y+c.icon.height<=c.label.y);if(pos==ActionIconPosition::Bottom)assert(c.label.y+c.label.height<=c.icon.y);
 }
 for(unsigned dpi:{96u,120u,144u,192u}){
  Box b{5,7,scale(290,dpi),scale(30,dpi)};auto g=action_trailing_layout(b,dpi);
  assert(g.indicator.width==scale(16,dpi)&&g.indicator.height==g.indicator.width);
  assert(g.indicator.x+g.indicator.width==b.x+b.width-scale(10,dpi));
  assert(g.content.x+g.content.width+scale(6,dpi)==g.indicator.x);
  auto main=action_content(g.content,scale(100,dpi),scale(13,dpi),dpi,ActionLayout{},true,true);
  assert(main.icon.x+main.icon.width<=g.indicator.x&&main.label.x+main.label.width<=g.indicator.x);
  auto narrow=action_trailing_layout({0,0,1,1},dpi);assert(!narrow.indicator.width&&narrow.content.width==1);
 }
 for(unsigned dpi:{96u,120u,144u,192u}){ActionLayout l;l.icon_size=16;l.padding=1;l.vertical_padding=1;Box b{0,0,scale(28,dpi),scale(26,dpi)};auto c=action_content(b,0,0,dpi,l,true,false);assert(c.icon.width==scale(16,dpi));assert(std::abs(2*c.icon.x+c.icon.width-b.width)<=1);assert(std::abs(2*c.icon.y+c.icon.height-b.height)<=1);}
}
