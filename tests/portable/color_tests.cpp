#include "LedoGDIColorModel.hpp"
#include "LedoGDIProfileGeometry.hpp"
#include <cassert>
#include <initializer_list>
#include <limits>
using namespace ledo_gdi::color_model;
struct Point{int x,y;};
struct Recorder {
 unsigned count=0;void line(int,int,int,int){++count;}void circle(int,int,int){++count;}void rounded(int,int,int,int,int){++count;}
 void curve(int,int,std::initializer_list<Point> p){assert(p.size()%3==0);++count;}void path(std::initializer_list<Point> p){assert(p.size()>=2);++count;}void solid(std::initializer_list<Point> p){assert(p.size()>=3);++count;}void slash(){++count;}
};
int main(){
 for(unsigned r=0;r<=255;r+=5)for(unsigned g=0;g<=255;g+=5)for(unsigned b=0;b<=255;b+=5){LedColor c{static_cast<unsigned char>(r),static_cast<unsigned char>(g),static_cast<unsigned char>(b)};auto next=rgb(hsv(c));assert(pixel(next)==pixel(c));}
 for(auto v:palette)assert(pixel(rgb(hsv(unpack(v))))==v);
 assert(hex(L"#00ffA0")&&pixel(*hex(L"#00ffA0"))==0x00ffa0);assert(!hex(L"12345")&&!hex(L"zzzzzz"));assert(component(L"255")==255&&!component(L"256")&&!component(L"-1"));
 assert(spectrum_pixel(unpack(0xff0000),0,0,320,180)==0xffffff);assert(spectrum_pixel(unpack(0xff0000),319,0,320,180)==0xff0000);assert(spectrum_pixel(unpack(0xff0000),319,179,320,180)==0);assert(spectrum_pixel(unpack(0xff0000),0,0,1,1)==0xff0000);
 assert(hue(std::numeric_limits<double>::infinity())==0);
 for(int i=0;i<5;++i){Recorder r;ledo_gdi::predator_geometry::profile(r,i);assert(r.count>0);}
 for(int i=0;i<13;++i){Recorder r;ledo_gdi::predator_geometry::osd(r,i);assert(r.count>0);}
}
