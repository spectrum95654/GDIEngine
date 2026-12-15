#include "LedoGDICurveModel.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){ThermalCurve c;assert(c.valid());assert(c.interpolate(30)==0&&c.interpolate(65)==50&&c.interpolate(101)==100);assert(c.add(50,45)&&c.add(70,80));assert(!c.add(50,99));assert(c.move(1,75,99));assert(c.points[1].t==69&&c.points[1].v==80);assert(c.valid());assert(!c.remove(0)&&!c.remove(c.count-1));assert(c.remove(1)&&c.valid());assert(c.move(0,100,20)&&c.points[0].t==30);CurvePlot p{10,20,710,120};assert(p.x(30)==10&&p.x(100)==710&&p.y(100)==20&&p.y(0)==120);assert(p.temp(360)==65&&p.value(70)==50);assert(p.hit(c,p.x(c.points[0].t),p.y(c.points[0].v),12)==0);assert(p.hit(c,-500,-500,12)==-1);}
