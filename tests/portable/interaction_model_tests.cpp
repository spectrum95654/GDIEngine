#include "GDIInteractionModel.hpp"
#include <cassert>
#include <climits>
using namespace gdi_engine;
int main(){
 assert(stepped_value(INT_MAX,INT_MIN,INT_MAX,10,1)==INT_MAX);
 assert(stepped_value(INT_MIN,INT_MIN,INT_MAX,10,-1)==INT_MIN);
 assert(stepped_value(-3,-10,10,2,1)==-1);
 assert(stepped_value(9,0,10,5,1)==10);
 assert(stepped_value(0,0,10,5,-1)==0);
 assert(stepped_value(100,0,10,2,-1)==8);
 assert(stepped_value(3,10,0,1,1)==3);
 assert(stepped_value(3,0,10,0,1)==3);
 // Precision wheel: partial input, reversals, multi-detent and saturation.
 auto delta=wheel_step(0,30);assert(delta.steps==0&&delta.remainder==30);
 delta=wheel_step(delta.remainder,89);assert(delta.steps==0&&delta.remainder==119);
 delta=wheel_step(delta.remainder,1);assert(delta.steps==1&&delta.remainder==0);
 delta=wheel_step(-90,-50);assert(delta.steps==-1&&delta.remainder==-20);
 delta=wheel_step(delta.remainder,20);assert(delta.steps==0&&delta.remainder==0);
 delta=wheel_step(60,-60);assert(delta.steps==0&&delta.remainder==0);
 delta=wheel_step(20,350);assert(delta.steps==3&&delta.remainder==10);
 delta=wheel_step(0,INT_MIN);assert(delta.remainder>-120&&delta.remainder<=0);
 assert(slider_steps(50,0,100,1,1)==51);
 assert(slider_steps(50,0,100,5,-2)==40);
 assert(slider_steps(98,0,100,5,2)==100);
 assert(slider_steps(2,0,100,5,-2)==0);
 assert(slider_steps(INT_MAX,INT_MIN,INT_MAX,INT_MAX,INT_MAX)==INT_MAX);
 assert(slider_steps(INT_MIN,INT_MIN,INT_MAX,INT_MAX,INT_MIN)==INT_MIN);
 assert(slider_steps(0,INT_MIN,INT_MAX,INT_MAX,-2)==INT_MIN);
 auto valid=[](int i){return i==1||i==4;};
 assert(menu_step(5,-1,1,valid)==1);
 assert(menu_step(5,-1,-1,valid)==4);
 assert(menu_step(5,4,1,valid)==1);
 assert(menu_step(5,1,-1,valid)==4);
 assert(menu_step(5,2,1,[](int){return false;})==-1);
 assert(menu_step(0,-1,1,valid)==-1);
 assert(menu_visible_row(4,3,2)==1);
 assert(menu_visible_row(2,3,2)==-1);
 assert(menu_visible_row(5,3,2)==-1);
    bool sections[]={true,false,false};
    assert(set_section_expanded(sections,3,1,true));assert(sections[0]&&sections[1]);
    assert(set_section_expanded(sections,3,2,true,true));assert(!sections[0]&&!sections[1]&&sections[2]);
    assert(set_section_expanded(sections,3,2,false,true));assert(!sections[2]);
    assert(!set_section_expanded(sections,3,3,true));
}
