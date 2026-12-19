#include "GDIWidgets.hpp"
#include "GDINativeHost.hpp"
#include "GDILoading.hpp"
#include <cassert>
using namespace gdi_engine;
int main(){auto p=CreateWindowW(L"STATIC",L"test",WS_OVERLAPPEDWINDOW,0,0,500,400,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(p);
 auto label=create_native_control(0,NativeHostKind::Label,L"Etiqueta",WS_CHILD|WS_VISIBLE,0,0,100,24,p,reinterpret_cast<HMENU>(static_cast<INT_PTR>(55)),GetModuleHandleW(nullptr),nullptr,window_theme(false));assert(label);assert(attach_painted_label(label,{true,host_glyph_icon<Glyph::Activity>}));assert(attach_painted_label(label,{false,host_glyph_icon<Glyph::Activity>}));assert(!attach_painted_label(nullptr));DibSurface label_dib;assert(label_dib.ensure_rect(nullptr,100,24));SendMessageW(label,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(label_dib.dc()),PRF_CLIENT);DestroyWindow(label);
 auto a=create_radio(p,1,L"A",true,true),b=create_radio(p,2,L"B");assert(a&&b&&SendMessageW(a,BM_GETCHECK,0,0)==BST_CHECKED);assert(!create_radio(p,1,L"duplicate"));
 auto progress=create_progress(p,3,-10,10,30);assert(progress&&SendMessageW(progress,PBM_GETPOS,0,0)==10);assert(!create_progress(p,8,2,2,2));
 const wchar_t* labels[]={L"Uno",L"Dos"};auto tabs=create_tabs(p,4,labels,2);assert(tabs&&TabCtrl_GetItemCount(tabs)==2);wchar_t cls[80]{};GetClassNameW(tabs,cls,80);assert(lstrcmpW(cls,WC_TABCONTROLW)!=0);assert(TabCtrl_SetCurSel(tabs,1)==0&&TabCtrl_GetCurSel(tabs)==1);TCITEMW ti{};ti.mask=TCIF_TEXT;ti.pszText=const_cast<wchar_t*>(L"Tres");assert(TabCtrl_InsertItem(tabs,2,&ti)==2&&TabCtrl_GetItemCount(tabs)==3);assert(TabCtrl_DeleteItem(tabs,2));
 // Splitter/expandable use generic child panels; grid behavior has dedicated grid_tests.
 auto table=CreateWindowW(L"STATIC",L"Panel A",WS_CHILD|WS_VISIBLE,0,0,1,1,p,nullptr,GetModuleHandleW(nullptr),nullptr);
 auto list=CreateWindowW(L"STATIC",L"Panel B",WS_CHILD|WS_VISIBLE,0,0,1,1,p,nullptr,GetModuleHandleW(nullptr),nullptr);assert(table&&list);
 auto expand=create_expandable(p,7,L"Detalles");assert(expand&&sync_expandable(expand,list));assert(!(GetWindowLongPtrW(list,GWL_STYLE)&WS_VISIBLE));SendMessageW(expand,BM_SETCHECK,BST_CHECKED,0);assert(sync_expandable(expand,list));assert(GetWindowLongPtrW(list,GWL_STYLE)&WS_VISIBLE);assert(layout_expandable(expand,list,{0,0,180,150},96,28,60,4)==92);
 auto split=create_splitter(p,21,table,list,true,400,30,30);assert(split&&layout_splitter(split,{0,0,400,150}));assert(set_splitter_ratio(split,600)&&splitter_ratio(split)==600);SendMessageW(split,WM_KEYDOWN,VK_LEFT,0);assert(splitter_ratio(split)==580);DestroyWindow(split);
 ExpandableSection sections[]={{expand,list,28,60}};assert(bind_expandable_stack(p,sections,1,{4,4,4,4}));assert(reflow_expandable_stack(p)>=scale(92,GetDpiForWindow(p)));SendMessageW(expand,BM_SETCHECK,BST_UNCHECKED,0);SendMessageW(p,WM_COMMAND,MAKEWPARAM(7,BN_CLICKED),reinterpret_cast<LPARAM>(expand));assert(!(GetWindowLongPtrW(list,GWL_STYLE)&WS_VISIBLE));assert(bind_expandable_stack(p,nullptr,0,{}));
 assert(set_tab_layout(tabs,true,64)&&set_tab_icon(tabs,0,nullptr)&&!set_tab_icon(tabs,4,nullptr));place(tabs,0,0,200,80);RECT tr{};assert(TabCtrl_GetItemRect(tabs,0,&tr)&&tr.bottom==scale(64,GetDpiForWindow(tabs)));assert(set_tab_layout(tabs,false,36));

 // Exercise both shapes and lifecycle. No scheduler on determinate/paused/hidden controls.
 ProgressOptions opts{};assert(get_progress_options(progress,opts)&&!progress_animation_active(progress));
 assert(SendMessageW(progress,PBM_SETSTEP,2,0)==10);assert(SendMessageW(progress,PBM_GETSTEP,0,0)==2);
 SendMessageW(progress,PBM_SETPOS,-4,0);assert(SendMessageW(progress,PBM_STEPIT,0,0)==-4&&SendMessageW(progress,PBM_GETPOS,0,0)==-2);
 opts.shape=ProgressShape::Ring;opts.percentage=true;opts.mode=ProgressMode::Indeterminate;
 assert(set_progress_options(progress,opts)&&!progress_animation_active(progress));ShowWindow(p,SW_SHOWNOACTIVATE);UpdateWindow(progress);assert(progress_animation_active(progress));
 opts.status=ProgressStatus::Paused;assert(set_progress_options(progress,opts)&&!progress_animation_active(progress));opts.status=ProgressStatus::Normal;assert(set_progress_options(progress,opts)&&progress_animation_active(progress));
 ShowWindow(progress,SW_HIDE);assert(!progress_animation_active(progress));ShowWindow(progress,SW_SHOW);UpdateWindow(progress);assert(progress_animation_active(progress));
 EnableWindow(progress,FALSE);assert(!progress_animation_active(progress));EnableWindow(progress,TRUE);assert(progress_animation_active(progress));
 auto progress2=create_progress(p,22,0,100,20,opts);assert(progress2&&progress_animation_active(progress2)&&loading_animation_active());
 opts.mode=ProgressMode::Determinate;assert(set_progress_options(progress,opts)&&!progress_animation_active(progress)&&loading_animation_active());DestroyWindow(progress2);assert(!loading_animation_active());opts.shape=ProgressShape::Bar;opts.percentage=false;assert(set_progress_options(progress,opts));
 // Deterministic GDI progress pixels and resource balance, no screenshot golden files.
 place(progress,0,0,100,16);SendMessageW(progress,PBM_SETPOS,0,0);DibSurface dib;assert(dib.ensure(nullptr,128));auto dc=dib.dc();auto t=effective_window_theme(false);SendMessageW(progress,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);GdiFlush();assert(GetPixel(dc,10,8)==t.accent&&GetPixel(dc,90,8)==t.border);
 // Paint each new shape/label/segmentation variant with the same control.
 for(auto shape:{ProgressShape::Bar,ProgressShape::Vertical,ProgressShape::Ring,ProgressShape::Semicircle})for(unsigned segments:{1u,12u}){opts.shape=shape;opts.segments=segments;opts.thickness=6;opts.label=ProgressLabel::Inside;assert(set_progress_options(progress,opts));place(progress,0,0,96,96);for(int value:{-10,0,10}){SendMessageW(progress,PBM_SETPOS,value,0);SendMessageW(progress,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);}assert(!progress_animation_active(progress));}
 // A slider-driven progress update must not invalidate the host or repaint unchanged values.
 for(auto shape:{ProgressShape::Bar,ProgressShape::Vertical,ProgressShape::Ring,ProgressShape::Semicircle}){
  opts=ProgressOptions{};opts.shape=shape;opts.segments=12;opts.label=ProgressLabel::Inside;assert(set_progress_options(progress,opts));place(progress,260,180,96,96);
  SendMessageW(progress,PBM_SETPOS,0,0);UpdateWindow(progress);ValidateRect(p,nullptr);ValidateRect(progress,nullptr);
  SendMessageW(progress,PBM_SETPOS,5,0);assert(GetUpdateRect(progress,nullptr,FALSE));assert(!GetUpdateRect(p,nullptr,FALSE));UpdateWindow(progress);assert(!GetUpdateRect(progress,nullptr,FALSE));
  SendMessageW(progress,PBM_SETPOS,5,0);assert(!GetUpdateRect(progress,nullptr,FALSE));assert(!GetUpdateRect(p,nullptr,FALSE));assert(!progress_animation_active(progress));
 }
 opts=ProgressOptions{};assert(set_progress_options(progress,opts));place(progress,0,0,100,16);
 place(a,0,20,120,26);SendMessageW(a,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);place(tabs,0,0,120,32);SendMessageW(tabs,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);paint_status(dc,{0,0,120,24},96,t,nullptr,L"Listo",L"100%");paint_progress_ring(dc,{0,0,80,80},96,t,25,0,100);GdiFlush();auto proc=GetCurrentProcess();const auto gdi=GetGuiResources(proc,GR_GDIOBJECTS),user=GetGuiResources(proc,GR_USEROBJECTS);for(int i=0;i<100;++i){SendMessageW(a,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);SendMessageW(progress,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);SendMessageW(tabs,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);paint_progress_ring(dc,{0,0,80,80},96,t,i,0,100);}GdiFlush();assert(GetGuiResources(proc,GR_GDIOBJECTS)==gdi&&GetGuiResources(proc,GR_USEROBJECTS)==user);DestroyWindow(p);}
