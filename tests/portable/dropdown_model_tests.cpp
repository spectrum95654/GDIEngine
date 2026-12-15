#include "LedoGDIDropdownModel.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){for(unsigned dpi:{96,120,144,168,192,240,288}){int row=scale(26,dpi);auto a=dropdown_extent(3,row,row*8+2,0);assert(a.rows==3&&a.height==3*row+2&&!a.above);a=dropdown_extent(80,row,row*2+2,row*8+2);assert(a.rows==8&&a.above);a=dropdown_extent(80,row,row*3+2,row*2+2);assert(a.rows==3&&!a.above);assert(dropdown_extent(0,row,999,999).rows==0);assert(dropdown_extent(4,row,1,1).rows==0);}assert(dropdown_reveal(0,79,80,8)==72);assert(dropdown_reveal(72,0,80,8)==0);assert(dropdown_reveal(999,5,5,8)==0);assert(dropdown_reveal(3,5,10,4)==3);assert(dropdown_reveal(3,9,10,4)==6);}
