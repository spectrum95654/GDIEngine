#include "LedoGDILayout.hpp"
#include "LedoGDIFormLayout.hpp"
#include <cassert>
#include <climits>
using namespace ledo_gdi;
int main(){
    for(unsigned d:{96u,120u,144u,192u}){FormMatrixLayout f{{10,20,scale(586,d),scale(264,d)},d};auto a=f.cell(0,0),b=f.cell(0,1),c=f.cell(0,0,2),last=f.cell(7,3);assert(a.width>0&&a.x+a.width<b.x&&c.x==a.x&&c.x+c.width==b.x+b.width&&last.x+last.width==10+f.bounds.width);assert(f.cell(0,3,2).width==0&&f.cell(-1,0).width==0);}
    assert(scale(20,96)==20);assert(scale(20,144)==30);assert(scale(20,192)==40);
    assert(scale(1,144)==2);assert(scale(-1,144)==-2);assert(scale(20,0)==20);
    assert(scale(INT_MAX,192)==INT_MAX);assert(scale(INT_MIN,192)==INT_MIN);
    assert(visual_state({})==VisualState::Normal);
    assert(visual_state({true,false,false,true})==VisualState::Selected);
    assert(visual_state({true,true,false,false})==VisualState::Pressed);
    assert(visual_state({true,true,true,true})==VisualState::Disabled);
    assert(slider_offset(50,0,100,200)==100);assert(slider_offset(-5,0,100,200)==0);
    assert(slider_offset(150,0,100,200)==200);assert(slider_offset(5,10,10,200)==0);
    assert(slider_offset(0,INT_MIN,INT_MAX,INT_MAX)==1073741824);
}
