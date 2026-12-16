#include "LedoGDIProgressModel.hpp"
#include <cassert>
#include <climits>
#include <cwchar>
using namespace ledo_gdi;
int main(){
 ProgressModel m;assert(m.percent()==0);assert(m.set_range(-10,10));assert(m.percent()==50);
 assert(m.set_value(30)==0&&m.value==10&&m.percent()==100);assert(m.advance(INT_MAX)==10&&m.value==10);
 assert(m.advance(INT_MIN)==10&&m.value==-10&&m.percent()==0);assert(!m.set_range(4,4)&&m.low==-10&&m.high==10);
 assert(m.set_range(INT_MIN,INT_MAX));m.set_value(0);assert(m.percent()==50);m.set_value(INT_MIN);assert(m.percent()==0);m.set_value(INT_MAX);assert(m.percent()==100);
 assert(!m.animates(true,true));m.options.mode=ProgressMode::Indeterminate;assert(m.animates(true,true)&&!m.animates(false,true)&&!m.animates(true,false));
 for(auto status:{ProgressStatus::Success,ProgressStatus::Error,ProgressStatus::Paused,ProgressStatus::Warning}){m.options.status=status;assert(!m.animates(true,true));}
 ProgressOptions options;assert(!options.show_label());options.percentage=true;assert(options.show_label());options.label=ProgressLabel::Hidden;assert(!options.show_label());options.label=ProgressLabel::Outside;assert(options.show_label());options.segments=0;assert(options.segment_count()==1);options.segments=100;assert(options.segment_count()==64);
 for(int w:{0,1,2,9,100,4096,INT_MAX})for(unsigned p=0;p<1000;++p){auto s=progress_span(w,p);assert(s.start>=0&&s.end>=s.start&&s.end<=w);if(!p)assert(s.end==0);}
 assert(progress_semicircle_phase(0)==0&&progress_semicircle_phase(500)==750&&progress_semicircle_phase(1000)==0);
 for(unsigned p=0;p<1000;++p){assert(progress_semicircle_phase(p)<=750);assert(progress_semicircle_phase(p)==progress_semicircle_phase(1000-p));}
 for(int i=0;i<=100;++i){auto s=progress_percent_text(i);wchar_t expected[5]{};std::swprintf(expected,5,L"%d%%",i);assert(std::wcscmp(s.data(),expected)==0);}
}
