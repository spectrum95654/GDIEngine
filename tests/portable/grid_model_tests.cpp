#include "GDIGridModel.hpp"
#include <cassert>
#include "GDITsv.hpp"
#include <climits>
using namespace gdi_engine;
int main(){
 GridTsv t;assert(grid_parse_tsv(L"a\tb\r\nc\td\r\n",t)&&t.rows==2&&t.columns==2&&t.cells[3]==L"d");
 assert(grid_parse_tsv(L"\t",t)&&t.columns==2&&t.cells[0].empty()&&t.cells[1].empty());
 assert(grid_parse_tsv(L"\"a\tb\"\t\"c\"\"d\"",t)&&t.cells[0]==L"a\tb"&&t.cells[1]==L"c\"d");
 assert(!grid_parse_tsv(L"a\tb\nc",t)&&t.columns==2);
 assert(!grid_parse_tsv(L"\"abc",t));assert(!grid_parse_tsv(L"\"a\"x",t));assert(!grid_parse_tsv(std::wstring(512,L'x'),t));
 assert(grid_parse_tsv(L"a\t\r\nb\t",t)&&t.rows==2&&t.columns==2&&t.cells[3].empty());
 assert(grid_parse_tsv(L"\"\"",t)&&t.rows==1&&t.cells[0].empty());
 assert(!grid_parse_tsv(std::wstring(32,L'\t'),t));assert(!grid_parse_tsv(std::wstring(1024u*1024u+1,L'x'),t));
 std::wstring escaped;grid_append_tsv_cell(escaped,L"a\n\"b");assert(grid_parse_tsv(escaped,t)&&t.cells[0]==L"a\n\"b");

 auto g=grid_viewport(300,200,280,10,30,20,14);assert(g.vertical&&!g.horizontal&&g.width==286&&g.rows==8);
 g=grid_viewport(300,200,300,1000000,30,20,14);assert(g.vertical&&g.horizontal&&g.width==286&&g.body==156&&g.rows==7);
 assert(grid_row_at(g,29,100,1000000)==-1);assert(grid_row_at(g,30,100,1000000)==100);assert(grid_row_at(g,185,100,1000000)==107);
 assert(grid_row_at(g,186,100,1000000)==-1);assert(grid_row_at(g,185,INT_MAX-1,INT_MAX)==-1);
 assert(grid_visible_end(100,1000000,156,20)==108);assert(grid_visible_end(INT_MAX-1,INT_MAX,INT_MAX,1)==INT_MAX);
 assert(grid_visible_first(100,107,1000000,7)==101);assert(grid_visible_first(100,99,1000000,7)==99);assert(grid_visible_first(INT_MAX,INT_MAX-1,INT_MAX,10)==INT_MAX-10);
 int widths[]={80,120,90};assert(grid_column_at(widths,3,0,80)==1);assert(grid_column_at(widths,3,119,80)==1);assert(grid_column_at(widths,3,120,80)==2);assert(grid_column_at(widths,3,210,80)==-1);
 assert(grid_frozen_count(widths,3,2,180)==1);assert(grid_frozen_count(widths,3,2,230)==2);
 assert(grid_frozen_column_at(widths,3,79,100,1)==0);assert(grid_frozen_column_at(widths,3,80,100,1)==1);assert(grid_frozen_column_at(widths,3,100,100,1)==2);
 assert(grid_column_left(widths,3,0,100,1)==0&&grid_column_left(widths,3,1,100,1)==-20);
 assert(grid_frozen_reveal(widths,3,0,100,180,1)==100);assert(grid_frozen_reveal(widths,3,2,0,180,1)==110);
 auto range=grid_cell_range(5,3,2,1,10,4);assert(range.valid()&&range.contains(2,1)&&range.contains(5,3)&&!range.contains(6,3));assert(!grid_cell_range(0,0,10,0,10,4).valid());assert(!grid_cell_range(-1,0,0,0,10,4).valid());
 assert(grid_column_offset(widths,3,2,0,100)==190);assert(grid_column_offset(widths,3,0,190,100)==0);assert(grid_column_offset(widths,3,1,0,100)==80);
 assert(split_extent(1000,10,200,300,500)==495);assert(split_extent(100,10,80,80,500)==45);assert(split_extent(100,10,20,30,0)==20);
 for(int w=0;w<100;++w)for(int h=0;h<100;++h){auto z=grid_viewport(w,h,150,99,24,20,14);assert(z.width>=0&&z.body>=0&&z.rows>=0&&z.header+z.body<=h);}
}
