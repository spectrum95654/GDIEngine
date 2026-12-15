#include "LedoGDIColorPicker.hpp"
#include <cassert>
using namespace ledo_gdi;
namespace { struct Result{bool accepted=false;color_model::LedColor color{};};void accepted(void* p,color_model::LedColor c){auto& r=*static_cast<Result*>(p);r.accepted=true;r.color=c;} }
int main(){auto owner=CreateWindowW(L"STATIC",L"Test",WS_OVERLAPPEDWINDOW,40,40,420,420,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(owner);ColorPickerPanel picker;Result r;assert(picker.open(owner,{17,34,51},accepted,&r,ColorPickerDock::Left,false));auto h=picker.hwnd();assert(h&&IsWindow(h));SendMessageW(h,WM_COMMAND,MAKEWPARAM(IDOK,BN_CLICKED),0);assert(!picker.hwnd()&&r.accepted&&r.color.r==17&&r.color.g==34&&r.color.b==51);r.accepted=false;assert(picker.open(owner,{0,0,0},accepted,&r,ColorPickerDock::Right,true));picker.reposition();h=picker.hwnd();SendMessageW(h,WM_CLOSE,0,0);assert(!picker.hwnd()&&!r.accepted);picker.close();DestroyWindow(owner);}
