#include "LedoGDIGridModel.hpp"
#include <cassert>
#include <climits>
using namespace ledo_gdi;
int main(){
 auto g=grid_viewport(300,200,280,10,30,20,14);assert(g.vertical&&!g.horizontal&&g.width==286&&g.rows==8);
 g=grid_viewport(300,200,300,1000000,30,20,14);assert(g.vertical&&g.horizontal&&g.width==286&&g.body==156&&g.rows==7);
 assert(grid_row_at(g,29,100,1000000)==-1);assert(grid_row_at(g,30,100,1000000)==100);assert(grid_row_at(g,185,100,1000000)==107);
 assert(grid_row_at(g,186,100,1000000)==-1);assert(grid_row_at(g,185,INT_MAX-1,INT_MAX)==-1);
 assert(grid_visible_end(100,1000000,156,20)==108);assert(grid_visible_end(INT_MAX-1,INT_MAX,INT_MAX,1)==INT_MAX);
 assert(grid_visible_first(100,107,1000000,7)==101);assert(grid_visible_first(100,99,1000000,7)==99);assert(grid_visible_first(INT_MAX,INT_MAX-1,INT_MAX,10)==INT_MAX-10);
 int widths[]={80,120,90};assert(grid_column_at(widths,3,0,80)==1);assert(grid_column_at(widths,3,119,80)==1);assert(grid_column_at(widths,3,120,80)==2);assert(grid_column_at(widths,3,210,80)==-1);
 assert(split_extent(1000,10,200,300,500)==495);assert(split_extent(100,10,80,80,500)==45);assert(split_extent(100,10,20,30,0)==20);
 for(int w=0;w<100;++w)for(int h=0;h<100;++h){auto z=grid_viewport(w,h,150,99,24,20,14);assert(z.width>=0&&z.body>=0&&z.rows>=0&&z.header+z.body<=h);}
}
