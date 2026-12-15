// Development-only coverage pages. All data is synthetic; no hardware operations.
#include "studio.hpp"
#include "LedoGDIAction.hpp"
#include "LedoGDIControls.hpp"
#include "LedoGDIInput.hpp"
#include "LedoGDIWidgets.hpp"
#include "LedoGDIPredatorActiveCard.hpp"
#include "LedoGDIColorPicker.hpp"
#include "LedoGDIList.hpp"
#include "LedoGDIChart.hpp"
#include "LedoGDICurve.hpp"
#include "LedoGDIDialog.hpp"
#include "LedoGDIToast.hpp"
#include "LedoGDITray.hpp"
#include "LedoGDIDesktop.hpp"
#include <cwchar>
using namespace ledo_gdi;
namespace {
constexpr const wchar_t* profiles[]={L"Eco",L"Silencioso",L"Equilibrado",L"Rendimiento",L"Turbo"};
constexpr const wchar_t* modules[]={L"Iluminación",L"Refrigeración",L"Sistema",L"Perfiles",L"Potencia CPU"};
constexpr const wchar_t* sources[]={L"Desconocida",L"Cargador CA",L"Batería",L"USB-C PD"};
constexpr const wchar_t* zones[]={L"Zona 1",L"Zona 2",L"Zona 3",L"Zona 4",L"Botón de modos",L"Logotipo"};
constexpr const wchar_t* osds[]={L"Turbo",L"Rendimiento",L"Equilibrado",L"Silencioso",L"Eco",L"Mayús. activado",L"Mayús. desactivado",L"Num. activado",L"Num. desactivado",L"Micrófono silenciado",L"Micrófono activo",L"Touchpad desactivado",L"Touchpad activo"};
constexpr int first=100, second=110, source=120, battery=121, fan1=122,fan2=123,fanmode=124, expand=125, panel=126,zone=130,picker=131,swatch=140,osd=160,show_osd=161,text_osd=162,tray_add=163,tray_notice=164,tray_remove=165,frame_id=166,report=167,action_first=180,disable=192,all=200,check1=201,check2=202,expand1=203,expand2=204,telemetry=210;
constexpr UINT tray_callback=WM_APP+70;
enum class Kind {Cards,Rgb,Lists,Desktop,Actions,Telemetry};
struct State {
 GdiOwner<HFONT> font,value; TextToast toast; TrayIcon tray; studio::PagePtr frame;
 int profile=2,module=0; std::array<COLORREF,6> colors{RGB(70,100,255),RGB(0,200,130),RGB(220,70,100),RGB(255,190,40),RGB(0,120,215),RGB(0,120,215)};
 ListSelection selection; bool disabled=false; bool tray_active=false; bool markers=true; ThermalCurve cpu,gpu;
};
unsigned dpi(HWND h){auto d=GetDpiForWindow(h);return d?d:96;}
RECT rect(HWND h,int x,int y,int w,int ht){auto d=dpi(h);return {scale(x,d),scale(y,d),scale(x+w,d),scale(y+ht,d)};}
void at(HWND h,int id,int x,int y,int w,int ht){auto r=rect(h,x,y,w,ht);place(GetDlgItem(h,id),r.left,r.top,r.right-r.left,r.bottom-r.top);}
HWND button(HWND h,int id,const wchar_t* label,bool owner=false){auto b=CreateWindowW(L"BUTTON",label,WS_CHILD|WS_VISIBLE|WS_TABSTOP|(owner?BS_OWNERDRAW:BS_PUSHBUTTON),0,0,1,1,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);if(b)set_ledo_gdi_tooltip(b,label);return b;}
BOOL CALLBACK setfont(HWND h,LPARAM p){SendMessageW(h,WM_SETFONT,static_cast<WPARAM>(p),FALSE);return TRUE;}
void fonts(HWND h,State& s){GdiOwner<HFONT> f(create_font(dpi(h),13,L"Segoe UI")),v(create_font(dpi(h),20,L"Segoe UI",FW_SEMIBOLD));if(f){EnumChildWindows(h,setfont,reinterpret_cast<LPARAM>(f.get()));s.font=std::move(f);}if(v)s.value=std::move(v);}
void say(HWND h,const wchar_t* msg){SetWindowTextW(GetDlgItem(h,report),msg);}
int chosen(HWND h,int id){return dropdown_value(GetDlgItem(h,id));}
void refresh(HWND h){RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);}
COLORREF swatch_color(int i){auto c=color_model::unpack(color_model::palette[static_cast<std::size_t>(i)]);return RGB(c.r,c.g,c.b);}
int color_index(HWND h){return std::clamp(chosen(h,zone),0,5);}
void draw_cpu(HDC dc,RECT r,COLORREF ink,COLORREF paper){draw_predator(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,static_cast<int>(std::min(r.right-r.left,r.bottom-r.top)),PredatorGlyph::PowerCpu,ink,paper);}
void draw_gpu(HDC dc,RECT r,COLORREF ink,COLORREF paper){draw_predator(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,static_cast<int>(std::min(r.right-r.left,r.bottom-r.top)),PredatorGlyph::PowerGpu,ink,paper);}
void capacity_content(HDC dc,RECT r,COLORREF ink,COLORREF paper,const void* context) noexcept {Theme t;t.background=paper;t.surface=paper;t.text=ink;paint_capacity(dc,r,*static_cast<const unsigned*>(context),t,nullptr,L"Capacidad",L"80 %",80,0,100,70,90,false);}
void spark_content(HDC dc,RECT r,COLORREF ink,COLORREF paper,const void* context) noexcept {Theme t;t.background=paper;t.text=ink;const int values[]={20,40,25,60,35,75,55,70};ChartSeriesView data{values,nullptr,8,ink};sparkline(dc,r,*static_cast<const unsigned*>(context),t,data,0,100);}
template<Kind K> bool create(HWND h,State& s){
 if constexpr(K==Kind::Cards){for(int i=0;i<5;++i)if(!button(h,first+i,profiles[i],true)||!button(h,second+i,modules[i],true))return false;
 const wchar_t* modes[]={L"Automático",L"Máximo",L"Manual",L"Térmico"};
 if(!create_dropdown(h,source,sources,4,1)||!create_slider(h,battery,0,100,80)||!create_segmented(h,fanmode,modes,4,2)||!create_slider(h,fan1,0,100,50)||!create_slider(h,fan2,0,100,65)||!create_expandable(h,expand,L"Tarjeta expandible",true)||!create_toggle(h,panel,L"Control integrado",true))return false;
 }else if constexpr(K==Kind::Rgb){if(!create_dropdown(h,zone,zones,6,0)||!button(h,picker,L"Elegir color RGB / HEX"))return false;for(int i=0;i<20;++i){wchar_t name[24]{};swprintf_s(name,24,L"#%06X",color_model::palette[static_cast<std::size_t>(i)]);if(!button(h,swatch+i,name,true))return false;}
 }else if constexpr(K==Kind::Lists){s.selection.reset(2);if(!button(h,all,L"Seleccionar / deseleccionar todo")||!button(h,check1,L"Seleccionar fila 1")||!button(h,check2,L"Seleccionar fila 2")||!button(h,expand1,L"Detalles fila 1")||!button(h,expand2,L"Detalles fila 2"))return false;
 }else if constexpr(K==Kind::Desktop){if(!create_dropdown(h,osd,osds,13,2)||!button(h,show_osd,L"Mostrar OSD original")||!button(h,text_osd,L"Mostrar OSD de texto")||!button(h,tray_add,L"Añadir icono")||!button(h,tray_notice,L"Notificar")||!button(h,tray_remove,L"Retirar icono")||!button(h,frame_id,L"Abrir ventana de prueba")||!create_input(h,report,L"Sin operaciones",false))return false;SendMessageW(GetDlgItem(h,report),EM_SETREADONLY,TRUE,0);
 }else if constexpr(K==Kind::Actions){for(int i=0;i<12;++i){auto b=button(h,action_first+i,action_spec(static_cast<Action>(i)).label,true);if(!b||!track_action_hover(b))return false;}if(!create_toggle(h,disable,L"Deshabilitar acciones",false)||!create_input(h,report,L"Seleccione una acción",false))return false;SendMessageW(GetDlgItem(h,report),EM_SETREADONLY,TRUE,0);
 }else if constexpr(K==Kind::Telemetry){s.cpu.add(55,55);s.gpu.add(65,35);if(!create_toggle(h,telemetry,L"Mostrar marcadores de telemetría simulados",true)||!create_slider(h,fan1,30,100,62)||!create_slider(h,fan2,30,100,73))return false;}
 fonts(h,s);return true;
}
template<Kind K> void layout(HWND h){
 if constexpr(K==Kind::Cards){for(int i=0;i<5;++i){at(h,first+i,12+i*138,38,132,75);at(h,second+i,12+i*138,148,132,75);}at(h,source,12,252,280,32);at(h,battery,310,252,390,32);at(h,fanmode,12,420,690,32);at(h,fan1,22,510,320,32);at(h,fan2,370,510,320,32);at(h,expand,12,572,690,32);at(h,panel,24,610,660,32);
 }else if constexpr(K==Kind::Rgb){at(h,zone,12,36,320,32);at(h,picker,344,36,350,32);for(int i=0;i<20;++i)at(h,swatch+i,12+(i%10)*69,390+(i/10)*40,62,34);
 }else if constexpr(K==Kind::Lists){at(h,all,12,36,690,32);at(h,check1,12,74,165,32);at(h,expand1,183,74,165,32);at(h,check2,354,74,165,32);at(h,expand2,525,74,177,32);
 }else if constexpr(K==Kind::Desktop){at(h,osd,12,36,340,32);at(h,show_osd,360,36,340,32);at(h,text_osd,12,78,690,32);at(h,tray_add,12,430,224,32);at(h,tray_notice,244,430,224,32);at(h,tray_remove,476,430,224,32);at(h,frame_id,12,476,690,32);at(h,report,12,520,690,32);
 }else if constexpr(K==Kind::Actions){for(int i=0;i<12;++i)at(h,action_first+i,12+(i%3)*230,40+(i/3)*48,220,34);at(h,disable,12,245,690,32);at(h,report,12,288,690,32);
 }else if constexpr(K==Kind::Telemetry){at(h,telemetry,12,36,690,32);at(h,fan1,12,96,330,32);at(h,fan2,370,96,330,32);}
}
template<Kind K> void paint(HWND h,State& s){PaintScope p(h);auto dc=p.dc();if(!dc)return;auto d=dpi(h);auto t=effective_window_theme(inherited_dark(h).value_or(false));DrawContext c(dc,d,t);c.background(p.dirty());auto box=[&](int x,int y,int w,int ht){return rect(h,x,y,w,ht);};auto label=[&](int x,int y,int w,const wchar_t* text){c.text(box(x,y,w,24),text,s.font.get(),t.text);};
 if constexpr(K==Kind::Cards){label(12,8,690,L"Tarjetas originales de selección de perfiles");label(12,118,690,L"Tarjetas originales de navegación");label(12,226,690,L"Perfil activo: fuente de alimentación y nivel de batería simulados");PredatorActiveCardData a;a.profile=s.profile;a.source=static_cast<CardPowerSource>(std::clamp(chosen(h,source),0,3));a.battery_percent=static_cast<unsigned>(slider_value(GetDlgItem(h,battery)));a.pl1=L"65 W";a.pl2=L"115 W";a.gpu_reference=L"100 W";paint_predator_active_card(dc,box(12,298,586,96),d,inherited_dark(h).value_or(false)||t.selected_text!=CLR_INVALID?t:predator_active_card_light_theme(),s.font.get(),s.value.get(),s.value.get(),a);label(12,396,690,L"Tarjetas de refrigeración (datos simulados)");
 wchar_t value1[40]{},value2[40]{};swprintf_s(value1,40,L"2400 RPM · %d %%",slider_value(GetDlgItem(h,fan1)));swprintf_s(value2,40,L"3100 RPM · %d %%",slider_value(GetDlgItem(h,fan2)));CardData a1;a1.title=L"CPU";a1.value=value1;a1.icon=draw_cpu;CardData a2=a1;a2.title=L"GPU";a2.value=value2;a2.icon=draw_gpu;paint_card(dc,box(12,456,340,100),d,t,s.font.get(),s.value.get(),a1);paint_card(dc,box(360,456,342,100),d,t,s.font.get(),s.value.get(),a2);
 CardData b;b.title=L"Capacidad";b.description=L"Composición con pintor compartido";b.content=capacity_content;b.context=&d;b.content_height=44;paint_card(dc,box(12,655,340,124),d,t,s.font.get(),s.value.get(),b);b.title=L"Histórico compacto";b.content=spark_content;paint_card(dc,box(360,655,342,124),d,t,s.font.get(),s.value.get(),b);
 const TechnicalRow rows[]={{L"Capacidad de diseño",L"90 000 mWh"},{L"Capacidad actual",L"87 500 mWh"},{L"Salud",L"97,2 %"},{L"Voltaje",L"15,4 V"},{L"Ciclos",L"35"},{L"Temperatura",L"30 °C"},{L"Estado",L"Cargando"}};label(12,790,690,L"Panel técnico · batería ficticia");paint_technical_panel(dc,box(12,820,690,180),d,t,s.font.get(),rows,7,2);
 }else if constexpr(K==Kind::Rgb){label(12,8,690,L"Selector de zonas y colores (solo vista previa)");label(12,75,690,L"Teclado RGB");std::array<COLORREF,4> a{s.colors[0],s.colors[1],s.colors[2],s.colors[3]};draw_rgb_preview(dc,box(12,104,690,136),a,chosen(h,zone)<4?chosen(h,zone):-1);label(12,248,340,L"Botón de perfiles");label(364,248,338,L"Logotipo exterior");draw_rgb_aux_preview(dc,box(12,276,340,96),d,1,s.colors[4]);draw_rgb_aux_preview(dc,box(364,276,338,96),d,2,s.colors[5]);label(12,475,690,L"Paleta original: haga clic en una muestra para aplicarla");
 }else if constexpr(K==Kind::Lists){label(12,8,690,L"Pintores de listas originales · sin Windows Update");wchar_t count[24]{};swprintf_s(count,24,L"%zu / 2",s.selection.selected());paint_list_counter(dc,box(12,116,690,40),d,s.font.get(),t,L"Seleccionados",count,{});paint_list_header(dc,box(12,164,690,35),d,s.font.get(),t,s.selection.mark(),L"Actualización",L"Tamaño",L"Estado");int y=200;for(int i=0;i<2;++i){ListRowView row{i?L"Controlador de ejemplo":L"Actualización de ejemplo",L"Datos simulados",L"No realiza cambios en Windows",L"42 MB",L"Disponible",s.selection.checked(i),s.selection.expanded()==static_cast<std::size_t>(i),true};int ht=std::max(scale(68,d),measure_list_row(dc,s.font.get(),scale(690,d),d,row));auto r=box(12,y,690,68);r.bottom=r.top+ht;paint_list_row(dc,r,d,s.font.get(),t,row);y+=MulDiv(ht,96,d)+2;if(row.expanded){const DetailField f[]={{L"Tipo",L"Demostración"},{L"Estado",L"Sin cambios"},{L"Identificador",L"SIM-001"}};detail_section(dc,box(12,y,690,100),d,s.font.get(),t,L"Detalles",ListGlyph::Info,f,3,2,true);y+=104;}}paint_list_button(dc,box(12,520,330,36),d,s.font.get(),t,ListGlyph::Eye,L"Acción de lista (muestra)",{},false);
 }else if constexpr(K==Kind::Desktop){label(12,8,690,L"OSD: 13 estados originales, sin modificar teclas ni hardware");for(int i=0;i<13;++i){int x=12+(i%5)*138,y=122+(i/5)*100;draw_osd_surface(dc,box(x,y,132,72),d,i);label(x,y+72,132,osds[i]);}label(12,405,690,L"Bandeja del sistema: icono temporal, retirado al salir de esta página");
 }else if constexpr(K==Kind::Actions){label(12,8,690,L"Botones semánticos · pruebe ratón, Tab, Espacio y estados deshabilitados");label(12,334,690,L"Diálogos de información, confirmación y error usan el motor");
 }else if constexpr(K==Kind::Telemetry){label(12,8,690,L"Pintor de curvas térmicas con telemetría simulada");label(12,72,330,L"Temperatura CPU");label(370,72,330,L"Temperatura GPU");std::array<CurveMarker,3> m{};if(toggle_value(GetDlgItem(h,telemetry))){m[0]={L"CPU",static_cast<unsigned>(slider_value(GetDlgItem(h,fan1))),50,55,RGB(0,120,215)};m[1]={L"GPU",static_cast<unsigned>(slider_value(GetDlgItem(h,fan2))),65,70,RGB(190,90,40)};}draw_thermal_curves(dc,box(12,145,690,340),d,s.font.get(),t,s.cpu,s.gpu,false,3,m);label(12,500,690,L"La edición interactiva se prueba en Curvas y matrices.");}
}
template<Kind K> LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){auto s=reinterpret_cast<State*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){s=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}if(!s)return DefWindowProcW(h,m,w,l);s->tray.handle_message(m);if(m==ledo_gdi_theme_changed()&&m){refresh(h);return 0;}
 switch(m){case WM_CREATE:if(!create<K>(h,*s))return -1;layout<K>(h);return 0;case WM_SIZE:layout<K>(h);return 0;case WM_DPICHANGED_AFTERPARENT:fonts(h,*s);layout<K>(h);refresh(h);return 0;
 case WM_PAINT:paint<K>(h,*s);return 0;case WM_ERASEBKGND:return 1;case WM_HSCROLL:InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_NOTIFY:if(l){auto n=reinterpret_cast<NMHDR*>(l);if(n->code==NM_CUSTOMDRAW&&(n->idFrom==battery||n->idFrom==fan1||n->idFrom==fan2))return paint_slider(*reinterpret_cast<NMCUSTOMDRAW*>(l),effective_window_theme(inherited_dark(h).value_or(false)));}return 0;
 case WM_DRAWITEM:if(l){auto& a=*reinterpret_cast<DRAWITEMSTRUCT*>(l);int id=static_cast<int>(a.CtlID);if constexpr(K==Kind::Cards){if(id>=first&&id<first+5){draw_profile_tile(a,id-first,s->profile==id-first);return TRUE;}if(id>=second&&id<second+5){draw_module_tile(a,id-second,s->module==id-second);return TRUE;}}if constexpr(K==Kind::Rgb){if(id>=swatch&&id<swatch+20){draw_color_swatch(a,swatch_color(id-swatch),s->colors[color_index(h)]==swatch_color(id-swatch),L"");return TRUE;}}if constexpr(K==Kind::Actions){if(id>=action_first&&id<action_first+12){paint_action_button(a,effective_window_theme(inherited_dark(h).value_or(false)),s->font.get(),static_cast<Action>(id-action_first));return TRUE;}}}break;
 case WM_COMMAND:{int id=LOWORD(w),code=HIWORD(w);if(code==CBN_SELCHANGE||code==LEDO_GDI_SEGMENT_CHANGED){if constexpr(K==Kind::Cards){if(id==fanmode){bool manual=segmented_selection(GetDlgItem(h,fanmode))==2;EnableWindow(GetDlgItem(h,fan1),manual);EnableWindow(GetDlgItem(h,fan2),manual);}}refresh(h);return 0;}if(code!=BN_CLICKED)return 0;
 if constexpr(K==Kind::Cards){if(id>=first&&id<first+5)s->profile=id-first;else if(id>=second&&id<second+5)s->module=id-second;else if(id==expand)sync_expandable(GetDlgItem(h,expand),GetDlgItem(h,panel));}
 else if constexpr(K==Kind::Rgb){int i=color_index(h);if(id==picker){auto color=s->colors[i];if(auto a=choose_color(h,{GetRValue(color),GetGValue(color),GetBValue(color)}))s->colors[i]=RGB(a->r,a->g,a->b);}else if(id>=swatch&&id<swatch+20)s->colors[i]=swatch_color(id-swatch);}
 else if constexpr(K==Kind::Lists){if(id==all)s->selection.toggle_all();else if(id==check1||id==check2)s->selection.toggle(id-check1);else if(id==expand1||id==expand2)s->selection.toggle_expanded(id-expand1);}
 else if constexpr(K==Kind::Desktop){if(id==show_osd)s->toast.show_icon(h,osds[std::clamp(chosen(h,osd),0,12)],draw_osd_surface,std::clamp(chosen(h,osd),0,12),1500);else if(id==text_osd)s->toast.show(h,L"LedoGDIEngine · OSD de texto",1500);else if(id==tray_add){s->tray_active=s->tray.add(h,1,tray_callback,LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101)),L"LedoGDIStudio · prueba");say(h,s->tray_active?L"Icono añadido":L"No se pudo añadir el icono");}else if(id==tray_notice)say(h,s->tray.notify(L"LedoGDIStudio",L"Notificación de prueba")?L"Notificación solicitada a Windows":L"Añada primero el icono");else if(id==tray_remove){s->tray.remove();s->tray_active=false;say(h,L"Icono retirado");}else if(id==frame_id){if(!s->frame||!IsWindow(s->frame->hwnd))s->frame=studio::frame(GetAncestor(h,GA_ROOT));if(s->frame)ShowWindow(s->frame->hwnd,SW_SHOWNORMAL);}}
 else if constexpr(K==Kind::Actions){if(id==disable){s->disabled=toggle_value(GetDlgItem(h,disable));for(int i=0;i<12;++i)EnableWindow(GetDlgItem(h,action_first+i),!s->disabled);}else if(id>=action_first&&id<action_first+12){auto a=static_cast<Action>(id-action_first);say(h,action_spec(a).label);DialogKind k=a==Action::Delete?DialogKind::Error:a==Action::Yes||a==Action::No?DialogKind::Confirmation:DialogKind::Information;show_dialog(GetAncestor(h,GA_ROOT),{action_spec(a).label,L"LedoGDIStudio",L"Demostración sin efectos externos",k});}}
 refresh(h);return 0;}
 case WM_DESTROY:s->toast.close();s->tray.remove();s->tray_active=false;s->frame.reset();return 0;
 }return DefWindowProcW(h,m,w,l);}
}
namespace studio {
PagePtr cards(HWND h){return make_page<State>(h,L"LedoGDI.Studio.Cards",proc<Kind::Cards>,L"Tarjetas");}
PagePtr rgb(HWND h){return make_page<State>(h,L"LedoGDI.Studio.Rgb",proc<Kind::Rgb>,L"Iluminación RGB");}
PagePtr lists(HWND h){return make_page<State>(h,L"LedoGDI.Studio.Lists",proc<Kind::Lists>,L"Listas");}
PagePtr desktop(HWND h){return make_page<State>(h,L"LedoGDI.Studio.Desktop",proc<Kind::Desktop>,L"OSD y bandeja");}
PagePtr actions(HWND h){return make_page<State>(h,L"LedoGDI.Studio.Actions",proc<Kind::Actions>,L"Acciones y diálogos");}
PagePtr telemetry(HWND h){return make_page<State>(h,L"LedoGDI.Studio.Telemetry",proc<Kind::Telemetry>,L"Telemetría gráfica");}
}
