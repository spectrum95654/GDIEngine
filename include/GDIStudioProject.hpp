#pragma once
#include "GDIStudioModel.hpp"

namespace gdi_engine {
struct DesignProjectFile {
    std::wstring path, content;
};

// External checkout by design: no network fetch and no duplicated engine tree.
inline std::wstring design_project_name(const std::wstring &source) {
    std::wstring name;
    for (auto c : source) {
        if (name.size() >= 48)
            break;
        bool valid =
            (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') || c == L'_';
        name += valid ? c : L'_';
    }
    if (name.empty())
        return L"GDIApplication";
    if (name[0] >= L'0' && name[0] <= L'9')
        name = L"GDI_" + name;
    std::wstring upper = name;
    for (auto &c : upper)
        if (c >= L'a' && c <= L'z')
            c -= L'a' - L'A';
    if (upper == L"CON" || upper == L"PRN" || upper == L"AUX" || upper == L"NUL" ||
        (upper.size() == 4 && (upper.substr(0, 3) == L"COM" || upper.substr(0, 3) == L"LPT") &&
         upper[3] >= L'1' && upper[3] <= L'9'))
        name = L"GDI_" + name;
    return name;
}

inline std::vector<DesignProjectFile> export_design_project(const DesignDocument &d,
                                                            const std::wstring &name = L"GDIApplication") {
    std::wstring modules = L"window";
    auto add = [&](const wchar_t *m) {
        std::wstring key = L";" + std::wstring(m) + L";";
        if ((L";" + modules + L";").find(key) == std::wstring::npos)
            modules += L";" + std::wstring(m);
    };
    for (auto &n : d.nodes) {
        if (n.kind >= 14) {
            modules = L"ALL";
            break;
        }
        switch (n.kind) {
        case 0:
            add(L"action_buttons");
            break;
        case 1:
        case 2:
        case 9:
            add(L"controls");
            break;
        case 4:
        case 7:
            add(L"widgets");
            break;
        case 3:
        case 12:
        case 13:
            add(L"input");
            if (n.kind == 12 || n.kind == 13)
                add(L"composite");
            break;
        case 6:
        case 10:
            add(L"controls");
            break;
        case 8:
        case 11:
            add(L"dropdown");
            if (n.kind == 11)
                add(L"controls");
            break;
        default:
            break;
        }
    }
    // Composite basic factories are in controls/input/composite; keep their dependencies explicit.
    if (modules != L"ALL")
        for (auto &n : d.nodes)
            if (n.kind == 6 || n.kind == 9 || n.kind == 10 || n.kind == 11 || n.kind == 12 || n.kind == 13) {
                add(L"composite");
                add(L"controls");
                add(L"input");
            }
    std::wstring cmake = LR"(cmake_minimum_required(VERSION 3.21)
project(GDIApplication LANGUAGES CXX RC)
set(GDI_ENGINE_SOURCE "" CACHE PATH "GDIEngine source directory")
if(NOT EXISTS "${GDI_ENGINE_SOURCE}/CMakeLists.txt")
  message(FATAL_ERROR "Set GDI_ENGINE_SOURCE to a GDIEngine source checkout")
endif()
set(GDI_ENGINE_BUILD_STUDIO OFF CACHE BOOL "" FORCE)
set(GDI_ENGINE_TESTS OFF CACHE BOOL "" FORCE)
set(GDI_ENGINE_QUICK_TESTS OFF CACHE BOOL "" FORCE)
set(GDI_ENGINE_MODULES ")" +
                         modules + LR"(" CACHE STRING "Engine modules")
add_subdirectory("${GDI_ENGINE_SOURCE}" engine)
add_executable(GDIApplication WIN32 src/main.cpp src/Interface.cpp src/Events.cpp src/Settings.cpp resources/app.rc)
target_link_libraries(GDIApplication PRIVATE GDIEngine comctl32)
target_include_directories(GDIApplication PRIVATE resources)
target_link_options(GDIApplication PRIVATE /MANIFEST:NO)
target_compile_features(GDIApplication PRIVATE cxx_std_17)
target_compile_options(GDIApplication PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/utf-8> $<$<COMPILE_LANGUAGE:CXX>:/EHsc>)
set_property(TARGET GDIApplication PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
)";
    std::wstring main = LR"(#include "GDIWindow.hpp"
#include "GDITheme.hpp"
#include "GDIResources.hpp"
#include <cwchar>
#include "Settings.hpp"
using namespace gdi_engine;
void build_interface(HWND,HFONT);
void on_command(HWND,unsigned,unsigned,HWND);
void on_scroll(HWND,UINT,WPARAM,HWND);
LRESULT on_notify(HWND,NMHDR*);
void layout_interface(HWND,HFONT);
bool interface_ready(HWND);
namespace { GdiOwner<HFONT> font;
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_CREATE: set_window_theme(h,read_dark());font=GdiOwner<HFONT>(create_font(window_dpi(h)));build_interface(h,font.get());layout_interface(h,font.get());return 0;
 case WM_SIZE:layout_interface(h,nullptr);return 0;
 case WM_DPICHANGED:{auto r=reinterpret_cast<RECT*>(l);SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);auto next=GdiOwner<HFONT>(create_font(window_dpi(h)));if(next){layout_interface(h,next.get());font=std::move(next);}else layout_interface(h,font.get());return 0;}
 case WM_APP+1:{bool dark=!inherited_dark(h).value_or(false);if(set_window_theme(h,dark)){write_dark(dark);InvalidateRect(h,nullptr,FALSE);}return 0;}
 case WM_HSCROLL:case WM_VSCROLL:on_scroll(h,m,w,reinterpret_cast<HWND>(l));return 0;
 case WM_NOTIFY:return on_notify(h,reinterpret_cast<NMHDR*>(l));
 case WM_COMMAND:on_command(h,LOWORD(w),HIWORD(w),reinterpret_cast<HWND>(l));return 0;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PaintScope p(h);paint_frame(h,p.dc(),[&](HDC dc){RECT r{};GetClientRect(h,&r);fill(dc,r,theme_for_window(h).background);});return 0;}
 case WM_CTLCOLORSTATIC:{auto dc=reinterpret_cast<HDC>(w);auto t=theme_for_window(h);SetTextColor(dc,t.text);SetBkColor(dc,t.background);SetDCBrushColor(dc,t.background);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,m,w,l);
}}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int show){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 INITCOMMONCONTROLSEX cc{sizeof(cc),ICC_WIN95_CLASSES|ICC_BAR_CLASSES};InitCommonControlsEx(&cc);
 WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=proc;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"GDIApplication";
 if(!RegisterClassW(&wc))return 1;
 const UINT dpi=GetDpiForSystem();RECT r{0,0,scale()" +
                        std::to_wstring(d.width) + LR"(,dpi),scale()" + std::to_wstring(d.height) +
                        LR"(,dpi)};DWORD style=WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN;
 AdjustWindowRectExForDpi(&r,style,FALSE,0,dpi);
 HWND h=CreateWindowW(wc.lpszClassName,L"GDIApplication",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);if(!h)return 2;
 if(args&&wcscmp(args,L"--smoke")==0){bool ok=interface_ready(h);DestroyWindow(h);font.reset();release_paint_surfaces();return ok?0:4;}
 ShowWindow(h,show);MSG msg{};BOOL result;while((result=GetMessageW(&msg,nullptr,0,0))>0){if(msg.message==WM_KEYDOWN&&msg.wParam==VK_F6){SendMessageW(h,WM_APP+1,0,0);continue;}if(!IsDialogMessageW(h,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}font.reset();release_paint_surfaces();return result<0?3:static_cast<int>(msg.wParam);
}
)";
    std::wstring events =
        L"#include <windows.h>\n// User code: preserve this file when regenerating Interface.cpp.\nvoid on_command(HWND parent,unsigned id,unsigned notification,HWND control){\n (void)parent;(void)notification;(void)control;\n switch(id){\n";
    for (auto &n : d.nodes)
        events += L" case " + std::to_wstring(n.id) + L": break; // Add application logic here.\n";
    events +=
        L" default:break;\n }\n}\n#include <commctrl.h>\nLRESULT on_notify(HWND parent,NMHDR* event){(void)parent;(void)event;return 0;}\nvoid on_scroll(HWND parent,UINT message,WPARAM detail,HWND control){(void)parent;(void)message;(void)detail;(void)control;}\n";
    auto interface_code = export_design_cpp(d);
    // Root and nested HWND lookups share the same stable preorder as creation.
    auto emit_lookup = [&](std::wstring &code, const DesignNode &n) {
        auto id = std::to_wstring(n.id);
        code += L" HWND parent_" + id + L"=" +
                (n.parent ? L"studio_container_content(node_" + std::to_wstring(n.parent) + L"," +
                                std::to_wstring(n.slot) + L")"
                          : L"parent") +
                L"; HWND node_" + id + L"=parent_" + id + L"?GetDlgItem(parent_" + id + L"," + id +
                L"):nullptr;\n";
    };
    interface_code +=
        L"\nvoid layout_interface(HWND parent, HFONT font) {\n const auto dpi=window_dpi(parent);\n LiveLayoutScope live;\n";
    for (auto node : d.ordered()) {
        const auto &n = *node;
        emit_lookup(interface_code, n);
        auto id = std::to_wstring(n.id);
        auto b = n.bounds, base = d.extent(n.parent, n.slot);
        interface_code += L" if(node_" + id + L"){ if(font) SendMessageW(node_" + id +
                          L",WM_SETFONT,(WPARAM)font,TRUE); RECT r{};GetClientRect(parent_" + id +
                          L",&r); Box base{0,0,scale(" + std::to_wstring(base.width) + L",dpi),scale(" +
                          std::to_wstring(base.height) +
                          L",dpi)},current{0,0,int(r.right),int(r.bottom)}; auto b=anchored_layout({scale(" +
                          std::to_wstring(b.x) + L",dpi),scale(" + std::to_wstring(b.y) + L",dpi),scale(" +
                          std::to_wstring(b.width) + L",dpi),scale(" + std::to_wstring(b.height) +
                          L",dpi)},base,current," + std::to_wstring(n.anchors) + L"); place(node_" + id +
                          L",b.x,b.y,b.width,b.height); }\n";
    }
    interface_code += L"}\nbool interface_ready(HWND parent){\n";
    for (auto node : d.ordered()) {
        emit_lookup(interface_code, *node);
        interface_code += L" if(!node_" + std::to_wstring(node->id) + L")return false;\n";
    }
    interface_code += L" return true;\n}\n";
    std::vector<DesignProjectFile> files = {
        {L"CMakeLists.txt", cmake},
        {L"src/main.cpp", main},
        {L"src/Interface.cpp", interface_code},
        {L"src/Events.cpp", events},
        {L"resources/app.rc", L"1 24 \"app.manifest\"\n"},
        {L"resources/app.manifest", LR"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0"><assemblyIdentity version="1.0.0.0" processorArchitecture="amd64" name="GDIApplication" type="win32"/><trustInfo xmlns="urn:schemas-microsoft-com:asm.v3"><security><requestedPrivileges><requestedExecutionLevel level="asInvoker" uiAccess="false"/></requestedPrivileges></security></trustInfo><dependency><dependentAssembly><assemblyIdentity type="win32" name="Microsoft.Windows.Common-Controls" version="6.0.0.0" processorArchitecture="amd64" publicKeyToken="6595b64144ccf1df" language="*"/></dependentAssembly></dependency></assembly>
)"},
        {L".github/workflows/build.yml", LR"(name: GDIApplication x64
on: [push, pull_request, workflow_dispatch]
jobs:
  build:
    runs-on: windows-2022
    steps:
      - uses: actions/checkout@v4
        with:
          submodules: recursive
      - run: cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGDI_ENGINE_SOURCE=GDIEngine
      - run: cmake --build build --config Release --parallel 2
      - uses: actions/upload-artifact@v4
        with:
          name: GDIApplication-x64
          path: build/Release/GDIApplication.exe
)"},
        {L"README.md",
         L"# GDIApplication\nGenerated by GDIStudio. Supply GDIEngine v0.9.24 as a checkout in GDIEngine/ (or pass an absolute GDI_ENGINE_SOURCE path). CI requires that checkout as a committed submodule or vendored source.\n\ncmake -S . -B build -G \"Visual Studio 17 2022\" -A x64 -DGDI_ENGINE_SOURCE=GDIEngine\n\ncmake --build build --config Release\n\nEdit Events.cpp for application logic. F6 switches the theme; its setting is stored under %LOCALAPPDATA%/GDIEngineApps/GDIApplication/settings.ini. Advanced components currently use sample data. Resizable logical window using the engine anchor model and per-monitor DPI relayout; no automatic hardware integration.\n"},
        {L"design.gdid", save_design(d)},
        {L"src/Settings.hpp",
         L"#pragma once\nbool read_dark() noexcept;\nbool write_dark(bool dark) noexcept;\n"},
        {L"src/Settings.cpp", LR"(#include "Settings.hpp"
#include <windows.h>
#include <filesystem>
#include <string>
namespace {
std::filesystem::path settings_path(){
 DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",nullptr,0);if(!length||length>32768)return {};
 std::wstring root(length,L'\0');DWORD count=GetEnvironmentVariableW(L"LOCALAPPDATA",root.data(),length);if(!count||count>=length)return {};root.resize(count);
 return std::filesystem::path(root)/L"GDIEngineApps"/L"GDIApplication"/L"settings.ini";
}}
bool read_dark() noexcept {try{auto p=settings_path();return !p.empty()&&GetPrivateProfileIntW(L"UI",L"Dark",0,p.c_str())!=0;}catch(...){return false;}}
bool write_dark(bool dark) noexcept {try{auto p=settings_path();if(p.empty())return false;std::filesystem::create_directories(p.parent_path());return WritePrivateProfileStringW(L"UI",L"Dark",dark?L"1":L"0",p.c_str())!=FALSE;}catch(...){return false;}}
)"}};
    auto project = design_project_name(name);
    if (project != L"GDIApplication") {
        for (auto &f : files) {
            if (f.path == L"design.gdid" || f.path == L"src/Interface.cpp" || f.path == L"src/Events.cpp")
                continue;
            std::size_t at = 0;
            while ((at = f.content.find(L"GDIApplication", at)) != std::wstring::npos) {
                f.content.replace(at, 14, project);
                at += project.size();
            }
        }
    }
    return files;
}
}
