#include "studio.hpp"
#include "LedoGDIWidgets.hpp"
#include "LedoGDIScrollBar.hpp"
#include "LedoGDIControls.hpp"
#include "LedoGDIDialog.hpp"
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <cwchar>
#include <windowsx.h>
using namespace ledo_gdi;
namespace {
struct Section {const wchar_t* label;studio::PagePtr(*create)(HWND);int width,height;};
constexpr Section sections[]={{L"Controles",studio::controls,620,620},{L"Tarjetas y extras",studio::extras,690,690},{L"Curvas y matrices",studio::advanced,720,1070},{L"Gráficos",studio::graphs,500,430},{L"Iconos",studio::icons,700,550},{L"Scrollbars",studio::scrollbars,480,320},{L"Rendimiento",studio::diagnostics,540,450}};
constexpr int count=sizeof(sections)/sizeof(sections[0]);
struct State{HWND tabs{},theme{},viewport{};ScrollBar v,h;studio::PagePtr page;int current=-1;bool failed=false,smoke=false;GdiOwner<HFONT> font;};
unsigned dpi(HWND h){auto d=GetDpiForWindow(h);return d?d:96;}
void layout(HWND h,State& s){if(!s.viewport)return;auto d=dpi(h);auto p=[d](int x){return scale(x,d);};RECT r{};GetClientRect(h,&r);int w=std::max(1,static_cast<int>(r.right)),height=std::max(1,static_cast<int>(r.bottom)-p(58));place(s.tabs,p(8),p(8),std::max(1,w-p(125)),p(42));place(s.theme,w-p(112),p(8),p(104),p(42));int minw=s.current>=0?p(sections[s.current].width):1,minh=s.current>=0?p(sections[s.current].height):1,bar=p(14);bool v=minh>height,b=minw>w;if(v)b=minw>std::max(1,w-bar);if(b)v=minh>std::max(1,height-bar);int vw=std::max(1,w-(v?bar:0)),vh=std::max(1,height-(b?bar:0));place(s.viewport,0,p(58),vw,vh);s.v.place(vw,p(58),vh,d);s.h.place(0,p(58)+vh,vw,d);int cw=std::max(minw,vw),ch=std::max(minh,vh);s.v.set_range(ch,vh,p(32));s.h.set_range(cw,vw,p(32));if(s.page)place(s.page->hwnd,-s.h.position(),-s.v.position(),cw,ch);InvalidateRect(h,nullptr,FALSE);}
void fonts(HWND h,State& s){GdiOwner<HFONT> f(create_font(dpi(h),13,L"Segoe UI"));if(f){SendMessageW(s.tabs,WM_SETFONT,reinterpret_cast<WPARAM>(f.get()),TRUE);SendMessageW(s.theme,WM_SETFONT,reinterpret_cast<WPARAM>(f.get()),TRUE);s.font=std::move(f);}}
bool select(HWND h,State& s,int index){if(index<0||index>=count)return false;s.page.reset();s.current=index;s.v.set_position(0);s.h.set_position(0);s.page=sections[index].create(s.viewport);s.failed=!s.page;layout(h,s);if(s.page){ShowWindow(s.page->hwnd,SW_SHOWNA);RedrawWindow(s.page->hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);return true;}return false;}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){auto s=reinterpret_cast<State*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){s=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}if(!s)return DefWindowProcW(h,m,w,l);
 if(m==ledo_gdi_theme_changed()&&m){SetWindowTextW(s->theme,w?L"Tema claro":L"Tema oscuro");InvalidateRect(h,nullptr,FALSE);return 0;}
 switch(m){case WM_CREATE:{const wchar_t* labels[count]{};for(int i=0;i<count;++i)labels[i]=sections[i].label;s->tabs=create_tabs(h,1,labels,count);s->theme=CreateWindowW(L"BUTTON",L"Tema oscuro",WS_CHILD|WS_VISIBLE|WS_TABSTOP,0,0,1,1,h,reinterpret_cast<HMENU>(2),GetModuleHandleW(nullptr),nullptr);s->viewport=CreateWindowExW(WS_EX_CONTROLPARENT,L"STATIC",L"",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,1,1,h,nullptr,GetModuleHandleW(nullptr),nullptr);if(!s->tabs||!s->theme||!s->viewport||!s->v.create(h,3,Axis::Vertical)||!s->h.create(h,4,Axis::Horizontal))return -1;set_tab_layout(s->tabs,false,42);set_window_theme(h,false);fonts(h,*s);return select(h,*s,0)?0:-1;}
 case WM_SIZE:layout(h,*s);return 0;
 case WM_DPICHANGED:{auto r=reinterpret_cast<RECT*>(l);SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);fonts(h,*s);layout(h,*s);return 0;}
 case WM_GETMINMAXINFO:{auto r=reinterpret_cast<MINMAXINFO*>(l);r->ptMinTrackSize={scale(750,dpi(h)),scale(430,dpi(h))};return 0;}
 case WM_COMMAND:if(LOWORD(w)==2&&HIWORD(w)==BN_CLICKED)set_window_theme(h,!inherited_dark(h).value_or(false));return 0;
 case WM_NOTIFY:if(l){auto n=reinterpret_cast<NMHDR*>(l);if(n->hwndFrom==s->tabs&&n->code==TCN_SELCHANGE){if(!select(h,*s,static_cast<int>(SendMessageW(s->tabs,TCM_GETCURSEL,0,0)))&&!s->smoke)show_dialog(h,{L"Error",L"LedoGDIStudio",L"No se pudo crear la página.",DialogKind::Error});}else if(n->code==LEDO_GDI_SCROLL_CHANGED)layout(h,*s);}return 0;
 case WM_MOUSEWHEEL:if(GET_KEYSTATE_WPARAM(w)&MK_SHIFT)s->h.wheel(GET_WHEEL_DELTA_WPARAM(w));else s->v.wheel(GET_WHEEL_DELTA_WPARAM(w));return 0;
 case WM_MOUSEHWHEEL:s->h.wheel(GET_WHEEL_DELTA_WPARAM(w),true);return 0;
 case WM_PAINT:{PaintScope p(h);if(p.dc())fill(p.dc(),p.dirty(),effective_window_theme(inherited_dark(h).value_or(false)).background);return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_DESTROY:s->page.reset();if(!s->smoke)PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,m,w,l);}
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int show){int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(!argv)return 1;bool smoke=argc==2&&wcscmp(argv[1],L"--smoke")==0;if(argc==3&&wcscmp(argv[1],L"--benchmark")==0){std::filesystem::path path(argv[2]);LocalFree(argv);std::ofstream out(path);if(!out)return 4;int code=studio::benchmark(out);out.flush();return out?code:4;}LocalFree(argv);SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);INITCOMMONCONTROLSEX cc{sizeof(cc),ICC_WIN95_CLASSES|ICC_BAR_CLASSES|ICC_LISTVIEW_CLASSES|ICC_TAB_CLASSES};InitCommonControlsEx(&cc);State s;s.smoke=smoke;WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"LedoGDI.Studio";if(!RegisterClassW(&wc))return 1;auto h=CreateWindowW(wc.lpszClassName,L"LedoGDIStudio v0.8.1 x64 — By Abel Elias Ledo Amachi",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1100,800,nullptr,nullptr,inst,&s);if(!h)return 2;if(smoke){bool ok=true;for(int i=0;i<count;++i){ok=select(h,s,i)&&ok;if(s.page)UpdateWindow(s.page->hwnd);set_window_theme(h,(i%2)!=0);}auto f=studio::frame(h);ok=bool(f)&&ok;f.reset();DestroyWindow(h);return ok?0:5;}ShowWindow(h,show);MSG msg{};BOOL result;while((result=GetMessageW(&msg,nullptr,0,0))>0){auto target=msg.hwnd?GetAncestor(msg.hwnd,GA_ROOT):h;if(!target||!IsDialogMessageW(target,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}return result<0?3:static_cast<int>(msg.wParam);}
