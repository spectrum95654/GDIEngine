#include "LedoGDIListModel.hpp"
#include <cassert>
#include <climits>
using namespace ledo_gdi;
int main(){ListMetrics m;assert(m.size()==0&&m.total()==0);assert(m.visible(0,100).end==0);assert(m.rebuild(nullptr,0));
 ListRowExtent rows[]={{54,0},{60,100},{80,0},{54,0}};assert(m.rebuild(rows,4));assert(m.total()==348);assert(m.top(2)==214);assert(m.height(1)==160);assert(m.hit(53)==0&&m.hit(54)==1&&m.hit(213)==1&&m.hit(214)==2&&m.hit(348)==4);assert(m.hit(-1)==4);
 auto v=m.visible(54,160);assert(v.first==1&&v.end==2);v=m.visible(53,162);assert(v.first==0&&v.end==3);assert(m.clamp_scroll(1000,100)==248);assert(m.reveal(1,200,100)==54);assert(m.reveal(2,0,100)==194);assert(m.reveal(2,200,100)==200);
 auto thumb=m.thumb(248,100,24);assert(thumb.height==28&&thumb.top==72);assert(m.scroll_from_thumb(72,100,24)==248);assert(m.thumb(0,400,24).height==0);assert(m.scroll_from_thumb(8,100,100)==0);
 ListRowExtent bad[]={{0,0}};assert(!m.rebuild(bad,1));assert(m.total()==348);ListRowExtent huge[]={{INT_MAX,1}};assert(!m.rebuild(huge,1));assert(m.total()==348);
 ListSelection s;s.reset(4);assert(s.mark()==SelectionMark::None&&s.expanded()==4);s.toggle(1);assert(s.checked(1)&&s.selected()==1&&s.mark()==SelectionMark::Partial);s.toggle_all();assert(s.mark()==SelectionMark::All&&s.selected()==4);s.toggle_all();assert(s.mark()==SelectionMark::None);assert(!s.toggle(4));assert(s.toggle_expanded(2)&&s.expanded()==2);assert(s.toggle_expanded(2)&&s.expanded()==4);s.reset(0);s.toggle_all();assert(s.mark()==SelectionMark::None);
}
