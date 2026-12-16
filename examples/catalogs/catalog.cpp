#include "../studio/studio.hpp"
#include "LedoGDIPredator.hpp"
#include "LedoGDITheme.hpp"
#include "LedoGDIList.hpp"
#include "LedoGDIColorPicker.hpp"
#include "LedoGDIControls.hpp"
#include "LedoGDIAction.hpp"
#include "LedoGDIVisualMetrics.hpp"
#include "icon_catalog_layout.hpp"
#include <algorithm>
#include <cwchar>
using namespace ledo_gdi;
namespace {
constexpr const wchar_t* categories[]={L"Hardware",L"Acciones",L"Navegación",L"Conectividad",L"Periféricos",L"Gráficos",L"Estados",L"PredatorNative",L"Listas",L"Botones semánticos"};
constexpr const wchar_t* modes[]={L"Cuadrícula · 32 px",L"Comparar tamaños"};
constexpr const wchar_t* basic_names[]={L"Pantalla",L"Memoria RAM",L"Tarjeta gráfica",L"Informe",L"Actualizar",L"Guardar",L"Buscar",L"Filtrar",L"Copiar",L"Pegar",L"Añadir",L"Quitar",L"Eliminar",L"Editar",L"Carpeta",L"Abrir carpeta",L"Archivo",L"Nuevo archivo",L"Wi-Fi",L"Bluetooth",L"Ethernet",L"USB",L"Unidad",L"Ratón",L"Gráfico de barras",L"Histórico",L"Editor de curvas",L"Actividad",L"Temperatura",L"Advertencia",L"Error",L"Éxito",L"Pausa",L"Bloquear",L"Desbloquear",L"Terminal",L"Árbol"};
constexpr const wchar_t* predator_names[]={L"Iluminación",L"Refrigeración",L"Sistema",L"Perfiles",L"Energía CPU",L"Automático",L"Máximo",L"Personalizado",L"Térmico",L"Teclado RGB",L"Botón de perfiles",L"Logotipo de la tapa",L"Efectos",L"Brillo",L"Velocidad",L"Dirección",L"CPU",L"Turbo CPU",L"GPU",L"Guardar",L"Restaurar",L"Aceptar",L"Batería",L"Detener",L"Cancelar",L"Exportar",L"Importar",L"Repetir",L"Configuración",L"Información",L"Eco",L"Silencioso",L"Equilibrado",L"Rendimiento",L"Turbo",L"OSD Turbo",L"OSD Rendimiento",L"OSD Equilibrado",L"OSD Silencioso",L"OSD Eco",L"Mayúsculas bloqueadas",L"Mayúsculas libres",L"Numérico bloqueado",L"Numérico libre",L"Micrófono silenciado",L"Micrófono activo",L"Panel táctil desactivado",L"Panel táctil activo",L"Emblema",L"USB-C PD",L"Cargador CA",L"Nivel de batería",L"Reloj",L"Expandir",L"Contraer",L"Cerrar"};
constexpr const wchar_t* list_names[]={L"Actualizar",L"Sol",L"Luna",L"Cerrar",L"Limpiar carpeta",L"Unidad",L"Visible",L"Oculto",L"Expandir",L"Contraer",L"Casilla marcada",L"Casilla vacía",L"Círculo vacío",L"Círculo marcado",L"Selección parcial",L"Detener",L"Información"};
static_assert(sizeof(basic_names)/sizeof(*basic_names)==static_cast<unsigned>(Glyph::Count));
static_assert(sizeof(predator_names)/sizeof(*predator_names)==static_cast<unsigned>(PredatorGlyph::Count));
static_assert(sizeof(list_names)/sizeof(*list_names)==static_cast<unsigned>(ListGlyph::Count));
struct State{bool dark=false,compare=false,custom_ink=false;COLORREF ink=RGB(35,35,35);HWND category{},mode{},picker{},theme{},prev{},next{};unsigned category_index=1,page=0;};
unsigned collect(const State& s,unsigned (&ids)[128]){
 unsigned n=0;
 if(s.category_index<7){for(unsigned i=0;i<static_cast<unsigned>(Glyph::Count);++i){auto g=static_cast<Glyph>(i);if(basic_glyph_available(g)&&static_cast<unsigned>(glyph_category(g))==s.category_index)ids[n++]=i;}}
 else if(s.category_index==7){for(unsigned i=0;i<static_cast<unsigned>(PredatorGlyph::Count);++i)if(*predator_glyph_name(static_cast<PredatorGlyph>(i)))ids[n++]=i;}
 else if(s.category_index==8){for(unsigned i=0;i<static_cast<unsigned>(ListGlyph::Count);++i)if(*list_glyph_name(static_cast<ListGlyph>(i)))ids[n++]=i;}
 else for(unsigned i=0;i<12;++i)if(action_available(static_cast<Action>(i)))ids[n++]=i;
 return n;
}
const wchar_t* label(const State& s,unsigned i){return s.category_index<7?basic_names[i]:s.category_index==7?predator_names[i]:s.category_index==8?list_names[i]:action_spec(static_cast<Action>(i)).label;}
void icon(const State& s,HDC dc,int x,int y,int size,unsigned i,COLORREF ink,COLORREF paper){
 if(s.category_index<7)draw(dc,x,y,size,static_cast<Glyph>(i),ink,paper);
 else if(s.category_index==7)draw_predator(dc,x,y,size,static_cast<PredatorGlyph>(i),ink,paper,75);
 else if(s.category_index==8)draw_list_glyph(dc,static_cast<ListGlyph>(i),{x-size/2,y-size/2,x-size/2+size,y-size/2+size},ink,paper);
 else {GlyphCanvas c(dc,x,y,size,ink,paper);action_geometry::action_glyph(c,action_spec(static_cast<Action>(i)).icon);}
}
void refresh(HWND h,State& s){unsigned ids[128]{};auto n=collect(s,ids);auto limit=studio::icon_catalog::page_count(n,s.compare);s.page=std::min(s.page,limit-1);EnableWindow(s.prev,s.page>0);EnableWindow(s.next,s.page+1<limit);InvalidateRect(h,nullptr,FALSE);}
void layout(HWND h,State& s){auto d=GetDpiForWindow(h);auto p=[d](int x){return scale(x,d?d:96);};place(s.category,p(8),p(8),p(200),p(32));place(s.mode,p(214),p(8),p(166),p(32));place(s.picker,p(386),p(8),p(140),p(32));place(s.theme,p(532),p(8),p(160),p(32));place(s.prev,p(8),p(46),p(100),p(30));place(s.next,p(114),p(46),p(100),p(30));}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 auto s=reinterpret_cast<State*>(GetWindowLongPtrW(h,GWLP_USERDATA));
 if(m==WM_NCCREATE){s=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}
 if(!s)return DefWindowProcW(h,m,w,l);
 if(m==ledo_gdi_theme_changed()&&m){s->dark=w!=0;InvalidateRect(h,nullptr,FALSE);return 0;}
 const auto dpi=GetDpiForWindow(h);auto px=[dpi](int a){return scale(a,dpi?dpi:96);};
 switch(m){
 case WM_CREATE:{s->dark=inherited_dark(h).value_or(false);s->category=create_dropdown(h,1,categories,10,1);s->mode=create_dropdown(h,2,modes,2,0);s->picker=create_action_button(h,3,L"Elegir color");s->theme=create_action_button(h,4,L"Tema claro / oscuro");s->prev=create_action_button(h,5,L"Anterior");s->next=create_action_button(h,6,L"Siguiente");if(!s->category||!s->mode||!s->picker||!s->theme||!s->prev||!s->next)return -1;layout(h,*s);refresh(h,*s);return 0;}
 case WM_COMMAND:{auto id=LOWORD(w),code=HIWORD(w);if(code==CBN_SELCHANGE){if(id==1){s->category_index=static_cast<unsigned>(std::clamp(dropdown_value(s->category),0,9));s->page=0;}if(id==2){s->compare=dropdown_value(s->mode)==1;s->page=0;}}else if(code==BN_CLICKED){if(id==3){if(auto c=choose_color(h,{GetRValue(s->ink),GetGValue(s->ink),GetBValue(s->ink)})){s->ink=RGB(c->r,c->g,c->b);s->custom_ink=true;}}if(id==4){s->dark=!s->dark;s->custom_ink=false;set_window_theme(h,s->dark);}if(id==5&&s->page)--s->page;if(id==6)++s->page;}refresh(h,*s);return 0;}
 case WM_DPICHANGED_AFTERPARENT:case WM_DPICHANGED:layout(h,*s);InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_SIZE:InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_PAINT:{PaintScope paint(h);auto dc=paint.dc();if(!dc)return 0;RECT r{};GetClientRect(h,&r);auto t=s->dark?dark_theme():light_theme();DrawContext c(dc,dpi,t);c.background(paint.dirty());GdiOwner<HFONT> font(create_font(dpi,standard_visual_metrics.text_size,default_font_face));auto ink=s->custom_ink?s->ink:t.text;unsigned ids[128]{},n=collect(*s,ids);auto cap=studio::icon_catalog::capacity(s->compare),first=s->page*cap,last=std::min(n,first+cap);wchar_t status[128]{};swprintf_s(status,128,L"%ls · %u iconos · Página %u de %u",categories[s->category_index],n,s->page+1,studio::icon_catalog::page_count(n,s->compare));c.text({px(224),px(46),r.right-px(8),px(76)},status,font.get(),t.text);
  if(s->compare){int labelw=px(166),cw=std::max(px(60),(static_cast<int>(r.right)-labelw-px(16))/6);int x0=px(8)+labelw;for(int j=0;j<6;++j){wchar_t size_label[20]{};swprintf_s(size_label,20,L"%d px",studio::icon_catalog::sizes[j]);c.text({x0+j*cw,px(82),x0+(j+1)*cw,px(108)},size_label,font.get(),t.muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}for(unsigned j=first;j<last;++j){int y=px(110+static_cast<int>(j-first)*70);c.text({px(8),y,x0-px(4),y+px(66)},label(*s,ids[j]),font.get(),t.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);for(int k=0;k<6;++k)icon(*s,dc,x0+k*cw+cw/2,y+px(33),px(studio::icon_catalog::sizes[k]),ids[j],ink,t.background);fill(dc,{px(8),y+px(67),r.right-px(8),y+px(67)+1},t.border);}}
  else{int cw=std::max(px(100),(static_cast<int>(r.right)-px(16))/6);for(unsigned j=first;j<last;++j){unsigned k=j-first;int x=px(8)+static_cast<int>(k%6)*cw,y=px(90+static_cast<int>(k/6)*88);icon(*s,dc,x+cw/2,y+px(22),px(32),ids[j],ink,t.background);c.text({x+px(3),y+px(44),x+cw-px(3),y+px(84)},label(*s,ids[j]),font.get(),t.text,DT_CENTER|DT_WORDBREAK|DT_NOPREFIX);}}
  return 0;}
 case WM_ERASEBKGND:return 1;case WM_DESTROY:return 0;
 }return DefWindowProcW(h,m,w,l);
}
}
studio::PagePtr studio::icons(HWND parent){return make_page<State>(parent,L"LedoGDIEngine.Catalog",proc,L"Iconos");}
