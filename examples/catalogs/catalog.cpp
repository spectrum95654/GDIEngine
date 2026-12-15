#include "../studio/studio.hpp"
#include "LedoGDIPredator.hpp"
#include "LedoGDITheme.hpp"
#include "LedoGDIList.hpp"
#include "LedoGDIColorPicker.hpp"
#include "LedoGDIPredatorStyle.hpp"
#include <algorithm>
#include "LedoGDIAction.hpp"
using namespace ledo_gdi;
namespace {
struct State{bool dark=false;COLORREF ink=RGB(35,35,35);HWND theme{},picker{},sample{},category{};unsigned page=0;};
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 auto s=reinterpret_cast<State*>(GetWindowLongPtrW(h,GWLP_USERDATA));
 if(m==WM_NCCREATE){s=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}
 if(!s)return DefWindowProcW(h,m,w,l);
 if(m==ledo_gdi_theme_changed()&&m){s->dark=w!=0;InvalidateRect(h,nullptr,FALSE);return 0;}
 const auto dpi=GetDpiForWindow(h);auto px=[dpi](int a){return scale(a,dpi?dpi:96);};
 switch(m){
 case WM_CREATE:{s->dark=inherited_dark(h).value_or(false);auto add=[&](int id,const wchar_t* text,int x,int width,DWORD style){if(style==0){auto b=create_action_button(h,id,text);if(b)place(b,px(x),px(8),px(width),px(30));return b;}return CreateWindowW(L"BUTTON",text,WS_VISIBLE|WS_CHILD|WS_TABSTOP|style,px(x),px(8),px(width),px(30),h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);};s->theme=add(1,L"Tema claro / oscuro",8,150,0);s->picker=add(2,L"Elegir color",166,140,0);s->sample=add(3,L"Casilla redondeada",315,175,BS_AUTOCHECKBOX);if(!s->theme||!s->picker||!s->sample)return -1;rounded_checkbox::attach(s->sample);s->category=add(4,L"Categoría siguiente",500,180,0);return s->category?0:-1;}
 case WM_COMMAND:if(HIWORD(w)==BN_CLICKED){if(LOWORD(w)==4){s->page=(s->page+1)%10;InvalidateRect(h,nullptr,FALSE);}if(LOWORD(w)==1){s->dark=!s->dark;set_window_theme(h,s->dark);InvalidateRect(h,nullptr,FALSE);}if(LOWORD(w)==2){if(auto c=choose_color(h,{GetRValue(s->ink),GetGValue(s->ink),GetBValue(s->ink)})){s->ink=RGB(c->r,c->g,c->b);InvalidateRect(h,nullptr,FALSE);}}}return 0;
 case WM_DPICHANGED_AFTERPARENT:case WM_DPICHANGED:{auto r=reinterpret_cast<RECT*>(l);if(m==WM_DPICHANGED&&r)SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);MoveWindow(s->theme,px(8),px(8),px(150),px(30),TRUE);MoveWindow(s->picker,px(166),px(8),px(140),px(30),TRUE);MoveWindow(s->sample,px(315),px(8),px(175),px(30),TRUE);MoveWindow(s->category,px(500),px(8),px(180),px(30),TRUE);InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_SIZE:InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_PAINT:{PaintScope paint(h);auto dc=paint.dc();if(!dc)return 0;RECT r{};GetClientRect(h,&r);auto theme=s->dark?dark_theme():light_theme();DrawContext c(dc,dpi,theme);c.background(paint.dirty());GdiOwner<HFONT> font(create_font(dpi,11,L"Segoe UI"));const wchar_t* categories[]={L"Hardware",L"Acciones",L"Navegación",L"Conectividad",L"Periféricos",L"Gráficos",L"Estados",L"PredatorNative",L"Listas",L"Botones semánticos"};c.text({px(8),px(42),r.right,px(68)},categories[s->page],font.get(),theme.text);
 unsigned ids[128]{},count=0;if(s->page<7){for(unsigned i=0;i<static_cast<unsigned>(Glyph::Count);++i){auto g=static_cast<Glyph>(i);if(basic_glyph_available(g)&&static_cast<unsigned>(glyph_category(g))==s->page)ids[count++]=i;}}else {unsigned n=s->page==7?static_cast<unsigned>(PredatorGlyph::Count):s->page==8?static_cast<unsigned>(ListGlyph::Count):12;for(unsigned i=0;i<n;++i)ids[count++]=i;}
 const int cols=8,rows=std::max(1,static_cast<int>((count+cols-1)/cols)),cw=std::max(1,static_cast<int>(r.right)/cols),ch=std::max(1,(static_cast<int>(r.bottom)-px(72))/rows);for(unsigned j=0;j<count;++j){unsigned i=ids[j];int x=static_cast<int>(j%cols)*cw,y=px(72)+static_cast<int>(j/cols)*ch;int size=std::min({px(34),cw/2,ch/2});if(size<=0)continue;auto ink=s->dark&&s->ink==RGB(35,35,35)?theme.text:s->ink;const wchar_t* name=L"";if(s->page==7){auto g=static_cast<PredatorGlyph>(i);draw_predator(dc,x+cw/2,y+size/2+px(2),size,g,ink,theme.background,75);name=predator_glyph_name(g);}else if(s->page==8){auto g=static_cast<ListGlyph>(i);int left=x+cw/2-size/2,top=y+px(2);draw_list_glyph(dc,g,{left,top,left+size,top+size},ink,theme.background);name=list_glyph_name(g);}else if(s->page==9){auto action=static_cast<Action>(i);GlyphCanvas icon(dc,x+cw/2,y+size/2+px(2),size,ink,theme.background);action_geometry::action_glyph(icon,action_spec(action).icon);name=action_spec(action).label;}else{auto g=static_cast<Glyph>(i);draw(dc,x+cw/2,y+size/2+px(2),size,g,ink,theme.background);name=glyph_name(g);}c.text({x+1,y+size+px(3),x+cw-1,y+ch},name,font.get(),theme.text,DT_CENTER|DT_WORDBREAK|DT_NOPREFIX);}return 0;}
 case WM_ERASEBKGND:return 1;case WM_DESTROY:return 0;
 }return DefWindowProcW(h,m,w,l);
}
}

studio::PagePtr studio::icons(HWND parent){return make_page<State>(parent,L"LedoGDIEngine.Catalog",proc,L"Demostración");}
