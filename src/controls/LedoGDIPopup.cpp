#include "LedoGDIPopup.hpp"
#include "LedoGDIDropdownModel.hpp"
#include "LedoGDIDropdown.hpp"
#include "LedoGDIInteractionModel.hpp"
#include "LedoGDIScrollBar.hpp"
#include "LedoGDIResources.hpp"
#include "LedoGDIActionGeometry.hpp"
#include <windowsx.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <new>
#include <cwchar>
namespace ledo_gdi {
namespace {struct Cascade {HWND windows[8]{};bool cancel=false;};}
static unsigned popup_impl(HWND,const PopupItem*,int,bool,const POINT*,Cascade*,int,const RECT*,PopupItem*) noexcept;
namespace {
constexpr wchar_t menu_class[]=L"LedoGDIEngine.ActionPopup";
constexpr int max_depth=8,max_items=4096;
unsigned dpi_for(HWND h){auto d=GetDpiForWindow(h);return d?d:96;}
LRESULT CALLBACK menu_proc(HWND,UINT,WPARAM,LPARAM);
bool reg(){WNDCLASSW c{};c.lpfnWndProc=menu_proc;c.hInstance=GetModuleHandleW(nullptr);c.hCursor=LoadCursorW(nullptr,IDC_ARROW);c.lpszClassName=menu_class;return RegisterClassW(&c)||GetLastError()==ERROR_CLASS_ALREADY_EXISTS;}
struct Level {const PopupItem* items=nullptr;int count=0,first=0,hot=-1;};
struct Menu {unsigned dpi;Theme theme;GdiOwner<HFONT> font{};ScrollBar scroll{};Level levels[max_depth]{};int depth=0,row=0,rows=0;unsigned result=0;bool done=false;Cascade* cascade=nullptr;int cascade_depth=0;bool opening=false;PopupItem* checklist=nullptr;Level& level(){return levels[depth];}};
bool branch(const PopupItem& a){return a.children&&a.child_count>0;}
// Reject malformed/cyclic trees through a bounded traversal before displaying anything.
bool inspect(const PopupItem* items,int count,int depth,int& budget,int& max_rows,int& width,HDC dc,unsigned dpi){
 if(!items||count<1||depth>=max_depth||count>budget)return false;budget-=count;max_rows=std::max(max_rows,count+(depth?1:0));
 for(int i=0;i<count;++i){const auto& a=items[i];if((a.children==nullptr)!=(a.child_count==0)||a.child_count<0)return false;
  if(dc&&a.text){SIZE z{};GetTextExtentPoint32W(dc,a.text,lstrlenW(a.text),&z);width=std::max(width,static_cast<int>(std::min<LONG>(z.cx,100000))+scale(88,dpi));}
  if(branch(a)&&!inspect(a.children,a.child_count,depth+1,budget,max_rows,width,dc,dpi))return false;
 }return true;
}
int count(Menu& s){return s.level().count+(s.depth?1:0);}
PopupItem item(Menu& s,int i){if(s.depth&&i==0)return {0,L"Volver",true,false,nullptr};return s.level().items[i-(s.depth?1:0)];}
bool valid(Menu& s,int i){if(i<0||i>=count(s))return false;if(s.depth&&i==0)return true;auto a=item(s,i);return a.enabled&&(a.id||branch(a));}
RECT row_rect(HWND h,Menu& s,int row){RECT r{};GetClientRect(h,&r);r.left=3;r.right-=3+(s.scroll.visible()?scale(14,s.dpi):0);r.top=1+row*s.row;r.bottom=r.top+s.row;return r;}
void dirty(HWND h,Menu& s,int index){int row=menu_visible_row(index,s.level().first,s.rows);if(row>=0){auto r=row_rect(h,s,row);InvalidateRect(h,&r,FALSE);}}
void select(HWND h,Menu& s,int i){auto& l=s.level();if(!valid(s,i)||l.hot==i)return;const int old=l.hot,first=l.first;l.hot=i;l.first=s.scroll.hwnd()?s.scroll.set_position(dropdown_reveal(first,i,count(s),s.rows)):0;if(first!=l.first)InvalidateRect(h,nullptr,FALSE);else{dirty(h,s,old);dirty(h,s,i);}}
void step(HWND h,Menu& s,int dir){select(h,s,menu_step(count(s),s.level().hot,dir,[&](int i){return valid(s,i);}));}
void reset_level(HWND h,Menu& s){auto& l=s.level();if(s.scroll.hwnd()){s.scroll.set_range(count(s),s.rows,1);l.first=s.scroll.set_position(l.first);}else l.first=0;InvalidateRect(h,nullptr,FALSE);}
void back(HWND h,Menu& s){if(s.depth){--s.depth;reset_level(h,s);}else s.done=true;}
void activate(HWND h,Menu& s,int i,bool branch_only=false){if(!valid(s,i))return;if(s.depth&&i==0){back(h,s);return;}auto a=item(s,i);if(branch(a)){if(s.cascade){if(s.cascade_depth+1>=max_depth)return;select(h,s,i);auto r=row_rect(h,s,i-s.level().first);MapWindowPoints(h,nullptr,reinterpret_cast<POINT*>(&r),2);RECT parent{};GetWindowRect(h,&parent);r.left=parent.left;r.right=parent.right;s.opening=true;auto result=popup_impl(h,a.children,a.child_count,false,nullptr,s.cascade,s.cascade_depth+1,&r,nullptr);s.opening=false;if(result){s.result=result;s.done=true;}else if(s.cascade->cancel||!IsWindow(h))s.done=true;else{SetActiveWindow(h);SetFocus(h);}return;}if(s.depth+1>=max_depth)return;select(h,s,i);s.levels[++s.depth]={a.children,a.child_count,0,-1};reset_level(h,s);step(h,s,1);}else if(!branch_only){if(s.checklist){s.checklist[i].checked=!s.checklist[i].checked;dirty(h,s,i);}else{s.result=a.id;s.done=true;}}}
void arrow(HDC dc,int x,int y,int size,COLORREF ink,bool left){DcState state(dc);if(!state)return;SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,ink);int d=left?-1:1;POINT p[]={{x-d*size,y-size},{x+d*size,y},{x-d*size,y+size}};Polyline(dc,p,3);}
LRESULT CALLBACK menu_proc(HWND h,UINT m,WPARAM w,LPARAM l){auto s=reinterpret_cast<Menu*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){s=static_cast<Menu*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));return TRUE;}if(!s)return DefWindowProcW(h,m,w,l);
 if(m==ledo_gdi_theme_changed()&&m){s->theme=effective_window_theme(w!=0);auto t=s->theme;t.background=t.surface;s->scroll.set_theme(t);InvalidateRect(h,nullptr,FALSE);return 0;}
 switch(m){case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PaintScope p(h);auto dc=p.dc();if(!dc)return 0;RECT r{};GetClientRect(h,&r);fill(dc,r,s->theme.border);InflateRect(&r,-1,-1);fill(dc,r,s->theme.surface);DrawContext c(dc,s->dpi,s->theme);
  for(int j=0;j<s->rows&&s->level().first+j<count(*s);++j){int i=s->level().first+j;auto b=row_rect(h,*s,j);if(!RectVisible(dc,&b))continue;auto a=item(*s,i);bool is_back=s->depth&&i==0;
   if(!a.id&&!branch(a)&&!is_back){int y=(b.top+b.bottom)/2;fill(dc,{b.left+scale(8,s->dpi),y,b.right-scale(8,s->dpi),y+1},s->theme.border);continue;}
   auto colors=control_colors(s->theme,{!a.enabled,i==s->level().hot,false,false,false});auto paper=colors.paper,ink=colors.ink;if(i==s->level().hot)rounded(dc,b,scale(8,s->dpi),paper,paper);
   int n=scale(16,s->dpi),x=b.left+scale(14,s->dpi),y=(b.top+b.bottom)/2;
   if(is_back)arrow(dc,x,y,scale(4,s->dpi),ink,true);
   if(s->checklist&&!a.checked){RECT box{x-n/2,y-n/2,x+n/2,y+n/2};rounded(dc,box,scale(3,s->dpi),paper,s->theme.border);}if(a.checked){GlyphCanvas icon(dc,x,y,n,ink,paper);action_geometry::action_glyph<action_geometry::ActionIcon::Check>(icon);}
   if(a.icon){int ix=x+scale(22,s->dpi);try{a.icon(dc,{ix-n/2,y-n/2,ix+n/2,y+n/2},ink,paper);}catch(...){}}
   if(branch(a)){arrow(dc,b.right-scale(12,s->dpi),y,scale(4,s->dpi),ink,false);b.right-=scale(22,s->dpi);}b.left+=scale(a.icon?48:28,s->dpi);b.right-=scale(5,s->dpi);c.text(b,a.text,s->font.get(),ink);
  }return 0;}
 case WM_MOUSEMOVE:case WM_LBUTTONUP:{RECT r{};GetClientRect(h,&r);int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);if(x>0&&x<r.right-1-(s->scroll.visible()?scale(14,s->dpi):0)&&y>0&&y<r.bottom-1){int i=s->level().first+(y-1)/s->row;if(valid(*s,i)){if(m==WM_LBUTTONUP)activate(h,*s,i);else select(h,*s,i);}}return 0;}
 case WM_MOUSEWHEEL:if(s->scroll.hwnd())s->scroll.wheel(GET_WHEEL_DELTA_WPARAM(w));return 0;
 case WM_NOTIFY:{auto n=reinterpret_cast<ScrollNotification*>(l);if(n&&n->hdr.hwndFrom==s->scroll.hwnd()&&n->hdr.code==LEDO_GDI_SCROLL_CHANGED){s->level().first=n->position;InvalidateRect(h,nullptr,FALSE);return 0;}break;}
 case WM_GETDLGCODE:return DLGC_WANTALLKEYS;
 case WM_KEYDOWN:switch(w){case VK_ESCAPE:case VK_LEFT:back(h,*s);break;case VK_DOWN:step(h,*s,1);break;case VK_UP:step(h,*s,-1);break;case VK_HOME:select(h,*s,menu_step(count(*s),-1,1,[&](int i){return valid(*s,i);}));break;case VK_END:select(h,*s,menu_step(count(*s),-1,-1,[&](int i){return valid(*s,i);}));break;case VK_RIGHT:activate(h,*s,s->level().hot,true);break;case VK_RETURN:case VK_SPACE:activate(h,*s,s->level().hot);break;}return 0;
 case WM_ACTIVATE:if(LOWORD(w)==WA_INACTIVE&&!s->opening){s->done=true;if(s->cascade){auto target=reinterpret_cast<HWND>(l);bool family=false;for(auto window:s->cascade->windows)if(window&&target==window)family=true;if(!family)s->cascade->cancel=true;}}return 0;case WM_DPICHANGED:case WM_CANCELMODE:case WM_CLOSE:s->done=true;if(s->cascade)s->cascade->cancel=true;return 0;case WM_NCDESTROY:s->done=true;SetWindowLongPtrW(h,GWLP_USERDATA,0);break;}
 return DefWindowProcW(h,m,w,l);}
}
bool is_action_popup(HWND h) noexcept {wchar_t cls[80]{};return h&&GetClassNameW(h,cls,80)&&lstrcmpW(cls,menu_class)==0;}
static unsigned popup_impl(HWND anchor,const PopupItem* items,int n,bool align,const POINT* screen,Cascade* cascade=nullptr,int depth=0,const RECT* lateral=nullptr,PopupItem* checklist=nullptr) noexcept {
 if(!anchor||GetWindowThreadProcessId(anchor,nullptr)!=GetCurrentThreadId()||!items||n<1||n>max_items||!reg())return 0;RECT a{};if(!GetWindowRect(anchor,&a))return 0;if(screen)a={screen->x,screen->y,screen->x,screen->y};MONITORINFO mi{sizeof(mi)};if(!GetMonitorInfoW(screen?MonitorFromPoint(*screen,MONITOR_DEFAULTTONEAREST):MonitorFromWindow(anchor,MONITOR_DEFAULTTONEAREST),&mi))return 0;
 Menu s{dpi_for(anchor),effective_window_theme(inherited_dark(anchor).value_or(false))};s.levels[0]={items,n};s.cascade=cascade;s.cascade_depth=depth;s.checklist=checklist;s.font.reset(create_font(s.dpi,12,L"Segoe UI"));s.row=std::max(1,scale(28,s.dpi));int width=scale(140,s.dpi),max_rows=0,budget=max_items;bool ok=false;auto dc=GetDC(anchor);if(dc){{DcState guard(dc);if(s.font)SelectObject(dc,s.font.get());ok=inspect(items,n,0,budget,max_rows,width,dc,s.dpi);}ReleaseDC(anchor,dc);}else ok=inspect(items,n,0,budget,max_rows,width,nullptr,s.dpi);if(!ok)return 0;
 auto e=lateral?dropdown_extent(n,s.row,mi.rcWork.bottom-mi.rcWork.top,0,16):dropdown_extent(cascade?n:max_rows,s.row,mi.rcWork.bottom-a.bottom,a.top-mi.rcWork.top,16);if(!e.rows)return 0;s.rows=e.rows;width=std::min<int>(width,mi.rcWork.right-mi.rcWork.left);int x=std::clamp<int>(align?a.right-width:a.left,mi.rcWork.left,mi.rcWork.right-width),y=e.above?a.top-e.height:a.bottom;if(lateral){x=lateral->right+width<=mi.rcWork.right?lateral->right:lateral->left-width;x=std::clamp<int>(x,mi.rcWork.left,mi.rcWork.right-width);y=std::clamp<int>(lateral->top,mi.rcWork.top,mi.rcWork.bottom-e.height);}
 auto owner=GetAncestor(anchor,GA_ROOT);auto old_focus=GetFocus();auto h=CreateWindowExW(WS_EX_TOOLWINDOW,menu_class,L"Menu",WS_POPUP|WS_CLIPCHILDREN,x,y,width,e.height,owner,nullptr,GetModuleHandleW(nullptr),&s);if(!h)return 0;if(cascade)cascade->windows[depth]=h;
 if(auto region=CreateRoundRectRgn(0,0,width+1,e.height+1,scale(16,s.dpi),scale(16,s.dpi)))if(!SetWindowRgn(h,region,FALSE))DeleteObject(region);
 if((cascade?n:max_rows)>s.rows){auto t=s.theme;t.background=t.surface;if(!s.scroll.create(h,1,Axis::Vertical,t,false,false)){DestroyWindow(h);if(cascade)cascade->windows[depth]=nullptr;return 0;}s.scroll.place(width-1-scale(14,s.dpi),1,e.height-2,s.dpi);s.scroll.set_range(n,s.rows,1);}
 step(h,s,1);ShowWindow(h,SW_SHOW);SetFocus(h);MSG msg{};while(!s.done&&(!cascade||!cascade->cancel)&&IsWindow(h)&&IsWindow(anchor)){int rc=GetMessageW(&msg,nullptr,0,0);if(rc<=0){if(rc==0)PostQuitMessage(static_cast<int>(msg.wParam));if(cascade)cascade->cancel=true;break;}if((msg.message==WM_LBUTTONDOWN||msg.message==WM_RBUTTONDOWN||msg.message==WM_NCLBUTTONDOWN||msg.message==WM_NCRBUTTONDOWN)&&msg.hwnd!=h&&!IsChild(h,msg.hwnd)){s.done=true;if(cascade){bool family=false;for(auto window:cascade->windows)if(window&&(msg.hwnd==window||IsChild(window,msg.hwnd)))family=true;if(!family)cascade->cancel=true;}break;}TranslateMessage(&msg);DispatchMessageW(&msg);}
 s.opening=true;if(IsWindow(h))DestroyWindow(h);if(cascade)cascade->windows[depth]=nullptr;if(GetActiveWindow()==owner){auto target=IsWindow(old_focus)&&IsWindowEnabled(old_focus)?old_focus:anchor;if(IsWindow(target)&&IsWindowEnabled(target))SetFocus(target);}return s.result;
}
unsigned popup_menu(HWND anchor,const PopupItem* items,int count,bool align) noexcept {return popup_impl(anchor,items,count,align,nullptr);}
unsigned popup_context_menu(HWND anchor,POINT screen,const PopupItem* items,int count) noexcept {return popup_impl(anchor,items,count,false,&screen);}

