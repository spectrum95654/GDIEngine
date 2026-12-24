#include "GDITransform.hpp"
#include "GDIScientificModel.hpp"
#include "GDILayerModel.hpp"
#include "GDIGridRows.hpp"
#include <cassert>
#include <cmath>
using namespace gdi_engine;
static bool filter(void*,int i) noexcept{return i%2==0;}
static int group(void*,int i) noexcept{return i%3;}
int main(){
 auto t=Transform2D::translation(5,8)*Transform2D::rotation(1.5707963267948966)*Transform2D::scaling(2,3);auto p=t.map({1,2});assert(std::abs(p.x+1)<1e-9&&std::abs(p.y-10)<1e-9);Transform2D inv;assert(t.inverse(inv));auto q=inv.map(p);assert(std::abs(q.x-1)<1e-9&&std::abs(q.y-2)<1e-9);assert(!Transform2D::scaling(0,2).inverse(inv));
 std::uint32_t dst[]={0xff,0xff,0xff,0xff,0xdeadbeef,0xdeadbeef};std::uint32_t src[]={0x80ff0000,0xff00ff00};assert(compose_layer(dst,2,2,2,{src,2,1,2,-1,0,255}));assert(dst[0]==0xff00&&dst[1]==0xff);assert(compose_layer(dst,2,2,2,{src,2,1,2,1,1,255}));assert(dst[3]==0x80007f&&dst[4]==0xdeadbeef);assert(blend_layer_pixel(0x112233,0xffffffff,0)==0x112233);assert(!compose_layer(dst,2,2,1,{src,2,1,2,0,0,255}));
 TechnicalPoint samples[]={{0,0},{1,10},{2,100},{3,-1}};ScientificGeometry cache;TechnicalAxis x{0,3},y{1,100,TechnicalScale::Logarithmic};Box plot{10,20,101,101};assert(cache.prepare(samples,4,1,x,y,plot)&&cache.builds()==1);assert(!cache.vertices()[0].valid&&cache.vertices()[1].valid&&std::abs(cache.vertices()[1].position.y-70)<1e-9);assert(cache.prepare(samples,4,1,x,y,plot)&&cache.builds()==1);samples[1].y=100;assert(cache.prepare(samples,4,2,x,y,plot)&&cache.builds()==2&&cache.vertices()[1].position.y==20);Box band;assert(scientific_band(y,0,10,plot,band)&&band.y==70&&band.height==51);assert(!scientific_band(y,101,102,plot,band));cache.clear();assert(cache.bytes()==0);
 auto interval=calendar_interval({2026,12,31},{2026,12,1});assert(calendar_interval_contains(interval,{2026,12,19})&&!calendar_interval_contains(interval,{2027,1,1}));assert(calendar_interval_equal(interval,calendar_interval({2026,12,1},{2026,12,31})));
 GridRowView v;assert(v.refresh(1000000000,nullptr)&&v.index_bytes()==0&&v.at(999999999).source==999999999);assert(v.refresh(10000,nullptr,filter)&&v.size()==5000&&v.at(4999).source==9998);assert(v.refresh(8,nullptr,filter,group)&&v.size()==7);assert(v.visible_index(6)==2&&v.visible_index(1)==-1&&v.source_index(0)==-1&&v.is_group_header(0));assert(v.at(0).header&&v.at(1).source==0&&v.at(2).source==6&&v.at(3).header&&v.at(4).source==4&&v.at(6).source==2);assert(!v.refresh(-1,nullptr)&&v.size()==7);assert(v.refresh(3,nullptr)&&!v.index_bytes());
 assert(v.refresh(100000,nullptr,filter,group)&&v.size()==50003);for(int i=0;i<100000;++i){const int j=v.visible_index(i);assert(i%2?j==-1:(j>=0&&v.source_index(j)==i));}assert(v.refresh(100000,nullptr,filter));for(int i=0;i<100000;++i)assert(v.visible_index(i)==(i%2?-1:i/2));assert(v.refresh(0,nullptr)&&v.index_bytes()==0);
}
