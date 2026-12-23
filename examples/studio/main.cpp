#include "studio.hpp"
#include "GDIWidgets.hpp"
#include "GDIScrollBar.hpp"
#include "GDIControls.hpp"
#include "GDIInput.hpp"
#include "GDIDialog.hpp"
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <cwchar>
#include <windowsx.h>
using namespace gdi_engine;
#include "GDIWindow.hpp"
#include "GDIToast.hpp"
#include "GDIList.hpp"
#include <array>

namespace {
struct Section {
    const wchar_t *label;
    studio::PagePtr (*create)(HWND);
    int width, height;
    int top_trim = 4;
};

constexpr Section sections[] = {{L"Catálogo completo", studio::catalog, 800, 918, 0},
                                {L"Editor de temas", studio::themes, 720, 460, 0},
                                {L"Controles", studio::controls, 620, 620},
                                {L"Progreso y variantes", studio::progress, 690, 780},
                                {L"Tarjetas y extras", studio::extras, 690, 690},
                                {L"Tarjetas originales", studio::cards, 720, 1020},
                                {L"Curvas y matrices", studio::advanced, 720, 1595},
                                {L"Gráficos e históricos", studio::graphs, 618, 600},
                                {L"Telemetría gráfica", studio::telemetry, 720, 585},
                                {L"Iluminación RGB", studio::rgb, 720, 635},
                                {L"Listas originales", studio::lists, 720, 570},
                                {L"Acciones y diálogos", studio::actions, 720, 530},
                                {L"OSD y bandeja", studio::desktop, 720, 1180},
                                {L"Iconos", studio::icons, 700, 580},
                                {L"Scrollbars", studio::scrollbars, 480, 320, 2},
                                {L"Rendimiento", studio::diagnostics, 540, 450},
                                {L"Componentes v0.9", studio::next_generation, 800, 1420},
                                {L"Diseñador visual", studio::designer, 1060, 720},
                                {L"Asistencia visual C++", studio::source_editor, 1320, 820, 0}};
constexpr int count = sizeof(sections) / sizeof(sections[0]), nav_id = 100, compact_id = 1, theme_id = 2,
              about_id = 5;

struct State {
    WindowHeader header;
    FloatingNotice about;
    HWND compact{}, viewport{};
    std::array<HWND, count> nav{};
    ScrollBar v, h;
    studio::PagePtr page;
    int current = -1;
    bool smoke = false, live_resize = false, resize_changed = false;
    WPARAM size_kind = SIZE_RESTORED;
    GdiOwner<HFONT> font;
    UINT taskbar_message = 0;
};

unsigned dpi(HWND h) {
    auto d = GetDpiForWindow(h);
    return d ? d : 96;
}

void about_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, void *) {
    draw_list_glyph(dc, ListGlyph::Info, r, ink, paper);
}

void theme_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, void *context) {
    auto h = static_cast<HWND>(context);
    draw_list_glyph(dc, inherited_dark(h).value_or(false) ? ListGlyph::Sun : ListGlyph::Moon, r, ink, paper);
}

// Compact only Studio's outer spacing; page-local drawing and control sizes stay intact.
int page_top_trim(const State &s, unsigned d) {
    return s.current >= 0 ? scale(sections[s.current].top_trim, d) : 0;
}

