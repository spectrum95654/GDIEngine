#pragma once
#include "GDIStudioProject.hpp"

namespace gdi_engine {
// A project stores several independently editable window documents. The active
// index is a UI preference, not the startup window of the generated executable.
struct DesignWindow {
    std::wstring title;
    DesignDocument document;
};

struct DesignWorkspace {
    static constexpr std::size_t max_windows = 16;
    std::vector<DesignWindow> windows;
    std::size_t active = 0;

    bool valid() const noexcept {
        if (windows.empty() || windows.size() > max_windows || active >= windows.size())
            return false;
        for (const auto &w : windows)
            if (w.title.empty() || w.title.size() > 80 || !w.document.valid_all())
                return false;
        return true;
    }

    bool add(std::wstring title, DesignDocument doc = {}) {
        if (windows.size() >= max_windows || title.empty() || title.size() > 80 || !doc.valid_all())
            return false;
        windows.push_back({std::move(title), std::move(doc)});
        active = windows.size() - 1;
        return true;
    }

    bool erase(std::size_t i) {
        if (windows.size() <= 1 || i >= windows.size())
            return false;
        windows.erase(windows.begin() + i);
        if (active > i)
            --active;
        else if (active >= windows.size())
            active = windows.size() - 1;
        return true;
    }
};

inline std::wstring save_design_workspace(const DesignWorkspace &project) {
    if (!project.valid())
        return {};
    std::wostringstream out;
    out.imbue(std::locale::classic());
    out << L"GDI-WORKSPACE 1 " << project.windows.size() << L' ' << project.active << L'\n';
    for (auto &w : project.windows)
        out << std::quoted(w.title) << L' ' << std::quoted(save_design(w.document)) << L'\n';
    return out.str();
}

inline bool load_design_workspace(const std::wstring &source, DesignWorkspace &result) {
    if (source.size() > 4000000)
        return false;
    std::wistringstream in(source);
    in.imbue(std::locale::classic());
    std::wstring magic;
    int version;
    std::size_t count, active;
    if (!(in >> magic >> version >> count >> active) || magic != L"GDI-WORKSPACE" || version != 1 || !count ||
        count > DesignWorkspace::max_windows || active >= count)
        return false;
    DesignWorkspace p;
    for (std::size_t i = 0; i < count; ++i) {
        std::wstring name, doc;
        DesignDocument d;
        if (!(in >> std::quoted(name) >> std::quoted(doc)) || !load_design(doc, d) ||
            !p.add(std::move(name), std::move(d)))
            return false;
    }
    p.active = active;
    in >> std::ws;
    if (!in.eof())
        return false;
    result = std::move(p);
    return true;
}

inline void design_replace_once(std::wstring &text, const std::wstring &from, const std::wstring &to) {
    auto i = text.find(from);
    if (i != std::wstring::npos)
        text.replace(i, from.size(), to);
}

inline std::vector<DesignProjectFile>
export_multiwindow_project(const DesignWorkspace &p, const std::wstring &name = L"GDIApplication") {
    if (!p.valid())
        return {};
    if (p.windows.size() == 1)
        return export_design_project(p.windows[0].document, name);
    auto files = export_design_project(p.windows[0].document, name);
    auto project = design_project_name(name);
    std::wstring declarations, entries, sources;
    for (std::size_t i = 0; i < p.windows.size(); ++i) {
        auto suffix = std::to_wstring(i + 1), ns = L"gdi_window_" + suffix;
        auto parts = export_design_project(p.windows[i].document, name);
        auto code = parts[2].content;
        auto at = code.find(L"using namespace gdi_engine;");
        if (at == std::wstring::npos)
            return {};
        code.insert(at, L"namespace " + ns + L" {\n");
        code += L"\n}\n";
        auto events = parts[3].content;
        design_replace_once(events, L"#include <commctrl.h>", L"");
        auto start = events.find(L"// User code");
        if (start == std::wstring::npos)
            return {};
        events = L"#include <windows.h>\n#include <commctrl.h>\n#include \"WindowHost.hpp\"\nnamespace " +
                 ns + L" {\n" + events.substr(start) + L"\n}\n";
        auto interface_path = L"src/Interface" + suffix + L".cpp",
             event_path = L"src/Events" + suffix + L".cpp";
        sources += L" " + interface_path + L" " + event_path;
        files.push_back({interface_path, std::move(code)});
        files.push_back({event_path, std::move(events)});
        declarations +=
            L"namespace " + ns +
            L" { void build_interface(HWND,HFONT); void layout_interface(HWND,HFONT); bool interface_ready(HWND); void on_command(HWND,unsigned,unsigned,HWND); void on_scroll(HWND,UINT,WPARAM,HWND); LRESULT on_notify(HWND,NMHDR*); }\n";
        auto &w = p.windows[i];
        entries += L" {" + cpp_literal(w.title) + L"," + std::to_wstring(w.document.width) + L"," +
                   std::to_wstring(w.document.height) + L"," + ns + L"::build_interface," + ns +
                   L"::layout_interface," + ns + L"::interface_ready," + ns + L"::on_command," + ns +
                   L"::on_scroll," + ns + L"::on_notify},\n";
    }
    std::wstring main = LR"(#include "GDIWindow.hpp"
#include "GDITheme.hpp"
#include "WindowHost.hpp"
#include "Settings.hpp"
#include <array>
#include <cwchar>
using namespace gdi_engine;
)" + declarations + LR"(
namespace {
struct WindowSpec {const wchar_t* title;int width,height;void(*build)(HWND,HFONT);void(*layout)(HWND,HFONT);bool(*ready)(HWND);void(*command)(HWND,unsigned,unsigned,HWND);void(*scroll)(HWND,UINT,WPARAM,HWND);LRESULT(*notify)(HWND,NMHDR*);};
const WindowSpec specs[]={
)" + entries + LR"(};
constexpr unsigned count=sizeof(specs)/sizeof(specs[0]);
struct WindowState {HWND hwnd{};GdiOwner<HFONT> font;unsigned index=0;};
std::array<WindowState,count> states;unsigned live=0;bool quit_when_empty=false;HINSTANCE instance{};
const wchar_t* window_class=L")" +
                        project + LR"(.Window";
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 auto s=reinterpret_cast<WindowState*>(GetWindowLongPtrW(h,GWLP_USERDATA));
 if(m==WM_NCCREATE){s=static_cast<WindowState*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);if(!s)return FALSE;s->hwnd=h;SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));++live;}
 if(!s)return DefWindowProcW(h,m,w,l);const auto& spec=specs[s->index];
 switch(m){
 case WM_CREATE:set_window_theme(h,read_dark());s->font.reset(create_font(window_dpi(h)));spec.build(h,s->font.get());spec.layout(h,s->font.get());return 0;
 case WM_SIZE:spec.layout(h,nullptr);return 0;
 case WM_DPICHANGED:{auto r=reinterpret_cast<RECT*>(l);SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);auto next=GdiOwner<HFONT>(create_font(window_dpi(h)));if(next){spec.layout(h,next.get());s->font=std::move(next);}return 0;}
 case WM_APP+1:{const bool dark=!inherited_dark(h).value_or(false);if(set_window_theme(h,dark)){write_dark(dark);InvalidateRect(h,nullptr,FALSE);}return 0;}
 case WM_HSCROLL:case WM_VSCROLL:spec.scroll(h,m,w,reinterpret_cast<HWND>(l));return 0;
 case WM_NOTIFY:return spec.notify(h,reinterpret_cast<NMHDR*>(l));
 case WM_COMMAND:spec.command(h,LOWORD(w),HIWORD(w),reinterpret_cast<HWND>(l));return 0;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PaintScope p(h);paint_frame(h,p.dc(),[&](HDC dc){RECT r{};GetClientRect(h,&r);fill(dc,r,theme_for_window(h).background);});return 0;}
 case WM_CTLCOLORSTATIC:{auto dc=reinterpret_cast<HDC>(w);auto t=theme_for_window(h);SetTextColor(dc,t.text);SetBkColor(dc,t.background);SetDCBrushColor(dc,t.background);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
 case WM_NCDESTROY:{const auto r=DefWindowProcW(h,m,w,l);SetWindowLongPtrW(h,GWLP_USERDATA,0);s->hwnd=nullptr;s->font.reset();if(live&&!--live&&quit_when_empty)PostQuitMessage(0);return r;}
 }return DefWindowProcW(h,m,w,l);
}
}
HWND open_design_window(unsigned index,int show){if(index>=count)return nullptr;auto& s=states[index];if(s.hwnd){if(show!=SW_HIDE){ShowWindow(s.hwnd,show);SetForegroundWindow(s.hwnd);}return s.hwnd;}s.index=index;const auto& spec=specs[index];const auto dpi=GetDpiForSystem();RECT r{0,0,scale(spec.width,dpi),scale(spec.height,dpi)};DWORD style=WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN;AdjustWindowRectExForDpi(&r,style,FALSE,0,dpi);auto h=CreateWindowW(window_class,spec.title,style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,&s);if(h&&show!=SW_HIDE)ShowWindow(h,show);return h;}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR args,int show){instance=inst;SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);INITCOMMONCONTROLSEX cc{sizeof(cc),ICC_WIN95_CLASSES|ICC_BAR_CLASSES};InitCommonControlsEx(&cc);WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=proc;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=window_class;if(!RegisterClassW(&wc))return 1;
 if(args&&wcscmp(args,L"--smoke")==0){bool ok=true;for(unsigned i=0;i<count;++i){auto h=open_design_window(i,SW_HIDE);ok=h&&specs[i].ready(h)&&ok;}for(auto& s:states)if(s.hwnd)DestroyWindow(s.hwnd);release_paint_surfaces();return ok?0:4;}
 if(!open_design_window(0,show))return 2;if(args&&wcscmp(args,L"--all-windows")==0)for(unsigned i=1;i<count;++i)open_design_window(i,show);quit_when_empty=true;MSG msg{};BOOL result;while((result=GetMessageW(&msg,nullptr,0,0))>0){auto root=msg.hwnd?GetAncestor(msg.hwnd,GA_ROOT):nullptr;if(msg.message==WM_KEYDOWN&&root&&msg.wParam==VK_F6){SendMessageW(root,WM_APP+1,0,0);continue;}if(msg.message==WM_KEYDOWN&&root&&msg.wParam==VK_F7){for(unsigned i=0;i<count;++i)if(states[i].hwnd==root){open_design_window((i+1)%count);break;}continue;}if(!root||!IsDialogMessageW(root,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}release_paint_surfaces();return result<0?3:static_cast<int>(msg.wParam);
}
)";
    for (auto &f : files) {
        if (f.path == L"CMakeLists.txt") {
            design_replace_once(f.content, L"src/Interface.cpp src/Events.cpp", sources);
            auto at = f.content.find(L"set(GDI_ENGINE_MODULES \"");
            if (at != std::wstring::npos) {
                auto start = at + std::wstring(L"set(GDI_ENGINE_MODULES \"").size();
                auto end = f.content.find(L'\"', start);
                if (end != std::wstring::npos)
                    f.content.replace(start, end - start, L"ALL");
            }
        } else if (f.path == L"src/main.cpp")
            f.content = main;
        else if (f.path == L"design.gdid")
            f.content = save_design_workspace(p);
        else if (f.path == L"README.md")
            f.content +=
                L"\nMulti-window project. F7 opens the next design window. Use --all-windows or open_design_window(index) from EventsN.cpp. Each window has its own InterfaceN.cpp and EventsN.cpp. --smoke validates all windows.\n";
    }
    files.erase(std::remove_if(files.begin(), files.end(),
                               [](const auto &f) {
                                   return f.path == L"src/Interface.cpp" || f.path == L"src/Events.cpp";
                               }),
                files.end());
    files.push_back(
        {L"src/WindowHost.hpp",
         L"#pragma once\n#include <windows.h>\nHWND open_design_window(unsigned index,int show=SW_SHOWNORMAL);\n"});
    return files;
}
}
