#include "LedoGDILayout.hpp"
#include <cassert>
#include <climits>
using namespace ledo_gdi;
int main(){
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