unsigned popup_cascade(HWND anchor,const PopupItem* items,int count,bool align) noexcept {Cascade cascade;return popup_impl(anchor,items,count,align,nullptr,&cascade);}
unsigned popup_context_cascade(HWND anchor,POINT screen,const PopupItem* items,int count) noexcept {Cascade cascade;return popup_impl(anchor,items,count,false,&screen,&cascade);}
namespace {
constexpr UINT_PTR multi_id=0x5A3;
struct Multi {std::vector<std::wstring> labels;std::vector<unsigned char> checked;bool open=false,hot=false;};
LRESULT CALLBACK multi_proc(HWND,UINT,WPARAM,LPARAM,UINT_PTR,DWORD_PTR);
Multi* multi_state(HWND h){DWORD_PTR p=0;return h&&GetWindowThreadProcessId(h,nullptr)==GetCurrentThreadId()&&GetWindowSubclass(h,multi_proc,multi_id,&p)?reinterpret_cast<Multi*>(p):nullptr;}
int checked_count(const Multi& s){return static_cast<int>(std::count(s.checked.begin(),s.checked.end(),static_cast<unsigned char>(1)));}
void multi_paint(HWND h,HDC dc,Multi& s){if(!dc)return;RECT r{};GetClientRect(h,&r);auto d=dpi_for(h);bool dark=inherited_dark(h).value_or(false);auto t=effective_window_theme(dark);if(t.selected_text==CLR_INVALID)t=dark?dark_theme():dropdown_light_theme();DrawContext c(dc,d,t);c.background(r);bool enabled=IsWindowEnabled(h)!=FALSE;auto colors=control_colors(t,{!enabled,s.hot,s.open,GetFocus()==h,false});rounded(dc,r,scale(22,d),colors.paper,colors.border);wchar_t label[80]{};swprintf_s(label,80,L"%d de %d seleccionadas",checked_count(s),static_cast<int>(s.labels.size()));auto font=reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0));auto text=r;text.left+=scale(10,d);text.right-=scale(24,d);c.text(text,label,font,colors.ink);int x=r.right-scale(14,d),y=(r.top+r.bottom)/2,n=scale(4,d);DcState pen(dc);if(pen){SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,colors.ink);POINT pts[]={{x-n,y-n/2},{x,y+n/2},{x+n,y-n/2}};Polyline(dc,pts,3);}}
void multi_open(HWND h,Multi& s){if(s.open||!IsWindowEnabled(h))return;try{auto labels=s.labels;std::vector<PopupItem> items;items.reserve(labels.size());for(std::size_t i=0;i<labels.size();++i)items.push_back({static_cast<unsigned>(i+1),labels[i].c_str(),true,s.checked[i]!=0});s.open=true;InvalidateRect(h,nullptr,FALSE);popup_impl(h,items.data(),static_cast<int>(items.size()),false,nullptr,nullptr,0,nullptr,items.data());auto current=multi_state(h);if(current!=&s)return;s.open=false;bool changed=false;for(std::size_t i=0;i<items.size();++i){auto v=static_cast<unsigned char>(items[i].checked);if(s.checked[i]!=v){s.checked[i]=v;changed=true;}}InvalidateRect(h,nullptr,FALSE);if(changed)SendMessageW(GetParent(h),WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(h),CBN_SELCHANGE),reinterpret_cast<LPARAM>(h));}catch(...){if(multi_state(h)==&s)s.open=false;}}
LRESULT CALLBACK multi_proc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ref){auto s=reinterpret_cast<Multi*>(ref);switch(m){case WM_NCDESTROY:RemoveWindowSubclass(h,multi_proc,id);delete s;return DefSubclassProc(h,m,w,l);case WM_ERASEBKGND:return 1;case WM_PAINT:{PaintScope p(h);multi_paint(h,p.dc(),*s);return 0;}case WM_PRINTCLIENT:multi_paint(h,reinterpret_cast<HDC>(w),*s);return 0;case WM_LBUTTONDOWN:if(IsWindowEnabled(h)){SetFocus(h);if(multi_state(h)==s)multi_open(h,*s);}return 0;case WM_GETDLGCODE:if(l){auto msg=reinterpret_cast<MSG*>(l);if(msg->wParam==VK_SPACE||msg->wParam==VK_RETURN)return DLGC_WANTMESSAGE;}return DLGC_WANTARROWS;case WM_KEYDOWN:if(w==VK_DOWN||w==VK_SPACE||w==VK_RETURN){multi_open(h,*s);return 0;}break;case WM_MOUSEMOVE:if(!s->hot){s->hot=true;TRACKMOUSEEVENT ev{sizeof(ev),TME_LEAVE,h,0};TrackMouseEvent(&ev);InvalidateRect(h,nullptr,FALSE);}return 0;case WM_MOUSELEAVE:s->hot=false;InvalidateRect(h,nullptr,FALSE);return 0;case WM_SETFOCUS:case WM_KILLFOCUS:case WM_ENABLE:case WM_SETFONT:case WM_DPICHANGED_AFTERPARENT:case WM_SETTINGCHANGE:case WM_SYSCOLORCHANGE:case WM_THEMECHANGED:InvalidateRect(h,nullptr,FALSE);break;default:if(m==ledo_gdi_theme_changed())InvalidateRect(h,nullptr,FALSE);break;}return DefSubclassProc(h,m,w,l);}
}
HWND create_multi_dropdown(HWND p,int id,const wchar_t* const* labels,int count) noexcept {if(!p||id<1||id>65535||GetDlgItem(p,id)||GetWindowThreadProcessId(p,nullptr)!=GetCurrentThreadId()||!labels||count<1||count>4096)return nullptr;auto s=new(std::nothrow) Multi;if(!s)return nullptr;try{s->labels.reserve(count);for(int i=0;i<count;++i)s->labels.emplace_back(labels[i]?labels[i]:L"");s->checked.resize(count);}catch(...){delete s;return nullptr;}auto h=CreateWindowW(L"STATIC",L"Selector múltiple",WS_CHILD|WS_TABSTOP|SS_NOTIFY,0,0,1,1,p,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);if(!h||!SetWindowSubclass(h,multi_proc,multi_id,reinterpret_cast<DWORD_PTR>(s))){delete s;if(h)DestroyWindow(h);return nullptr;}SendMessageW(h,WM_SETFONT,SendMessageW(p,WM_GETFONT,0,0),FALSE);ShowWindow(h,SW_SHOWNA);return h;}
bool multi_dropdown_set(HWND h,int index,bool checked) noexcept {auto s=multi_state(h);if(!s||s->open||index<0||index>=static_cast<int>(s->checked.size()))return false;s->checked[index]=checked;InvalidateRect(h,nullptr,FALSE);return true;}
bool multi_dropdown_get(HWND h,int index) noexcept {auto s=multi_state(h);return s&&index>=0&&index<static_cast<int>(s->checked.size())&&s->checked[index];}
int multi_dropdown_count(HWND h) noexcept {auto s=multi_state(h);return s?checked_count(*s):-1;}
int popup_choose_option(HWND h,POINT pt,const wchar_t* const* labels,int count,int selected) noexcept {if(!labels||count<1||count>4096)return -1;try{std::vector<std::wstring> copies;copies.reserve(count);for(int i=0;i<count;++i)copies.emplace_back(labels[i]?labels[i]:L"");std::vector<PopupItem> items;items.reserve(count);for(int i=0;i<count;++i)items.push_back({static_cast<unsigned>(i+1),copies[i].c_str(),true,i==selected});auto id=popup_context_menu(h,pt,items.data(),count);return id?static_cast<int>(id)-1:-1;}catch(...){return -1;}}
}
