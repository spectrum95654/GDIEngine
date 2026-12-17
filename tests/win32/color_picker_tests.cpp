#include "GDIColorPicker.hpp"
#include "GDIColorPalette.hpp"
#include "GDIColorPickerIds.h"
#include <cassert>
using namespace gdi_engine;
namespace { struct Result{bool accepted=false;color_model::LedColor color{};};void accepted(void* p,color_model::LedColor c){auto& r=*static_cast<Result*>(p);r.accepted=true;r.color=c;} }
int main(){auto owner=CreateWindowW(L"STATIC",L"Test",WS_OVERLAPPEDWINDOW,40,40,420,420,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(owner);ColorPickerPanel picker;Result r;assert(picker.open(owner,{17,34,51},accepted,&r,ColorPickerDock::Left,false));auto h=picker.hwnd();assert(h&&IsWindow(h));auto palette=GetDlgItem(h,GDI_ENGINE_IDC_PICK_PALETTE);assert(palette&&palette_color(palette)==CLR_INVALID);assert(set_palette_color(palette,RGB(255,0,0)));assert(palette_color(palette)==RGB(255,0,0));assert(set_palette_color(palette,RGB(17,34,51)));assert(palette_color(palette)==CLR_INVALID);
 RECT spectrum_box{},palette_box{},button_box{};GetWindowRect(GetDlgItem(h,GDI_ENGINE_IDC_PICK_SPECTRUM),&spectrum_box);GetWindowRect(palette,&palette_box);GetWindowRect(GetDlgItem(h,IDOK),&button_box);
 const auto dpi=window_dpi(h);assert(spectrum_box.bottom-spectrum_box.top>=scale(150,dpi)&&spectrum_box.bottom-spectrum_box.top<=scale(190,dpi));
 assert(palette_box.bottom-palette_box.top==2*scale(24,dpi)+scale(4,dpi));assert(button_box.top-palette_box.bottom==scale(12,dpi));
 SetDlgItemTextW(h,GDI_ENGINE_IDC_PICK_HEX,L"X");assert(!IsWindowEnabled(GetDlgItem(h,IDOK)));assert(picker.update_color({17,34,51})&&IsWindowEnabled(GetDlgItem(h,IDOK)));
 RECT before{},after{};assert(GetWindowRect(h,&before));assert(picker.update_color({255,0,0}));assert(picker.hwnd()==h&&GetWindowRect(h,&after)&&EqualRect(&before,&after)&&GetDlgItem(h,GDI_ENGINE_IDC_PICK_PALETTE)==palette);
 wchar_t hex[10]{};GetDlgItemTextW(h,GDI_ENGINE_IDC_PICK_HEX,hex,10);assert(lstrcmpW(hex,L"FF0000")==0&&palette_color(palette)==RGB(255,0,0)&&!r.accepted);
 assert(picker.update_color({17,34,51})&&picker.hwnd()==h);GetDlgItemTextW(h,GDI_ENGINE_IDC_PICK_HEX,hex,10);assert(lstrcmpW(hex,L"112233")==0&&palette_color(palette)==CLR_INVALID);
 SendMessageW(h,WM_COMMAND,MAKEWPARAM(IDOK,BN_CLICKED),0);assert(!picker.hwnd()&&r.accepted&&r.color.r==17&&r.color.g==34&&r.color.b==51);assert(!picker.update_color({0,0,0}));r.accepted=false;assert(picker.open(owner,{0,0,0},accepted,&r,ColorPickerDock::Right,true));picker.reposition();h=picker.hwnd();SendMessageW(h,WM_CLOSE,0,0);assert(!picker.hwnd()&&!r.accepted);picker.close();DestroyWindow(owner);}
