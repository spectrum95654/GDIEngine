#include "LedoGDIOsdPosition.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){auto p=osd_bounds(0,0,2560,1600,156,156);assert(p.x==1202&&p.y==32&&p.width==156&&p.height==156);p=osd_bounds(-1920,100,1920,1080,156,156);assert(p.x==-1038&&p.y==121);p=osd_bounds(20,30,100,80,156,156);assert(p.x==20&&p.y==30&&p.width==100&&p.height==80);p=osd_bounds(0,0,0,10,3,3);assert(p.width==0);}