void layout(HWND h, State &s) {
    if (!s.viewport)
        return;
    LiveLayoutScope resize(s.live_resize);
    auto d = dpi(h);
    auto p = [d](int x) { return scale(x, d); };
    RECT r{};
    GetClientRect(h, &r);
    int w = std::max(1, static_cast<int>(r.right)), ht = std::max(1, static_cast<int>(r.bottom));
    s.header.place(w, d);
    int top = s.header.content_top();
    bool side = w >= p(900) && ht - top >= p(count * 34 + 16);
    int left = side ? p(188) : 0;
    // The navigation buttons are independent siblings. Move/show them in one
    // batch; the viewport and page are placed separately so dependent layouts
    // always see their actual new size in WM_SIZE.
    const HWND focused = GetFocus();
    bool nav_focused = false;
    for (auto item : s.nav)
        if (item == focused)
            nav_focused = true;
    ChildLayoutBatch nav(h);
    for (int i = 0; i < count; ++i) {
        if (side)
            nav.set(s.nav[i], p(8), top + p(i * 34), p(172), p(31));
        else
            nav.hide(s.nav[i]);
    }
    if (side)
        nav.hide(s.compact);
    else
        nav.set(s.compact, p(8), top, std::max(1, w - p(16)), p(32));
    nav.commit();
    if (side && focused == s.compact && s.current >= 0)
        SetFocus(s.nav[s.current]);
    else if (!side && nav_focused)
        SetFocus(s.compact);
    if (!side)
        top += p(34);
    const int trim = page_top_trim(s, d);
    int width = std::max(1, w - left), height = std::max(1, ht - top),
        minw = s.current >= 0 ? p(sections[s.current].width) : 1;
    // The trimmed band is known empty at the top of each demo. Exclude it from
    // scroll extents but retain it in the page's own coordinate system.
    int minh = s.current >= 0 ? std::max(1, p(sections[s.current].height) - trim) : 1, bar = p(14);
    bool v = minh > height, b = minw > width;
    if (v)
        b = minw > std::max(1, width - bar);
    if (b)
        v = minh > std::max(1, height - bar);
    int vw = std::max(1, width - (v ? bar : 0)), vh = std::max(1, height - (b ? bar : 0));
    place(s.viewport, left, top, vw, vh);
    s.v.place(left + vw, top, vh, d);
    s.h.place(left, top + vh, vw, d);
    int cw = std::max(minw, vw), ch = std::max(minh, vh);
    s.v.set_range(ch, vh, p(32));
    s.h.set_range(cw, vw, p(32));
    if (s.page)
        place(s.page->hwnd, -s.h.position(), -trim - s.v.position(), cw, ch + trim);
    // Child positioning invalidates newly exposed parent regions automatically.
    if (!s.live_resize)
        InvalidateRect(h, nullptr, FALSE);
}

void fonts(HWND h, State &s) {
    GdiOwner<HFONT> f(create_font(dpi(h), standard_visual_metrics.text_size, default_font_face));
    if (f) {
        for (auto a : s.nav)
            SendMessageW(a, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), TRUE);
        SendMessageW(s.compact, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), TRUE);
        s.font = std::move(f);
    }
}

