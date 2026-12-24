#include "GDILayout.hpp"
#include "GDIFormLayout.hpp"
#include <cassert>
#include <climits>
using namespace gdi_engine;
int main(){
    static_assert(switch_width==40 && switch_height==20);
    assert((toggle_track_box({0,0,48,30},96)==Box{4,5,40,20}));
    assert((toggle_track_box({10,20,60,40},144)==Box{10,25,60,30}));
    assert((toggle_track_box({0,0,30,28},96)==Box{0,6,30,15}));
    assert(toggle_track_box({0,0,5,20},96)==Box{});
    for(unsigned d:{96u,120u,144u,192u}){auto b=toggle_track_box({0,0,scale(58,d),scale(34,d)},d);assert(b.width==scale(switch_width,d)&&b.height==scale(switch_height,d));}

    for(unsigned d:{96u,120u,144u,192u}){FormMatrixLayout f{{10,20,scale(586,d),scale(264,d)},d};auto a=f.cell(0,0),b=f.cell(0,1),c=f.cell(0,0,2),last=f.cell(7,3);assert(a.width>0&&a.x+a.width<b.x&&c.x==a.x&&c.x+c.width==b.x+b.width&&last.x+last.width==10+f.bounds.width);assert(f.cell(0,3,2).width==0&&f.cell(-1,0).width==0);}
    assert(scale(20,96)==20);assert(scale(20,144)==30);assert(scale(20,192)==40);
    assert(scale(1,144)==2);assert(scale(-1,144)==-2);assert(scale(20,0)==20);
    assert(scale(INT_MAX,192)==INT_MAX);assert(scale(INT_MIN,192)==INT_MIN);
    assert(visual_state({})==VisualState::Normal);
    assert(visual_state({true,false,false,true})==VisualState::Selected);
    assert(visual_state({true,true,false,false})==VisualState::Pressed);
    assert(visual_state({true,true,true,true})==VisualState::Disabled);
    for(unsigned dpi:{96u,120u,144u,192u}){
        const int w=scale(200,dpi),h=scale(30,dpi);
        const auto t=slider_track(w,h,0,w,h/2,dpi);
        assert(t.radius==scale(9,dpi)&&t.left-t.radius>=1&&t.right+t.radius<w);
        assert(t.y-t.radius>=1&&t.y+t.radius<h);
        assert(slider_value_at(0,0,100,t.right-t.left)==0);
        assert(slider_value_at(t.right-t.left,0,100,t.right-t.left)==100);
        const auto safe=slider_track(w,h,t.left+2,t.right-2,h/2,dpi);
        assert(safe.left==t.left+2&&safe.right==t.right-2);
        const auto tiny=slider_track(12,12,0,12,0,dpi);
        assert(tiny.radius>0&&tiny.left>=tiny.radius&&tiny.right+tiny.radius<12&&tiny.y>=tiny.radius);
    }
    assert(slider_track(3,3,0,3,1,96).radius==0);
    assert(slider_offset(50,0,100,200)==100);assert(slider_offset(-5,0,100,200)==0);
    assert(slider_offset(150,0,100,200)==200);assert(slider_offset(5,10,10,200)==0);
    assert(slider_offset(0,INT_MIN,INT_MAX,INT_MAX)==1073741824);
    assert(slider_value_at(0,INT_MIN,INT_MAX,INT_MAX)==INT_MIN);
    assert(slider_value_at(INT_MAX,INT_MIN,INT_MAX,INT_MAX)==INT_MAX);
    assert(slider_value_at(1,0,10,3)==3&&slider_value_at(2,0,10,3)==7);
    assert(slider_value_at(-1,0,100,100)==0&&slider_value_at(101,0,100,100)==100);
    for(int value=-100;value<=100;++value)assert(slider_value_at(slider_offset(value,-100,100,400),-100,100,400)==value);
    for(unsigned d:{96u,120u,144u,192u}){
        GridLayout g{{10,20,scale(301,d),scale(201,d)},d,3,2,3,5,{2,4,6,8}};
        const auto a=g.cell(0,0),b=g.cell(1,0),last=g.cell(2,1),all=g.cell(0,0,3,2);
        assert(all==inset_layout(g.bounds,g.margins,d));
        assert(b.x==a.x+a.width+scale(3,d));
        assert(last.x+last.width==all.x+all.width&&last.y+last.height==all.y+all.height);
        assert(g.cell(2,1,2,1)==Box{});
    }
    GridLayout tiny{{0,0,2,1},96,3,2,99,99,{}};
    assert(tiny.cell(2,1).x==2);
    assert((anchored_layout({10,5,70,20},{0,0,100,100},{0,0,200,150},AnchorLeft|AnchorRight|AnchorTop)==Box{10,5,170,20}));
    assert((anchored_layout({70,70,20,20},{0,0,100,100},{0,0,200,150},AnchorRight|AnchorBottom)==Box{170,120,20,20}));
    assert((anchored_layout({40,40,20,20},{0,0,100,100},{0,0,200,150},0)==Box{90,65,20,20}));
    assert((anchored_layout({10,5,70,20},{0,0,100,100},{0,0,5,5},AnchorLeft|AnchorRight|AnchorTop)==Box{5,5,0,0}));
}
