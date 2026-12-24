#include "GDIAction.hpp"
#include "GDIPredator.hpp"
#include <cassert>
using namespace gdi_engine;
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
 // Native trailing glyph changes without replacing the HWND or the leading glyph.
 {auto theme=window_theme(false);ActionPresentation p;p.painter=predator_action_icon<PredatorGlyph::ActionBattery>;p.trailing_painter=predator_action_icon<PredatorGlyph::ExtraChevronDown>;
  paint_action_button(d,theme,font.get(),p);auto g=action_trailing_layout({0,0,width,scale(action_height,dpi)},dpi);const auto b=g.indicator;
  COLORREF before[4096]{};assert(b.width*b.height<=4096);for(int y=0;y<b.height;++y)for(int x=0;x<b.width;++x)before[y*b.width+x]=GetPixel(dib.dc(),b.x+x,b.y+y);
  p.trailing_painter=predator_action_icon<PredatorGlyph::ExtraChevronUp>;paint_action_button(d,theme,font.get(),p);bool changed=false;for(int y=0;y<b.height;++y)for(int x=0;x<b.width;++x)changed|=before[y*b.width+x]!=GetPixel(dib.dc(),b.x+x,b.y+y);assert(changed);
 }
 // Focus thickness is measured at the middle of the top edge, away from corners.
 {auto t=window_theme(false);RECT r{0,0,100,32};paint_focus_frame(dib.dc(),r,96,6,t,t.surface,t.border,false);assert(GetPixel(dib.dc(),50,0)==t.border&&GetPixel(dib.dc(),50,1)==t.surface);paint_focus_frame(dib.dc(),r,96,6,t,t.surface,t.border,true);assert(GetPixel(dib.dc(),50,0)==t.accent&&GetPixel(dib.dc(),50,1)==t.accent&&GetPixel(dib.dc(),50,2)==t.surface);}
 // Exact RGB face across interaction states; all styles share the universal renderer.
 {auto t=window_theme(false);RECT r{0,0,100,30};ActionLayout layout;layout.radius=6;const COLORREF color=RGB(255,128,0);
  for(auto style:{ColorButtonStyle::Full,ColorButtonStyle::Sample,ColorButtonStyle::BottomStripe,ColorButtonStyle::SideStripe})for(bool selected:{false,true})for(bool hot:{false,true}){
   paint_colored_button(dib.dc(),r,96,t,font.get(),L"Zona",layout,color,style,{false,hot,false,false,selected});
   auto g=color_button_geometry(100,30,4,2,30,6,style);const auto pt=g.sample;
   if(style==ColorButtonStyle::Full)assert(GetPixel(dib.dc(),8,15)==color);else assert(GetPixel(dib.dc(),pt.x+pt.w/2,pt.y+pt.h/2)==color);
  }
 }
 // Regression: owner-drawn host controls must also have unique IDs.
 auto host_card=CreateWindowW(L"BUTTON",L"Hardware",WS_CHILD|BS_OWNERDRAW,0,0,1,1,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(171)),GetModuleHandleW(nullptr),nullptr);assert(host_card);
 assert(!create_action_button(h,171,L"Duplicado"));auto reset=create_action_button(h,170,L"Restaurar");assert(reset&&GetDlgItem(h,171)==host_card&&GetDlgItem(h,170)==reset);DestroyWindow(reset);DestroyWindow(host_card);
 // The parent needs no draw handler to use the common factory.
 auto plain=create_action_button(h,100,L"Prueba");auto custom=create_action_button(h,101,L"Buscar",{Action::Accept,ActionRole::Secondary,true,true,Glyph::Search});assert(plain&&custom);assert((GetWindowLongPtrW(plain,GWL_STYLE)&BS_TYPEMASK)==BS_OWNERDRAW);assert(!create_action_button(h,100,L"Duplicado"));
 d.CtlType=ODT_BUTTON;d.hwndItem=plain;d.CtlID=100;d.itemState=0;assert(SendMessageW(h,WM_DRAWITEM,100,reinterpret_cast<LPARAM>(&d))==TRUE);d.hwndItem=custom;d.CtlID=101;assert(SendMessageW(h,WM_DRAWITEM,101,reinterpret_cast<LPARAM>(&d))==TRUE);ActionPresentation revised;revised.custom_glyph=Glyph::Search;revised.layout.position=ActionIconPosition::Top;revised.layout.icon_size=20;assert(set_action_presentation(custom,revised));assert(SendMessageW(h,WM_DRAWITEM,101,reinterpret_cast<LPARAM>(&d))==TRUE);// Six variants at logical sizes, real GDI paint path and shared scheduler lifecycle.
 for(int shape=0;shape<6;++shape)for(int n:{12,16,20,24,32,40,48}){
  LoadingStyle style;style.shape=static_cast<LoadingShape>(shape);RECT box{0,0,n,n};
  paint_loading_indicator(dib.dc(),box,96,RGB(0,120,215),RGB(255,255,255),RGB(210,210,210),style,250);
 }
 ShowWindow(h,SW_SHOWNOACTIVATE);place(plain,0,0,100,32);place(custom,100,0,100,32);
 assert(set_loading_animation(plain,true,{4,4,20,20}));assert(set_loading_animation(custom,true,{4,4,20,20}));assert(loading_animation_active());
 assert(set_loading_animation(plain,false));assert(loading_animation_active());
 DestroyWindow(custom);assert(!loading_animation_active());DestroyWindow(plain);
 DestroyWindow(h);
}
