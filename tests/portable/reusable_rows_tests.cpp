#include "GDILayout.hpp"
#include "GDIListModel.hpp"
#include <cassert>
#include <string>
using namespace gdi_engine;
int main(){
 auto a=slider_row_layout({10,20,340,56},96);
 assert(a.valid&&(a.icon==Box{12,23,16,16})&&(a.label==Box{34,20,301,22}));
 assert((a.action==Box{10,42,30,28})&&(a.slider==Box{46,42,235,26})&&(a.value==Box{281,42,54,26}));
 for(unsigned dpi:{96u,120u,144u,192u,288u}){
  auto b=slider_row_layout({0,0,scale(340,dpi),scale(56,dpi)},dpi);assert(b.valid);
  assert(b.icon.width==scale(16,dpi)&&b.action.width==scale(30,dpi));assert(b.slider.x+b.slider.width==b.value.x);
  assert(b.value.x+b.value.width<=scale(340,dpi));assert(b.slider.y+b.slider.height<=scale(56,dpi));
 }
 auto b=slider_row_layout({0,0,340,56},96,false,false);assert(b.valid&&b.slider.x==0&&b.label.x==0&&!b.action.width&&!b.icon.width);
 assert(!slider_row_layout({0,0,50,56},96).valid);assert(!slider_row_layout({0,0,340,10},96).valid);
 assert(!slider_row_layout({INT32_MAX,0,10,56},96).valid);assert(!slider_row_layout({0,0,340,56},100000).valid);
 SliderRowMetrics m{};m.action_width=0;assert(!slider_row_layout({0,0,340,56},96,true,true,m).valid);
 std::vector<std::wstring> old{L"a",L"b",L"c",L"d"},next{L"d",L"c",L"e",L"a"};ListReconciliation out;
 assert(reconcile_list_rows(old,next,out,1,3));
 assert((out.incoming==std::vector<std::size_t>{3,1,0,2}));
 assert((out.previous==std::vector<std::size_t>{0,2,3,no_list_row}));
 assert((out.old_to_display==std::vector<std::size_t>{0,no_list_row,1,2}));assert(out.anchor==1&&out.focus==2);
 auto before=out.incoming;assert(!reconcile_list_rows(old,std::vector<std::wstring>{L"d",L"d"},out)&&out.incoming==before);
 assert(!reconcile_list_rows(std::vector<std::wstring>{L"a",L"a"},next,out)&&out.incoming==before);
 assert(reconcile_list_rows(old,std::vector<std::wstring>{L"a"},out,3,3)&&out.anchor==0&&out.focus==no_list_row);
 assert(reconcile_list_rows(old,std::vector<std::wstring>{},out,0,0)&&out.incoming.empty()&&out.anchor==no_list_row&&out.focus==no_list_row);
 assert(reconcile_list_rows(std::vector<int>{},std::vector<int>{4,1,7},out)&&out.anchor==0&&out.previous[1]==no_list_row);
 assert(reconcile_list_rows(next,next,out,2,1)&&out.anchor==2&&out.focus==1);for(std::size_t i=0;i<next.size();++i)assert(out.incoming[i]==i&&out.previous[i]==i);
}
