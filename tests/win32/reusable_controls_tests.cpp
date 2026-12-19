#include "GDIComposite.hpp"
#include "GDINativeHost.hpp"
#include <cassert>
using namespace gdi_engine;
namespace {int text_changes=0;LRESULT CALLBACK count_text(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){if(m==WM_SETTEXT)++text_changes;return DefSubclassProc(h,m,w,l);}}
int main(){
 auto instance=GetModuleHandleW(nullptr);auto parent=CreateWindowW(L"STATIC",L"Test",WS_OVERLAPPEDWINDOW,0,0,500,400,nullptr,nullptr,instance,nullptr);assert(parent);
 auto label=CreateWindowW(L"STATIC",L"PCM",WS_CHILD|WS_VISIBLE|SS_CENTER,0,0,340,22,parent,nullptr,instance,nullptr);assert(label&&attach_painted_label(label,{true}));
 assert(SetWindowSubclass(label,count_text,1,0));assert(set_native_text(label,L"PCM")&&text_changes==0);assert(set_native_text(label,L"48 kHz")&&text_changes==1);assert(set_native_text(label,L"48 kHz")&&text_changes==1);
 assert(set_native_visible(label,false)&&set_native_visible(label,false));assert(!(GetWindowLongPtrW(label,GWL_STYLE)&WS_VISIBLE));assert(set_native_visible(label,true));
 ActionPresentation p;p.show_text=false;p.custom_glyph=Glyph::Volume;
 auto row=create_slider_row(parent,11,0,100,30,12,L"Silenciar",p);assert(row.slider&&row.action);
 assert(!create_slider_row(parent,11,0,100,0).slider);auto l=slider_row_layout({0,24,340,56},96);assert(layout_slider_row(parent,row,l));
 assert(sync_native_slider(row.slider,86)&&slider_value(row.slider)==86);assert(sync_native_slider(row.slider,12,false)&&slider_value(row.slider)==86&&!IsWindowEnabled(row.slider));assert(sync_native_slider(row.slider,12)&&slider_value(row.slider)==12&&IsWindowEnabled(row.slider));
 auto simple=create_slider_row(parent,13,0,100,0);assert(simple.slider&&!simple.action);assert(layout_slider_row(parent,simple,slider_row_layout({0,90,340,56},96,false,false)));
 DibSurface dib;assert(dib.ensure_rect(nullptr,400,200));auto dc=dib.dc();
 auto shared=LoadIconW(nullptr,IDI_APPLICATION);assert(shared);IconOwner icon(CopyIcon(shared));assert(icon);auto before=icon.get();IconOwner moved(std::move(icon));assert(!icon&&moved.get()==before);assert(paint_native_icon(dc,{0,0,16,16},moved.get()));moved.reset();assert(!moved);
 for(bool dark:{false,true}){auto t=window_theme(dark);auto live=readonly_value_colors(t,dark,ReadonlyValueKind::Dynamic),preset=readonly_value_colors(t,dark,ReadonlyValueKind::Preset);assert(live.ink!=preset.ink&&live.paper!=preset.paper);fill(dc,{0,0,400,200},t.background);paint_readonly_value(dc,{0,0,110,30},96,t,nullptr,L"",ReadonlyValueKind::Dynamic,dark);GdiFlush();assert(GetPixel(dc,10,15)==live.paper);paint_slider_row(dc,l,96,t,nullptr,L"Aplicación",L"86 %",nullptr,Glyph::Volume);t.selected_text=t.text;auto hc=readonly_value_colors(t,dark,ReadonlyValueKind::Preset);assert(hc.ink==t.text&&hc.paper==t.surface&&hc.border==t.border);}
 assert(!show_about_popup(parent,{}));DestroyWindow(parent);
}
