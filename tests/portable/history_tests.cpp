#include "LedoGDIHistory.hpp"
#include "LedoGDILayout.hpp"
#include <cassert>
#include <vector>
#include <climits>
using namespace ledo_gdi;
int main(){
    HistorySeries<4> s;assert(s.size()==0);assert(s.add(1000,10));assert(s.add(1001,50));assert(!s.add(1000,99));assert(s.add(1001,40));assert(!s.add(1001,40));assert(s.size()==2);assert(s.at(1).value==40);
    s.add(1002,5);s.add(1003,20);s.add(1004,12);assert(s.size()==4&&s.at(0).tick==1001);assert(s.first_at_or_after(1003)==2);assert(s.first_at_or_after(1005)==4);assert(s.at(99).value==0);
    assert(s.gap(1005));assert(!s.gap(1006));assert(s.add(static_cast<std::uint64_t>(UINT32_MAX)+2000,15));assert(s.size()==1);assert(s.add(static_cast<std::uint64_t>(UINT32_MAX)+2001,65536));assert(s.at(1).value==0);
    HistorySeries<12> v;v.add(901,20);v.add(902,90);v.add(903,10);v.add(904,40);v.add(905,30);v.gap(906);v.add(907,45);v.add(1100,99);
    std::vector<unsigned> values;int gaps=0;history_pixels(v,1000,1000,1,[&](int x,unsigned p){assert(x==1);values.push_back(p);},[&]{++gaps;});
    assert((values==std::vector<unsigned>{20,90,10,30,45}));assert(gaps==1);
    values.clear();history_pixels(v,1000,50,100,[&](int,unsigned p){values.push_back(p);},[]{});assert(values.empty());
    LayoutItem items[]={{20,0},{0,1},{0,2}};Box b[3];assert(stack_layout({0,0,120,30},Axis::Horizontal,96,5,items,b,3));assert((b[0]==Box{0,0,20,30}));assert((b[1]==Box{25,0,30,30}));assert((b[2]==Box{60,0,60,30}));
    assert(stack_layout({3,4,50,90},Axis::Vertical,144,4,items,b,3));assert(b[0].height==30&&b[2].y+b[2].height==94);
    assert(stack_layout({0,0,2,5},Axis::Horizontal,96,10,items,b,3));for(auto x:b)assert(x.width>=0&&x.x+x.width<=2);
    assert(!stack_layout({INT_MAX,0,1,1},Axis::Horizontal,96,0,items,b,3));assert(!stack_layout({0,0,-1,1},Axis::Horizontal,96,0,items,b,3));assert(stack_layout({},Axis::Horizontal,96,0,nullptr,nullptr,0));
    LayoutItem huge[]={{0,UINT_MAX},{0,UINT_MAX},{0,UINT_MAX}};assert(stack_layout({0,0,INT_MAX,10},Axis::Horizontal,96,0,huge,b,3));assert(b[2].x+b[2].width==INT_MAX);
}
