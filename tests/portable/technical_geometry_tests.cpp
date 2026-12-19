#include "detail/GDITechnicalGeometry.hpp"
#include "GDITechnicalModel.hpp"
using namespace gdi_engine;
#include <cassert>
#include <initializer_list>
using namespace gdi_engine::technical_geometry;
namespace {
struct Point {int x,y;};
struct Recorder {
 int n=16, strokes=0, polygons=0, disks=0, rings=0, rectangles=0, curves=0;
 int size_pixels() const noexcept{return n;}
 void point(int x,int y){assert(x>=2&&x<=22&&y>=2&&y<=23);}
 void line(int x,int y,int a,int b){point(x,y);point(a,b);++strokes;}
 void path(std::initializer_list<Point> p){assert(p.size()>=2);for(auto q:p)point(q.x,q.y);++strokes;}
 void solid(std::initializer_list<Point> p){assert(p.size()>=3);for(auto q:p)point(q.x,q.y);++polygons;}
 void circle(int x,int y,int r){assert(r>0);point(x-r,y-r);point(x+r,y+r);++rings;}
 void filled_circle(int x,int y,int r){assert(r>0);point(x-r,y-r);point(x+r,y+r);++disks;}
 void rounded(int l,int t,int r,int b,int d){point(l,t);point(r,b);assert(r>l&&b>t&&d>0);++rectangles;}
 void curve(int x,int y,std::initializer_list<Point> p){point(x,y);assert(p.size()>0&&p.size()%3==0);for(auto q:p)point(q.x,q.y);++curves;}
};
}
int main(){
 for(int n:{16,20,24,32,40,48,92}){
  Recorder u{n};usb(u);assert(u.strokes==3&&u.polygons==2&&u.disks==2);
  Recorder b{n};bluetooth(b);assert(b.strokes==1);
  Recorder c{n};battery_charge(c);assert(c.rectangles==1&&c.polygons==2);
  for(unsigned level:{0u,1u,25u,50u,100u,101u}){Recorder d{n};battery_level(d,level);assert(d.rectangles==1);assert(d.polygons==((level>=8&&level<=100)?2:1));}
  Recorder g{n};gpu(g);assert(g.rings==2&&g.disks==(n>24?2:0));
  Recorder f{n};fan_compact(f);assert(f.rings==1&&f.curves==3);
  Recorder t{n};temperature(t);assert(t.curves==2&&t.disks==1);
  Recorder l{n},o{n};lock(l,true);lock(o,false);assert(l.strokes==o.strokes+1&&l.rectangles==o.rectangles);
  Recorder a{n},p{n},z{n};copy(a);paste(p);terminal(z);assert(a.rectangles==1&&p.rectangles==1&&z.rectangles==1);assert(p.strokes==(n>20?3:1));
 }
assert(calendar_weekday({2024,2,29})==3);assert(calendar_weekday({2026,12,19})==5);assert(calendar_weekday({2100,2,29})==-1);assert(compare_date(calendar_shift_day({2024,2,28},1),{2024,2,29})==0);assert(compare_date(calendar_shift_day({2024,3,1},-1),{2024,2,29})==0);assert(compare_date(calendar_shift_month({2024,1,31},1),{2024,2,29})==0);assert(compare_date(calendar_shift_day({1900,1,1},-7),{1900,1,1})==0);assert(compare_date(calendar_shift_day({2100,12,31},1),{2100,12,31})==0);}
