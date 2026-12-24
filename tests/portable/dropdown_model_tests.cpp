#include "GDIDropdownModel.hpp"
#include <cassert>
using namespace gdi_engine;
static_assert(dropdown_row_height==20 && popup_menu_row_height==20 && dropdown_anchor_height==27);
static_assert(standard_visual_metrics.text_size==12 && font_regular_weight==400 && font_title==14 && font_credit==11 && font_value==22);
int main(){for(unsigned dpi:{96,120,144,168,192,240,288}){int row=scale(dropdown_row_height,dpi);auto a=dropdown_extent(3,row,row*8+2,0);assert(a.rows==3&&a.height==3*row+2&&!a.above);a=dropdown_extent(80,row,row*2+2,row*8+2);assert(a.rows==8&&a.above);a=dropdown_extent(80,row,row*3+2,row*2+2);assert(a.rows==3&&!a.above);assert(dropdown_extent(0,row,999,999).rows==0);assert(dropdown_extent(4,row,1,1).rows==0);}assert(dropdown_reveal(0,79,80,8)==72);assert(dropdown_reveal(72,0,80,8)==0);assert(dropdown_reveal(999,5,5,8)==0);assert(dropdown_reveal(3,5,10,4)==3);assert(dropdown_reveal(3,9,10,4)==6); auto popup=anchored_popup({0,0,800,600},{700,20,28,26},270,160,16);assert(!popup.above&&popup.bounds.y==46&&popup.bounds.x==530&&popup.arrow_x==184);
 popup=anchored_popup({-800,0,800,600},{-45,550,28,26},270,160,16);assert(popup.above&&popup.bounds.y==390&&popup.bounds.x==-270&&popup.arrow_x==239);
 popup=anchored_popup({0,0,100,90},{0,30,28,26},500,500,16);assert(popup.bounds.width==100&&popup.bounds.height==90&&popup.bounds.y==0);
 // Interactive overlays preserve right alignment and prefer the requested side.
 assert(popup_panel_bounds({0,0,800,600},{700,20,40,30},320,200,6).x==420);
 assert(popup_panel_bounds({0,0,800,600},{700,20,40,30},320,200,6).y==56);
 assert(popup_panel_bounds({0,0,800,600},{700,500,40,30},320,200,6).y==294);
 assert(popup_panel_bounds({0,0,800,600},{700,250,40,30},320,200,6,true,true).y==44);
 auto clipped=popup_panel_bounds({-800,-50,800,600},{-30,500,28,30},900,900,6);
 assert(clipped.x==-800&&clipped.y==-50&&clipped.width==800&&clipped.height==600);
 for(unsigned dpi:{96,120,144,168,192,240,288}){
  const int inset=popup_content_inset(dpi);assert(inset==scale(4,dpi)+std::max(1,scale(1,dpi)));int row=scale(dropdown_row_height,dpi);auto padded=padded_dropdown_extent(3,row,3*row+2*inset,0,inset);assert(padded.rows==3&&padded.height==3*row+2*inset&&!padded.above);assert(padded_dropdown_extent(3,row,3*row+2*inset-1,0,inset).rows==2);assert(padded_dropdown_extent(3,row,0,3*row+2*inset,inset).above);
  auto m=popup_row_metrics(dpi);assert(m.row==row);auto e=popup_menu_extent(3,m,1000,0);assert(e.rows==3&&e.height==3*m.row+2*m.inset);
  int width=scale(180,dpi);auto b=popup_row_box(width,1,m,false);assert(b.y==m.inset+m.row&&b.x==m.inset&&b.width==width-2*m.inset);
  assert(popup_hit_row(b.x,b.y,width,3,m,false)==1);assert(popup_hit_row(b.x,b.y+b.height-1,width,3,m,false)==1);
  assert(popup_hit_row(b.x,m.inset-1,width,3,m,false)==-1);assert(popup_hit_row(b.x,e.height-m.inset,width,3,m,false)==-1);
  auto sc=popup_row_box(width,0,m,true);assert(popup_hit_row(sc.x+sc.width,sc.y,width,3,m,true)==-1);
  auto plain=popup_row_content(b,m,false,false,false);assert(plain.text.x==b.x+m.padding&&plain.text.width==b.width-2*m.padding);
  auto full=popup_row_content(b,m,true,true,true);assert(full.check.y+full.check.height/2==b.y+b.height/2);assert(full.icon.y==full.check.y);assert(full.arrow.y+full.arrow.height/2==b.y+b.height/2);
  assert(full.check.x+full.check.width<=full.icon.x&&full.icon.x+full.icon.width<=full.text.x&&full.text.x+full.text.width<=full.arrow.x);
  assert(popup_row_content({0,0,5,m.row},m,true,true,true).text.width==0);
  Box work{-1000,0,3000,900},parent{50,50,width,e.height},active{50,50+m.inset+m.row,width,m.row};
  auto pos=popup_cascade_bounds(work,parent,active,width,e.height,m);assert(pos.x==parent.x+parent.width&&pos.y+m.inset==active.y);
  parent.x=work.x+work.width-width;active.x=parent.x;pos=popup_cascade_bounds(work,parent,active,width,e.height,m);assert(pos.x==parent.x-width);
  active.y=work.y+work.height-1;pos=popup_cascade_bounds(work,parent,active,width,e.height,m);assert(pos.y+pos.height==work.y+work.height);
 }
}
