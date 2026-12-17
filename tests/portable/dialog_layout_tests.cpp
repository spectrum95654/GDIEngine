#include "GDIDialogLayout.hpp"
#include <cassert>
using namespace gdi_engine;
int main(){
 for(unsigned dpi:{96u,120u,144u,168u,192u,240u,288u}){
  auto a=dialog_layout(dpi,scale(800,dpi),scale(600,dpi),scale(70,dpi),true);
  assert(a.width==scale(440,dpi));assert(a.message.y==scale(header_height,dpi)+scale(16,dpi));assert(a.message.height==scale(70,dpi));assert(a.scroll.width==0);assert(a.cancel.width>0&&a.cancel.x+a.cancel.width<a.accept.x);assert(a.accept.y+a.accept.height<=a.height);
  auto wide=dialog_layout(dpi,scale(800,dpi),scale(600,dpi),scale(70,dpi),true,scale(180,dpi),scale(130,dpi));
  assert(wide.accept.width==scale(180,dpi)&&wide.cancel.width==scale(130,dpi));
  auto narrow=dialog_layout(dpi,scale(190,dpi),scale(400,dpi),scale(70,dpi),true,scale(180,dpi),scale(130,dpi));
  assert(narrow.cancel.x>=0&&narrow.cancel.x+narrow.cancel.width<=narrow.accept.x&&narrow.accept.x+narrow.accept.width<=narrow.width);
  auto b=dialog_layout(dpi,scale(400,dpi),scale(300,dpi),scale(5000,dpi),false);
  assert(b.width==scale(400,dpi)&&b.height<=scale(300,dpi));assert(b.scroll.width==scale(14,dpi));assert(b.message.x+b.message.width==b.scroll.x);assert(b.cancel.width==0);assert(b.message.y+b.message.height<b.accept.y);
 }
 auto c=dialog_layout(96,0,0,100,true);assert(c.width==0&&c.height==0&&c.viewport==0);
}