bool select(HWND h, State &s, int index) {
    if (index < 0 || index >= count)
        return false;
    int old = s.current;
    s.page.reset();
    s.current = index;
    s.v.set_position(0);
    s.h.set_position(0);
    s.page = sections[index].create(s.viewport);
    set_dropdown(s.compact, index);
    if (old >= 0)
        InvalidateRect(s.nav[old], nullptr, FALSE);
    InvalidateRect(s.nav[index], nullptr, FALSE);
    layout(h, s);
    if (s.page) {
        ShowWindow(s.page->hwnd, SW_SHOWNA);
        RedrawWindow(s.page->hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
        return true;
    }
    return false;
}

LRESULT CALLBACK viewport_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_PAINT) {
        PaintScope p(h);
        if (p.dc())
            fill(p.dc(), p.dirty(), theme_for_window(h).background);
        return 0;
    }
    if (m == gdi_engine_theme_changed() && m) {
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

HWND make_viewport(HWND parent) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = viewport_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"GDI.Studio.Viewport";
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;
    return CreateWindowExW(WS_EX_CONTROLPARENT, wc.lpszClassName, L"",
                           WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 1, 1, parent,
                           nullptr, wc.hInstance, nullptr);
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    LRESULT result = 0;
    if (window_frame_message(h, m, w, l, result))
        return result;
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    if (s->taskbar_message && m == s->taskbar_message && s->page) {
        SendMessageW(s->page->hwnd, m, w, l);
        return 0;
    }
    if (m == gdi_engine_theme_changed() && m) {
        s->header.set_dark(w != 0);
        apply_window_frame(h, w != 0);
        for (auto a : s->nav)
            if (a)
                InvalidateRect(a, nullptr, FALSE);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    switch (m) {
    case WM_CREATE: {
        HeaderButton buttons[] = {{about_id, L"Acerca de", HeaderCommand::Action, about_icon},
                                  {theme_id, L"Cambiar tema", HeaderCommand::Action, theme_icon, h},
                                  {0, L"Minimizar", HeaderCommand::Minimize},
                                  {0, L"Maximizar / restaurar", HeaderCommand::MaximizeRestore},
                                  {0, L"Cerrar", HeaderCommand::Close}};
        if (!s->header.create(h, {L"GDIStudio v0.9.24 x64", L"",
                                  LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101)), false, buttons,
                                  5}))
            return -1;
        const wchar_t *labels[count]{};
        for (int i = 0; i < count; ++i) {
            labels[i] = sections[i].label;
            s->nav[i] = CreateWindowW(L"BUTTON", labels[i], WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 1, 1,
                                      h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(nav_id + i)),
                                      GetModuleHandleW(nullptr), nullptr);
            if (!s->nav[i])
                return -1;
        }
        s->compact = create_dropdown(h, compact_id, labels, count, 0);
        s->viewport = make_viewport(h);
        if (!s->compact || !s->viewport || !s->v.create(h, 3, Axis::Vertical) ||
            !s->h.create(h, 4, Axis::Horizontal))
            return -1;
        s->taskbar_message = RegisterWindowMessageW(L"TaskbarCreated");
        set_window_theme(h, false);
        apply_window_frame(h, false);
        fonts(h, *s);
        return select(h, *s, 0) ? 0 : -1;
    }
    case WM_MOVE:
        if (s->about.visible())
            s->about.close();
        break;
    case WM_ENTERSIZEMOVE:
        s->live_resize = true;
        s->resize_changed = false;
        return 0;
    case WM_SIZE:
        if (s->about.visible())
            s->about.close();
        if (w != SIZE_MINIMIZED) {
            if (s->live_resize)
                s->resize_changed = true;
            layout(h, *s);
        }
        if (s->size_kind != w) {
            s->size_kind = w;
            s->header.invalidate_button(3);
        }
        return 0;
    case WM_EXITSIZEMOVE:
        if (s->live_resize) {
            s->live_resize = false;
            if (s->resize_changed && !IsIconic(h)) {
                layout(h, *s);
                RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_NOERASE);
            }
        }
        return 0;
    case WM_DPICHANGED: {
        auto r = reinterpret_cast<RECT *>(l);
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        fonts(h, *s);
        layout(h, *s);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto r = reinterpret_cast<MINMAXINFO *>(l);
        r->ptMinTrackSize = {scale(520, dpi(h)), scale(350, dpi(h))};
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(w), code = HIWORD(w);
        if (id == about_id && code == BN_CLICKED) {
            if (s->about.visible())
                s->about.close();
            else {
                FloatingNoticeConfig cfg;
                cfg.title = L"Acerca de GDIStudio";
                cfg.message =
                    L"GDIStudio v0.9.24 x64\nBy Abel Elias Ledo Amachi\nC++ / Win32 · GDI + GlyphCanvas\nEnlace estático · Portable";
                cfg.position = NoticePosition::Anchored;
                cfg.anchor = s->header.button(0);
                cfg.icon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101));
                cfg.duration_ms = 0;
                cfg.auto_width = true;
                cfg.auto_height = true;
                s->about.show(h, cfg);
            }
        } else if (id == theme_id && code == BN_CLICKED) {
            if (set_window_theme(h, !inherited_dark(h).value_or(false)))
                s->header.set_status(NoticeKind::Success, L"Tema aplicado");
        } else {
            int index = -1;
            if (id == compact_id && code == CBN_SELCHANGE)
                index = dropdown_value(s->compact);
            else if (id >= nav_id && id < nav_id + count && code == BN_CLICKED)
                index = id - nav_id;
            if (index >= 0 && index != s->current) {
                if (s->page && sections[s->current].create == studio::source_editor &&
                    !studio::source_can_leave(s->page->hwnd)) {
                    set_dropdown(s->compact, s->current);
                    return 0;
                }
                if (!select(h, *s, index) && !s->smoke)
                    show_dialog(h,
                                {L"Error", L"GDIStudio", L"No se pudo crear la página.", DialogKind::Error});
            }
        }
        return 0;
    }
    case WM_DRAWITEM:
        if (l) {
            auto &a = *reinterpret_cast<DRAWITEMSTRUCT *>(l);
            int i = static_cast<int>(a.CtlID) - nav_id;
            if (i >= 0 && i < count) {
                auto t = theme_for_window(h);
                CardData card;
                card.title = sections[i].label;
                card.state.selected = i == s->current;
                card.state.pressed = (a.itemState & ODS_SELECTED) != 0;
                card.state.focused = keyboard_focus_visible(a);
                card.state.disabled = (a.itemState & ODS_DISABLED) != 0;
                paint_card(a.hDC, a.rcItem, dpi(h), t, s->font.get(), nullptr, card);
                return TRUE;
            }
        }
        break;
    case WM_NOTIFY:
        if (l) {
            auto n = reinterpret_cast<NMHDR *>(l);
            if (n->code == GDI_ENGINE_SCROLL_CHANGED)
                layout(h, *s);
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (GET_KEYSTATE_WPARAM(w) & MK_SHIFT)
            s->h.wheel(GET_WHEEL_DELTA_WPARAM(w));
        else
            s->v.wheel(GET_WHEEL_DELTA_WPARAM(w));
        return 0;
    case WM_MOUSEHWHEEL:
        s->h.wheel(GET_WHEEL_DELTA_WPARAM(w), true);
        return 0;
    case WM_PAINT: {
        PaintScope p(h);
        if (p.dc())
            fill(p.dc(), p.dirty(), theme_for_window(h).background);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_CLOSE:
        if (s->page && sections[s->current].create == studio::source_editor &&
            !studio::source_can_leave(s->page->hwnd))
            return 0;
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        s->about.close();
        s->page.reset();
        if (!s->smoke)
            PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}

namespace {
// Emit diagnostics to the inherited CTest pipe without allocating a console.
void smoke_log(const wchar_t *message) noexcept {
    OutputDebugStringW(message);
    char bytes[2048]{};
    const int n = WideCharToMultiByte(CP_UTF8, 0, message, -1, bytes, static_cast<int>(sizeof(bytes)),
                                      nullptr, nullptr);
    auto out = GetStdHandle(STD_ERROR_HANDLE);
    DWORD written = 0;
    if (n > 1 && out && out != INVALID_HANDLE_VALUE)
        WriteFile(out, bytes, static_cast<DWORD>(n - 1), &written, nullptr);
}

struct SmokeAudit {
    const wchar_t *section;
    const wchar_t *phase;
    bool ok = true;
};

BOOL CALLBACK audit_studio_button(HWND h, LPARAM value) {
    auto &audit = *reinterpret_cast<SmokeAudit *>(value);
    wchar_t cls[32]{};
    GetClassNameW(h, cls, 32);
    if (lstrcmpiW(cls, L"BUTTON") != 0)
        return TRUE;
    const auto style = GetWindowLongPtrW(h, GWL_STYLE) & BS_TYPEMASK;
    if (style != BS_PUSHBUTTON && style != BS_DEFPUSHBUTTON)
        return TRUE;
    // Native HWND is only the host: verify the actual installed GDI subclass.
    if (is_gdi_extra_control(h) || is_gdi_stepper(h))
        return TRUE;
    wchar_t label[128]{}, message[512]{};
    GetWindowTextW(h, label, 128);
    swprintf_s(message, 512, L"[Studio smoke] %ls / %ls: unstyled BUTTON id=%d type=%ld text=%ls\n",
               audit.section, audit.phase, GetDlgCtrlID(h), static_cast<long>(style), label);
    smoke_log(message);
    audit.ok = false;
    return TRUE;
}

bool audit_tree(HWND h, const wchar_t *section, const wchar_t *phase) {
    SmokeAudit audit{section, phase};
    EnumChildWindows(h, audit_studio_button, reinterpret_cast<LPARAM>(&audit));
    return audit.ok;
}

bool run_smoke(HWND h, State &s) {
    bool ok = true;
    for (int i = 0; i < count; ++i) {
        if (!select(h, s, i)) {
            wchar_t message[256]{};
            swprintf_s(message, 256, L"[Studio smoke] creation failed: %ls\n", sections[i].label);
            smoke_log(message);
            ok = false;
            continue;
        }
        ok = audit_tree(h, sections[i].label, L"light") && ok;
        if (sections[i].create == studio::catalog)
            ok = studio::smoke_catalog(s.page->hwnd) && ok;
        if (sections[i].create == studio::designer)
            ok = studio::smoke_designer(s.page->hwnd) && ok;
        if (sections[i].create == studio::source_editor)
            ok = studio::smoke_source_editor(s.page->hwnd) && ok;
        // Exercise compact, restored and wide viewports without requiring a large monitor.
        SendMessageW(h, WM_ENTERSIZEMOVE, 0, 0);
        for (const auto size : {SIZE{600, 400}, SIZE{800, 600}, SIZE{1600, 1000}, SIZE{1100, 800}}) {
            SetWindowPos(h, nullptr, 0, 0, size.cx, size.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            RECT page{};
            GetClientRect(s.page->hwnd, &page);
            RECT viewport{};
            GetClientRect(s.viewport, &viewport);
            const int trim = page_top_trim(s, dpi(h));
            RECT position{};
            GetWindowRect(s.page->hwnd, &position);
            MapWindowPoints(nullptr, s.viewport, reinterpret_cast<POINT *>(&position), 2);
            if (page.right != std::max<int>(scale(sections[i].width, dpi(h)), viewport.right) ||
                page.bottom != std::max<int>(scale(sections[i].height, dpi(h)), viewport.bottom + trim) ||
                position.top != -trim - s.v.position()) {
                smoke_log(L"[Studio smoke] invalid responsive page size\n");
                ok = false;
            }
            RedrawWindow(s.page->hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        }
        SendMessageW(h, WM_EXITSIZEMOVE, 0, 0);
        RedrawWindow(s.page->hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        set_window_theme(h, true);
        RedrawWindow(s.page->hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
        ok = audit_tree(h, sections[i].label, L"dark") && ok;
        if (sections[i].create == studio::catalog)
            ok = studio::smoke_catalog(s.page->hwnd) && ok;
        if (sections[i].create == studio::designer)
            ok = studio::smoke_designer(s.page->hwnd) && ok;
        if (sections[i].create == studio::source_editor)
            ok = studio::smoke_source_editor(s.page->hwnd) && ok;
        set_window_theme(h, false);
    }
    auto f = studio::frame(h);
    if (f)
        ok = audit_tree(f->hwnd, L"Header demo", L"light") && ok;
    else {
        smoke_log(L"[Studio smoke] creation failed: Header demo\n");
        ok = false;
    }
    f.reset();
    smoke_log(ok ? L"[Studio smoke] all pages passed\n" : L"[Studio smoke] failed\n");
    return ok;
}
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    int argc = 0;
    auto argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv)
        return 1;
    bool smoke = argc == 2 && wcscmp(argv[1], L"--smoke") == 0;
    if (argc == 3 && wcscmp(argv[1], L"--benchmark") == 0) {
        std::filesystem::path path(argv[2]);
        LocalFree(argv);
        std::ofstream out(path);
        if (!out)
            return 4;
        int code = studio::benchmark(out);
        out.flush();
        return out ? code : 4;
    }
    LocalFree(argv);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX cc{sizeof(cc),
                            ICC_WIN95_CLASSES | ICC_BAR_CLASSES | ICC_LISTVIEW_CLASSES | ICC_TAB_CLASSES};
    InitCommonControlsEx(&cc);
    State s;
    s.smoke = smoke;
    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(101));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"GDI.Studio";
    if (!RegisterClassW(&wc))
        return 1;
    auto h = CreateWindowW(wc.lpszClassName, L"GDIStudio v0.9.24 x64", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                           CW_USEDEFAULT, CW_USEDEFAULT, 1100, 800, nullptr, nullptr, inst, &s);
    if (!h)
        return 2;
    if (smoke) {
        const bool ok = run_smoke(h, s);
        DestroyWindow(h);
        return ok ? 0 : 5;
    }
    ShowWindow(h, show);
    MSG msg{};
    BOOL result;
    while ((result = GetMessageW(&msg, nullptr, 0, 0)) > 0) {
        update_focus_input(msg);
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE && s.about.visible()) {
            s.about.close();
            SetFocus(s.header.button(0));
            continue;
        }
        auto target = msg.hwnd ? GetAncestor(msg.hwnd, GA_ROOT) : h;
        if (!target || !IsDialogMessageW(target, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return result < 0 ? 3 : static_cast<int>(msg.wParam);
}
