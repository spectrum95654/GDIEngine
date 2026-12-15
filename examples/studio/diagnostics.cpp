#include "studio.hpp"
#include "LedoGDITheme.hpp"
#include <psapi.h>
#include <sstream>
#include <cwchar>
using namespace ledo_gdi;
namespace {
struct State{HWND report{},measure{},run{};};
void layout(HWND h,State& s){auto d=GetDpiForWindow(h);auto p=[d](int x){return scale(x,d);};RECT r{};GetClientRect(h,&r);place(s.measure,p(12),p(12),p(200),p(34));place(s.run,p(220),p(12),p(260),p(34));place(s.report,p(12),p(58),std::max(1,static_cast<int>(r.right)-p(24)),std::max(1,static_cast<int>(r.bottom)-p(70)));}
void snapshot(State& s){PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);auto proc=GetCurrentProcess();wchar_t text[512]{};if(GetProcessMemoryInfo(proc,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof(m)))swprintf_s(text,512,L"Proceso Studio (no un consumidor mínimo)\r\nWorking set: %llu KiB\r\nMemoria privada: %llu KiB\r\nGDI: %lu\r\nUSER: %lu\r\n",static_cast<unsigned long long>(m.WorkingSetSize/1024),static_cast<unsigned long long>(m.PrivateUsage/1024),GetGuiResources(proc,GR_GDIOBJECTS),GetGuiResources(proc,GR_USEROBJECTS));else wcscpy_s(text,512,L"Error leyendo memoria");SetWindowTextW(s.report,text);}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){auto s=reinterpret_cast<State*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){s=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}if(!s)return DefWindowProcW(h,m,w,l);switch(m){case WM_CREATE:{auto add=[&](int id,const wchar_t* cls,const wchar_t* title,DWORD style){return CreateWindowW(cls,title,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,0,0,1,1,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);};s->measure=add(1,L"BUTTON",L"Medir recursos",BS_PUSHBUTTON);s->run=add(2,L"BUTTON",L"Ejecutar benchmark (CSV)",BS_PUSHBUTTON);s->report=add(3,L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|ES_AUTOHSCROLL|WS_BORDER);if(!s->measure||!s->run||!s->report)return -1;layout(h,*s);snapshot(*s);return 0;}
 case WM_SIZE:layout(h,*s);return 0;case WM_DPICHANGED_AFTERPARENT:layout(h,*s);return 0;
 case WM_COMMAND:if(HIWORD(w)==BN_CLICKED){if(LOWORD(w)==1)snapshot(*s);else if(LOWORD(w)==2){SetWindowTextW(s->report,L"Ejecutando prueba bajo demanda...");UpdateWindow(s->report);EnableWindow(s->run,FALSE);std::ostringstream out;int code=studio::benchmark(out);auto result=out.str();std::wstring text;for(char c:result){if(c=='\n')text+=L'\r';text+=static_cast<wchar_t>(static_cast<unsigned char>(c));}if(code)text+=L"\r\nERROR: benchmark incompleto.";SetWindowTextW(s->report,text.c_str());EnableWindow(s->run,TRUE);}}return 0;
 case WM_PAINT:{PaintScope p(h);if(p.dc())fill(p.dc(),p.dirty(),effective_window_theme(inherited_dark(h).value_or(false)).background);return 0;}case WM_ERASEBKGND:return 1;}return DefWindowProcW(h,m,w,l);}
}
studio::PagePtr studio::diagnostics(HWND parent){return make_page<State>(parent,L"LedoGDI.Studio.Diagnostics",proc,L"Rendimiento");}
