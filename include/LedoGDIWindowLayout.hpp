#pragma once
#include "LedoGDILayout.hpp"
#include <array>
namespace ledo_gdi {
inline constexpr int header_height=44,header_icon_size=32,header_button_width=34,
 header_button_height=32,header_button_radius=8,header_gap=4,header_margin=6;
inline constexpr std::size_t header_max_buttons=12;
struct HeaderLayout {
 Box icon{},title{},credits{};
 std::array<Box,header_max_buttons> buttons{};
 int height=0;
};
// Physical width, optional logical button widths in visual order, rightmost action
// has priority. If the host is too narrow, omit actions from the left, never overlap.
// At extreme widths omit icon/text before the rightmost action; host can enforce a minimum width.
inline HeaderLayout header_layout(int width,unsigned dpi,const int* widths,std::size_t count,bool has_icon=true) noexcept {
 HeaderLayout r{};dpi=std::clamp(dpi?dpi:96u,48u,768u);
 auto px=[dpi](int n){return scale(n,dpi);};
 r.height=px(header_height);width=std::max(0,width);
 if(count>header_max_buttons||(!widths&&count))return r;
 const int margin=px(header_margin),gap=px(header_gap),bh=px(header_button_height),is=px(header_icon_size);
 const int y=(r.height-bh)/2;
 const int wanted=px(has_icon?186:148); // minimum readable title region, including icon and gaps
 int right=std::max(0,width-margin);
 for(std::size_t k=count;k>0;--k){
  const auto i=k-1;const int bw=px(std::clamp(widths[i],header_button_width,240));
  const int reserve=(i==count-1)?margin:std::min(wanted,right);
  if(right-bw<reserve)break;
  r.buttons[i]={right-bw,y,bw,bh};right=std::max(0,right-bw-gap);
 }
 int left=margin;
 if(has_icon&&right-left>=is+px(20)){r.icon={left,(r.height-is)/2,is,is};left+=is+px(8);}
 const int tw=std::max(0,right-left-gap), title_h=px(16),credits_h=px(14);
 const int ty=(r.height-title_h-credits_h)/2;
 r.title={left,ty,tw,title_h};r.credits={left,ty+title_h,tw,credits_h};
 return r;
}
// Logical resize hit zones leave the six-pixel header margin available.
enum class FrameHit { Client,Left,Right,Top,Bottom,TopLeft,TopRight,BottomLeft,BottomRight };
constexpr FrameHit frame_hit(int x,int y,int w,int h,int edge) noexcept {
 if(w<=0||h<=0||edge<=0||x<0||y<0||x>=w||y>=h)return FrameHit::Client;
 const bool l=x<edge,r=x>=w-edge,t=y<edge,b=y>=h-edge;
 if(t)return l?FrameHit::TopLeft:r?FrameHit::TopRight:FrameHit::Top;
 if(b)return l?FrameHit::BottomLeft:r?FrameHit::BottomRight:FrameHit::Bottom;
 return l?FrameHit::Left:r?FrameHit::Right:FrameHit::Client;
}
}
