#include "LedoGDIAction.hpp"
#include <cassert>
using namespace ledo_gdi;
int main(){
 assert(action_available(Action::Accept)&&action_available(Action::Cancel));
 auto h=CreateWindowExW(0,L"STATIC",L"Test",WS_POPUP,0,0,300,160,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(h);
 auto button=CreateWindowExW(0,L"BUTTON",L"Aceptar",WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,0,0,100,32,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDOK)),GetModuleHandleW(nullptr),nullptr);assert(button&&track_action_hover(button)&&track_action_hover(button));
 auto dpi=GetDpiForWindow(button);if(!dpi)dpi=96;
 auto target=GetDC(h);assert(target);DibSurface dib;assert(dib.ensure(target,scale(200,dpi)));ReleaseDC(h,target);
 GdiOwner<HFONT> font(create_font(dpi,action_font_size,L"Segoe UI"));assert(font);
 auto width=measure_action_button(dib.dc(),font.get(),L"Aceptar",dpi);assert(width>=scale(action_min_width,dpi));
 DRAWITEMSTRUCT d{};d.hwndItem=button;d.hDC=dib.dc();d.rcItem={0,0,width,scale(action_height,dpi)};
 // Compare known interior background away from glyph, caption and border.
 const int x=scale(7,dpi),y=scale(16,dpi);
 for(bool dark:{false,true}){
  auto theme=window_theme(dark);d.itemState=0;paint_action_button(d,theme,font.get(),Action::Accept);
  const auto normal=GetPixel(dib.dc(),x,y);assert(normal!=CLR_INVALID);
  d.itemState=ODS_SELECTED;paint_action_button(d,theme,font.get(),Action::Accept);assert(GetPixel(dib.dc(),x,y)!=normal);
  d.itemState=ODS_DISABLED;paint_action_button(d,theme,font.get(),Action::Accept);assert(GetPixel(dib.dc(),x,y)!=normal);
  d.itemState=0;SetWindowTextW(button,L"Cancelar");paint_action_button(d,theme,font.get(),Action::Cancel);assert(GetPixel(dib.dc(),x,y)!=normal);
  SetWindowTextW(button,L"Aceptar");
 }
 DestroyWindow(h);
}
