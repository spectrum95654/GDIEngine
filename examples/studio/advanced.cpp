#include "studio.hpp"
#include "LedoGDIWidgets.hpp"
#include "LedoGDIGrid.hpp"
#include "LedoGDICurve.hpp"
#include "LedoGDIControls.hpp"
#include "LedoGDIPredator.hpp"
#include "LedoGDIDialog.hpp"
#include "LedoGDIToast.hpp"
#include "LedoGDIAction.hpp"
#include <windowsx.h>
#include <cwchar>
#include <cstdlib>
using namespace ledo_gdi;
namespace {
enum {tabs=100,curve,matrix,tree,properties,hotkey,expand,panel,splitter,left_panel,right_panel,dialog,osd,frame_button};
struct State {GdiOwner<HFONT> font;ThermalCurve first,second;int values[4][4]={{5,5,5,5},{100,100,80,80},{25,25,80,80},{1,1,0,0}};bool open=true;int selected=2;TextToast toast;studio::PagePtr frame;};
unsigned dpi(HWND h){auto d=GetDpiForWindow(h);return d?d:96;}
void cpu_glyph(HDC dc,RECT r,COLORREF ink,COLORREF paper){draw_predator(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,std::min(r.right-r.left,r.bottom-r.top),PredatorGlyph::PowerCpu,ink,paper);}
void gpu_glyph(HDC dc,RECT r,COLORREF ink,COLORREF paper){draw_predator(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,std::min(r.right-r.left,r.bottom-r.top),PredatorGlyph::PowerGpu,ink,paper);}
void matrix_text(void* c,int row,int col,wchar_t* b,int n) noexcept {auto& s=*static_cast<State*>(c);const wchar_t* labels[]={L"Mínimo",L"Máximo",L"EPP",L"Impulso"};if(!col)swprintf_s(b,n,L"%ls",labels[row]);else swprintf_s(b,n,L"%d",s.values[row][col-1]);}
bool matrix_edit(void* c,int row,int col,const wchar_t* text) noexcept {if(row<0||row>=4||col<1||col>4||!text||!*text)return false;wchar_t* end=nullptr;long v=wcstol(text,&end,10);if(*end||v<0||v>(row==3?1:100))return false;static_cast<State*>(c)->values[row][col-1]=static_cast<int>(v);return true;}
void tree_text(void* c,int row,int,wchar_t* b,int n) noexcept {const wchar_t* labels[]={L"Configuración",L"General",L"Avanzado",L"Sistema"};auto& s=*static_cast<State*>(c);swprintf_s(b,n,L"%ls",labels[s.open?row:(row?3:0)]);}
GridTreeNode tree_info(void* c,int row) noexcept {auto& s=*static_cast<State*>(c);return {s.open&&(row==1||row==2)?1:0,row==0,row==0&&s.open};}
int tree_toggle(void* c,int row) noexcept {if(row)return -1;auto& s=*static_cast<State*>(c);s.open=!s.open;return s.open?4:2;}
void prop_text(void* c,int row,int col,wchar_t* b,int n) noexcept {matrix_text(c,row,col,b,n);}
bool prop_edit(void* c,int row,int col,const wchar_t* v) noexcept{return matrix_edit(c,row,col,v);}
HWND child(HWND h,int id,const wchar_t* cls,const wchar_t* text,DWORD style){return CreateWindowW(cls,text,WS_CHILD|WS_VISIBLE|style,0,0,1,1,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);}
BOOL CALLBACK setfont(HWND h,LPARAM p){SendMessageW(h,WM_SETFONT,static_cast<WPARAM>(p),TRUE);return TRUE;}
void fonts(HWND h,State& s){GdiOwner<HFONT> f(create_font(dpi(h),13,L"Segoe UI"));if(f){EnumChildWindows(h,setfont,reinterpret_cast<LPARAM>(f.get()));s.font=std::move(f);}}
void layout(HWND h){auto d=dpi(h);auto p=[d](int x){return scale(x,d);};RECT r{};GetClientRect(h,&r);int width=std::max(1,static_cast<int>(r.right)-p(24)),half=(width-p(12))/2;auto at=[&](int id,int x,int y,int w,int ht){place(GetDlgItem(h,id),x,p(y),w,p(ht));};at(tabs,p(12),12,width,42);at(curve,p(12),68,width,245);at(matrix,p(12),326,width,178);at(tree,p(12),516,half,120);at(properties,p(24)+half,516,half,120);at(hotkey,p(12),650,half,32);at(expand,p(24)+half,650,half,32);at(panel,p(24)+half,687,half,28);at(dialog,p(12),804,p(170),34);at(osd,p(190),804,p(150),34);at(frame_button,p(348),804,p(250),34);layout_splitter(GetDlgItem(h,splitter),{p(12),p(850),r.right-p(12),p(920)});}
RECT card_bounds(HWND h,int i){auto d=dpi(h);RECT r{};GetClientRect(h,&r);int pad=scale(12,d),gap=scale(6,d),w=(r.right-2*pad-4*gap)/5;return {pad+i*(w+gap),scale(725,d),pad+i*(w+gap)+w,scale(795,d)};}
void card_icon(HDC dc,RECT r,COLORREF ink,COLORREF paper,const void* c) noexcept {int i=*static_cast<const int*>(c);draw_predator(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,std::min(r.right-r.left,r.bottom-r.top),static_cast<PredatorGlyph>(static_cast<int>(PredatorGlyph::ProfileEco)+i),ink,paper);}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){auto s=reinterpret_cast<State*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){s=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}if(!s)return DefWindowProcW(h,m,w,l);
 if(m==ledo_gdi_theme_changed()&&m){InvalidateRect(h,nullptr,FALSE);return 0;}
 switch(m){case WM_CREATE:{const wchar_t* labels[]={L"CPU",L"GPU"};s->first.add(55,55);s->second.add(65,35);const GridColumn cols[]={{L"Parámetro",128},{L"E-Core",105},{L"P-Core",105},{L"E-Core",105},{L"P-Core",105}};const GridHeaderGroup groups[]={{L"CA",1,2},{L"Batería",3,2}};const GridColumn tcol[]={{L"Árbol virtualizado",240}};auto t=create_tabs(h,tabs,labels,2);auto g=create_grid(h,tree,tcol,1,4,tree_text,s);if(!t||!g||!set_tab_icon(t,0,cpu_glyph)||!set_tab_icon(t,1,gpu_glyph)||!set_tab_layout(t,false,42)||!create_curve_editor(h,curve,s->first,s->second)||!create_matrix_grid(h,matrix,cols,5,4,matrix_text,matrix_edit,s,groups,2)||!grid_set_tree(g,tree_info,tree_toggle)||!create_property_grid(h,properties,4,prop_text,prop_edit,s)||!create_hotkey_input(h,hotkey)||!create_expandable(h,expand,L"Panel expandible",true)||!child(h,panel,L"STATIC",L"Contenido de ejemplo",SS_CENTER)||!child(h,dialog,L"BUTTON",L"Diálogo",BS_PUSHBUTTON|WS_TABSTOP)||!child(h,osd,L"BUTTON",L"OSD temporal",BS_PUSHBUTTON|WS_TABSTOP)||!child(h,frame_button,L"BUTTON",L"Probar ventana y encabezado",BS_PUSHBUTTON|WS_TABSTOP))return -1;
 auto a=child(h,left_panel,L"STATIC",L"Panel izquierdo",SS_CENTER|WS_BORDER),b=child(h,right_panel,L"STATIC",L"Panel derecho",SS_CENTER|WS_BORDER);if(!a||!b||!create_splitter(h,splitter,a,b,true))return -1;fonts(h,*s);layout(h);return 0;}
 case WM_SIZE:layout(h);return 0;
 case WM_DPICHANGED_AFTERPARENT:fonts(h,*s);layout(h);InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_NOTIFY:if(l){auto n=reinterpret_cast<NMHDR*>(l);if(n->idFrom==tabs&&n->code==TCN_SELCHANGE){get_curve_editor(GetDlgItem(h,curve),s->first,s->second);set_curve_editor(GetDlgItem(h,curve),s->first,s->second,SendMessageW(GetDlgItem(h,tabs),TCM_GETCURSEL,0,0)==1);}}return 0;
 case WM_COMMAND:if(HIWORD(w)==BN_CLICKED){switch(LOWORD(w)){case expand:sync_expandable(GetDlgItem(h,expand),GetDlgItem(h,panel));break;case dialog:show_dialog(GetAncestor(h,GA_ROOT),{L"Confirmación",L"LedoGDIStudio",L"Demostración del diálogo nativo",DialogKind::Confirmation});break;case osd:s->toast.show(h,L"Demostración OSD",1500);break;case frame_button:if(!s->frame||!IsWindow(s->frame->hwnd))s->frame=studio::frame(GetAncestor(h,GA_ROOT));if(s->frame)ShowWindow(s->frame->hwnd,SW_SHOWNORMAL);break;}}return 0;
 case WM_LBUTTONUP:{POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};for(int i=0;i<5;++i){auto r=card_bounds(h,i);if(PtInRect(&r,pt)){s->selected=i;InvalidateRect(h,nullptr,FALSE);break;}}return 0;}
 case WM_PAINT:{PaintScope p(h);if(!p.dc())return 0;auto d=dpi(h);auto theme=effective_window_theme(inherited_dark(h).value_or(false));fill(p.dc(),p.dirty(),theme.background);const wchar_t* names[]={L"Eco",L"Silencioso",L"Equilibrado",L"Rendimiento",L"Turbo"};for(int i=0;i<5;++i){CardData card;card.title=names[i];card.vertical=true;card.state.selected=i==s->selected;card.contextual_icon=card_icon;card.context=&i;card.icon_size=30;paint_card(p.dc(),card_bounds(h,i),d,theme,s->font.get(),s->font.get(),card);}auto px=[d](int x){return scale(x,d);};RECT r{};GetClientRect(h,&r);int half=(r.right-px(36))/2;const TechnicalRow rows[]={{L"Capacidad de diseño",L"90 000 mWh"},{L"Capacidad actual",L"87 500 mWh"},{L"Voltaje",L"15,4 V"},{L"Estado",L"Datos simulados"}};paint_technical_panel(p.dc(),{px(12),px(932),px(12)+half,px(1050)},d,theme,s->font.get(),rows,4);const std::array<COLORREF,4> colors{RGB(70,100,255),RGB(0,200,130),RGB(220,70,100),RGB(255,190,40)};draw_rgb_preview(p.dc(),{px(24)+half,px(932),r.right-px(12),px(1050)},colors,0);return 0;}
 case WM_ERASEBKGND:return 1;
 }return DefWindowProcW(h,m,w,l);}
}
studio::PagePtr studio::advanced(HWND parent){return make_page<State>(parent,L"LedoGDI.Studio.Advanced",proc,L"Componentes avanzados");}
