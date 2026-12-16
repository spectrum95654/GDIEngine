#include "LedoGDIInteractionModel.hpp"
#include <cassert>
#include <climits>
using namespace ledo_gdi;
int main(){
 assert(stepped_value(INT_MAX,INT_MIN,INT_MAX,10,1)==INT_MAX);
 assert(stepped_value(INT_MIN,INT_MIN,INT_MAX,10,-1)==INT_MIN);
 assert(stepped_value(-3,-10,10,2,1)==-1);
 assert(stepped_value(9,0,10,5,1)==10);
 assert(stepped_value(0,0,10,5,-1)==0);
 assert(stepped_value(100,0,10,2,-1)==8);
 assert(stepped_value(3,10,0,1,1)==3);
 assert(stepped_value(3,0,10,0,1)==3);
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
