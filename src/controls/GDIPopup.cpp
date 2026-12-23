#include "GDIPopup.hpp"
#include "GDIDropdownModel.hpp"
#include "GDIDropdown.hpp"
#include "GDIInteractionModel.hpp"
#include "GDIScrollBar.hpp"
#include "GDIResources.hpp"
#include "detail/GDIPopupFrame.hpp"
#include "detail/GDISelectionPaint.hpp"
#include <windowsx.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <new>
#include <cwchar>

namespace gdi_engine {
namespace {
struct Cascade {
    HWND windows[8]{};
    bool cancel = false;
};
}

static unsigned popup_impl(HWND, const PopupItem *, int, bool, const POINT *, Cascade *, int, const RECT *,
                           PopupItem *, bool) noexcept;

namespace {
constexpr wchar_t menu_class[] = L"GDIEngine.ActionPopup";
constexpr int max_depth = 8, max_items = 4096;

LRESULT CALLBACK menu_proc(HWND, UINT, WPARAM, LPARAM);

bool reg() {
    WNDCLASSW c{};
    c.lpfnWndProc = menu_proc;
    c.hInstance = GetModuleHandleW(nullptr);
    c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    c.lpszClassName = menu_class;
    return RegisterClassW(&c) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

struct Level {
    const PopupItem *items = nullptr;
    int count = 0, first = 0, hot = -1;
    bool checks = false, icons = false, arrows = false;
};

struct Menu {
    unsigned dpi;
    Theme theme;
    GdiOwner<HFONT> font{};
    ScrollBar scroll{};
    Level levels[max_depth]{};
    int depth = 0, rows = 0;
    PopupRowMetrics metrics{};
    unsigned result = 0;
    bool done = false;
    Cascade *cascade = nullptr;
    int cascade_depth = 0;
    bool opening = false;
    PopupItem *checklist = nullptr;
    bool compact = false;

    Level &level() {
        return levels[depth];
    }
};

bool branch(const PopupItem &a) {
    return a.children && a.child_count > 0;
}

Level make_level(const PopupItem *items, int count, bool back = false, bool checklist = false) {
    Level l{items, count};
    l.checks = back || checklist;
    for (int i = 0; i < count; ++i) {
        l.checks |= items[i].checked;
        l.icons |= items[i].icon != nullptr;
        l.arrows |= branch(items[i]);
    }
    return l;
}

RECT rect(Box b) {
    return {b.x, b.y, b.x + b.width, b.y + b.height};
}

// Reject malformed/cyclic trees through a bounded traversal before displaying anything.
bool inspect(const PopupItem *items, int count, int depth, int &budget, int &max_rows, int &width, HDC dc,
             unsigned dpi, bool cascade, bool checklist, bool compact = false) {
    if (!items || count < 1 || depth >= max_depth || count > budget)
        return false;
    budget -= count;
    max_rows = std::max(max_rows, count + (depth && !cascade ? 1 : 0));
    const auto l = make_level(items, count, depth && !cascade, checklist);
    const auto m = popup_row_metrics(dpi);
    const int overhead = popup_content_overhead(m, l.checks, l.icons, l.arrows);
    if (depth && !cascade && dc) {
        SIZE z{};
        GetTextExtentPoint32W(dc, L"Volver", 6, &z);
        width = std::max(width, static_cast<int>(z.cx) + overhead);
    }
    for (int i = 0; i < count; ++i) {
        const auto &a = items[i];
        if ((a.children == nullptr) != (a.child_count == 0) || a.child_count < 0)
            return false;
        if (dc && a.text) {
            SIZE z{};
            GetTextExtentPoint32W(dc, a.text, lstrlenW(a.text), &z);
            // Compact rows without icon or check do not reserve those lanes.
            const bool plain = compact && !a.icon && !a.checked && !branch(a);
            width = std::max(width, static_cast<int>(std::min<LONG>(z.cx, 100000)) +
                                        (plain ? popup_content_overhead(m, false, false, false) : overhead));
        }
        if (branch(a) && !inspect(a.children, a.child_count, depth + 1, budget, max_rows, width, dc, dpi,
                                  cascade, false, compact))
            return false;
    }
    return true;
}

int count(Menu &s) {
    return s.level().count + (s.depth ? 1 : 0);
}

PopupItem item(Menu &s, int i) {
    if (s.depth && i == 0)
        return {0, L"Volver", true, false, nullptr};
    return s.level().items[i - (s.depth ? 1 : 0)];
}

bool valid(Menu &s, int i) {
    if (i < 0 || i >= count(s))
        return false;
    if (s.depth && i == 0)
        return true;
    auto a = item(s, i);
    return a.enabled && (a.id || branch(a));
}

RECT row_rect(HWND h, Menu &s, int row) {
    RECT r{};
    GetClientRect(h, &r);
    return rect(popup_row_box(r.right, row, s.metrics, s.scroll.visible()));
}

void dirty(HWND h, Menu &s, int index) {
    int row = menu_visible_row(index, s.level().first, s.rows);
    if (row >= 0) {
        auto r = row_rect(h, s, row);
        InvalidateRect(h, &r, FALSE);
    }
}

void select(HWND h, Menu &s, int i) {
    auto &l = s.level();
    if (!valid(s, i) || l.hot == i)
        return;
    const int old = l.hot, first = l.first;
    l.hot = i;
    l.first = s.scroll.hwnd() ? s.scroll.set_position(dropdown_reveal(first, i, count(s), s.rows)) : 0;
    if (first != l.first)
        InvalidateRect(h, nullptr, FALSE);
    else {
        dirty(h, s, old);
        dirty(h, s, i);
    }
}

void step(HWND h, Menu &s, int dir) {
    select(h, s, menu_step(count(s), s.level().hot, dir, [&](int i) { return valid(s, i); }));
}

void reset_level(HWND h, Menu &s) {
    auto &l = s.level();
    if (s.scroll.hwnd()) {
        s.scroll.set_range(count(s), s.rows, 1);
        l.first = s.scroll.set_position(l.first);
    } else
        l.first = 0;
    InvalidateRect(h, nullptr, FALSE);
}

void back(HWND h, Menu &s) {
    if (s.depth) {
        --s.depth;
        reset_level(h, s);
    } else
        s.done = true;
}

void activate(HWND h, Menu &s, int i, bool branch_only = false) {
    if (!valid(s, i))
        return;
    if (s.depth && i == 0) {
        back(h, s);
        return;
    }
    auto a = item(s, i);
    if (branch(a)) {
        if (s.cascade) {
            if (s.cascade_depth + 1 >= max_depth)
                return;
            select(h, s, i);
            auto r = row_rect(h, s, i - s.level().first);
            MapWindowPoints(h, nullptr, reinterpret_cast<POINT *>(&r), 2);
            RECT parent{};
            GetWindowRect(h, &parent);
            r.left = parent.left;
            r.right = parent.right;
            s.opening = true;
            auto result = popup_impl(h, a.children, a.child_count, false, nullptr, s.cascade,
                                     s.cascade_depth + 1, &r, nullptr, s.compact);
            s.opening = false;
            if (result) {
                s.result = result;
                s.done = true;
            } else if (s.cascade->cancel || !IsWindow(h))
                s.done = true;
            else {
                SetActiveWindow(h);
                SetFocus(h);
            }
            return;
        }
        if (s.depth + 1 >= max_depth)
            return;
        select(h, s, i);
        s.levels[++s.depth] = make_level(a.children, a.child_count, true);
        reset_level(h, s);
        step(h, s, 1);
    } else if (!branch_only) {
        if (s.checklist) {
            s.checklist[i].checked = !s.checklist[i].checked;
            dirty(h, s, i);
        } else {
            s.result = a.id;
            s.done = true;
        }
    }
}

void arrow(HDC dc, int x, int y, int size, COLORREF ink, bool left) {
    DcState state(dc);
    if (!state)
        return;
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCPenColor(dc, ink);
    int d = left ? -1 : 1;
    POINT p[] = {{x - d * size, y - size}, {x + d * size, y}, {x - d * size, y + size}};
    Polyline(dc, p, 3);
}

LRESULT CALLBACK menu_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<Menu *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<Menu *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
        return TRUE;
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    if (m == gdi_engine_theme_changed() && m) {
        s->theme = has_window_palette(h) ? theme_for_window(h) : effective_window_theme(w != 0);
        auto t = s->theme;
        t.background = t.surface;
        s->scroll.set_theme(t);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            detail::paint_popup_surface(dc, r, s->dpi, s->theme);
            DrawContext c(dc, s->dpi, s->theme);
            for (int j = 0; j < s->rows && s->level().first + j < count(*s); ++j) {
                int i = s->level().first + j;
                auto b = row_rect(h, *s, j);
                if (!RectVisible(dc, &b))
                    continue;
                auto a = item(*s, i);
                bool is_back = s->depth && i == 0;
                if (!a.id && !branch(a) && !is_back) {
                    int y = (b.top + b.bottom) / 2;
                    fill(dc, {b.left + s->metrics.padding, y, b.right - s->metrics.padding, y + 1},
                         s->theme.border);
                    continue;
                }
                auto colors =
                    control_colors(s->theme, {!a.enabled, i == s->level().hot, false, false, false});
                auto paper = colors.paper, ink = colors.ink;
                if (i == s->level().hot)
                    paint_rounded_frame(dc, b, scale(5, s->dpi), s->theme.surface, paper, paper);
                const auto &level = s->level();
                const bool plain = s->compact && !a.icon && !a.checked && !is_back && !branch(a);
                const auto g = popup_row_content(
                    {int(b.left), int(b.top), int(b.right - b.left), int(b.bottom - b.top)}, s->metrics,
                    level.checks && !plain, level.icons && !plain, level.arrows && !plain);
                const int n = s->metrics.glyph, y = (b.top + b.bottom) / 2, x = g.check.x + g.check.width / 2;
                if (g.check.width) {
                    if (is_back)
                        arrow(dc, x, y, scale(4, s->dpi), ink, true);
                    else if (s->checklist)
                        detail::paint_selection_box(dc, g.check.x, g.check.y, n, a.checked ? 1 : 0, s->theme,
                                                    paper, a.enabled);
                    else if (a.checked)
                        detail::paint_check(dc, x, y, n, a.enabled ? s->theme.accent : ink, paper);
                }
                if (a.icon && g.icon.width) {
                    try {
                        a.icon(dc, rect(g.icon), ink, paper);
                    } catch (...) {}
                }
                if (branch(a) && g.arrow.width >= scale(10, s->dpi))
                    arrow(dc, g.arrow.x + g.arrow.width / 2, y, scale(4, s->dpi), ink, false);
                c.text(rect(g.text), a.text, s->font.get(), ink);
            }
        });
        return 0;
    }
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP: {
        RECT r{};
        GetClientRect(h, &r);
        int row = popup_hit_row(GET_X_LPARAM(l), GET_Y_LPARAM(l), r.right, s->rows, s->metrics,
                                s->scroll.visible());
        if (row >= 0) {
            int i = s->level().first + row;
            if (valid(*s, i)) {
                if (m == WM_LBUTTONUP)
                    activate(h, *s, i);
                else
                    select(h, *s, i);
            }
        }
        return 0;
    }
    case WM_MOUSEWHEEL:
        if (s->scroll.hwnd())
            s->scroll.wheel(GET_WHEEL_DELTA_WPARAM(w));
        return 0;
    case WM_NOTIFY: {
        auto n = reinterpret_cast<ScrollNotification *>(l);
        if (n && n->hdr.hwndFrom == s->scroll.hwnd() && n->hdr.code == GDI_ENGINE_SCROLL_CHANGED) {
            s->level().first = n->position;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_KEYDOWN:
        switch (w) {
        case VK_ESCAPE:
        case VK_LEFT:
            back(h, *s);
            break;
        case VK_DOWN:
            step(h, *s, 1);
            break;
        case VK_UP:
            step(h, *s, -1);
            break;
        case VK_HOME:
            select(h, *s, menu_step(count(*s), -1, 1, [&](int i) { return valid(*s, i); }));
            break;
        case VK_END:
            select(h, *s, menu_step(count(*s), -1, -1, [&](int i) { return valid(*s, i); }));
            break;
        case VK_RIGHT:
            activate(h, *s, s->level().hot, true);
            break;
        case VK_RETURN:
        case VK_SPACE:
            activate(h, *s, s->level().hot);
            break;
        }
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE && !s->opening) {
            s->done = true;
            if (s->cascade) {
                auto target = reinterpret_cast<HWND>(l);
                bool family = false;
                for (auto window : s->cascade->windows)
                    if (window && target == window)
                        family = true;
                if (!family)
                    s->cascade->cancel = true;
            }
        }
        return 0;
    case WM_DPICHANGED:
    case WM_CANCELMODE:
    case WM_CLOSE:
        s->done = true;
        if (s->cascade)
            s->cascade->cancel = true;
        return 0;
    case WM_NCDESTROY:
        s->done = true;
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

bool is_action_popup(HWND h) noexcept {
    wchar_t cls[80]{};
    return h && GetClassNameW(h, cls, 80) && lstrcmpW(cls, menu_class) == 0;
}

static unsigned popup_impl(HWND anchor, const PopupItem *items, int n, bool align, const POINT *screen,
                           Cascade *cascade = nullptr, int depth = 0, const RECT *lateral = nullptr,
                           PopupItem *checklist = nullptr, bool compact = false) noexcept {
    if (!anchor || GetWindowThreadProcessId(anchor, nullptr) != GetCurrentThreadId() || !items || n < 1 ||
        n > max_items || !reg())
        return 0;
    RECT a{};
    if (!GetWindowRect(anchor, &a))
        return 0;
    if (screen)
        a = {screen->x, screen->y, screen->x, screen->y};
    MONITORINFO mi{sizeof(mi)};
    if (!GetMonitorInfoW(screen ? MonitorFromPoint(*screen, MONITOR_DEFAULTTONEAREST)
                                : MonitorFromWindow(anchor, MONITOR_DEFAULTTONEAREST),
                         &mi))
        return 0;
    Menu s{window_dpi(anchor), theme_for_window(anchor)};
    s.levels[0] = make_level(items, n, false, checklist != nullptr);
    s.cascade = cascade;
    s.cascade_depth = depth;
    s.checklist = checklist;
    s.font.reset(create_font(s.dpi));
    s.metrics = popup_row_metrics(s.dpi);
    s.compact = compact;
    if (compact) {
        s.metrics.padding = scale(6, s.dpi);
        s.metrics.gap = scale(6, s.dpi);
    }
    int width = scale(compact ? 130 : 140, s.dpi), max_rows = 0, budget = max_items;
    bool ok = false;
    auto dc = GetDC(anchor);
    if (dc) {
        {
            DcState guard(dc);
            if (s.font)
                SelectObject(dc, s.font.get());
            ok = inspect(items, n, 0, budget, max_rows, width, dc, s.dpi, cascade != nullptr,
                         checklist != nullptr, compact);
        }
        ReleaseDC(anchor, dc);
    } else
        ok = inspect(items, n, 0, budget, max_rows, width, nullptr, s.dpi, cascade != nullptr,
                     checklist != nullptr, compact);
    if (!ok)
        return 0;
    auto e = lateral ? popup_menu_extent(n, s.metrics, mi.rcWork.bottom - mi.rcWork.top, 0, 16)
                     : popup_menu_extent(cascade ? n : max_rows, s.metrics, mi.rcWork.bottom - a.bottom,
                                         a.top - mi.rcWork.top, 16);
    if (!e.rows)
        return 0;
    s.rows = e.rows;
    if ((cascade ? n : max_rows) > s.rows)
        width += s.metrics.scrollbar;
    width = std::min<int>(width, mi.rcWork.right - mi.rcWork.left);
    int x = std::clamp<int>(align ? a.right - width : a.left, mi.rcWork.left, mi.rcWork.right - width),
        y = e.above ? a.top - e.height : a.bottom;
    if (lateral) {
        const Box work{int(mi.rcWork.left), int(mi.rcWork.top), int(mi.rcWork.right - mi.rcWork.left),
                       int(mi.rcWork.bottom - mi.rcWork.top)};
        const Box parent{int(lateral->left), int(lateral->top), int(lateral->right - lateral->left),
                         int(lateral->bottom - lateral->top)};
        auto pos = popup_cascade_bounds(work, parent, parent, width, e.height, s.metrics);
        x = pos.x;
        y = pos.y;
    }
    auto owner = GetAncestor(anchor, GA_ROOT);
    auto old_focus = GetFocus();
    auto h = CreateWindowExW(WS_EX_TOOLWINDOW, menu_class, L"Menu", WS_POPUP | WS_CLIPCHILDREN, x, y, width,
                             e.height, owner, nullptr, GetModuleHandleW(nullptr), &s);
    if (!h)
        return 0;
    if (cascade)
        cascade->windows[depth] = h;
    detail::shape_popup(h, width, e.height, s.dpi);
    if ((cascade ? n : max_rows) > s.rows) {
        auto t = s.theme;
        t.background = t.surface;
        if (!s.scroll.create(h, 1, Axis::Vertical, t, false, false)) {
            DestroyWindow(h);
            if (cascade)
                cascade->windows[depth] = nullptr;
            return 0;
        }
        s.scroll.place(width - s.metrics.inset - s.metrics.scrollbar, s.metrics.inset,
                       e.height - 2 * s.metrics.inset, s.dpi);
        s.scroll.set_range(n, s.rows, 1);
    }
    step(h, s, 1);
    ShowWindow(h, SW_SHOW);
    SetFocus(h);
    MSG msg{};
    while (!s.done && (!cascade || !cascade->cancel) && IsWindow(h) && IsWindow(anchor)) {
        int rc = GetMessageW(&msg, nullptr, 0, 0);
        if (rc <= 0) {
            if (rc == 0)
                PostQuitMessage(static_cast<int>(msg.wParam));
            if (cascade)
                cascade->cancel = true;
            break;
        }
        if ((msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN ||
             msg.message == WM_NCLBUTTONDOWN || msg.message == WM_NCRBUTTONDOWN) &&
            msg.hwnd != h && !IsChild(h, msg.hwnd)) {
            s.done = true;
            if (cascade) {
                bool family = false;
                for (auto window : cascade->windows)
                    if (window && (msg.hwnd == window || IsChild(window, msg.hwnd)))
                        family = true;
                if (!family)
                    cascade->cancel = true;
            }
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    s.opening = true;
    if (IsWindow(h))
        DestroyWindow(h);
    if (cascade)
        cascade->windows[depth] = nullptr;
    if (GetActiveWindow() == owner) {
        auto target = IsWindow(old_focus) && IsWindowEnabled(old_focus) ? old_focus : anchor;
        if (IsWindow(target) && IsWindowEnabled(target))
            SetFocus(target);
    }
    return s.result;
}

unsigned popup_menu(HWND anchor, const PopupItem *items, int count, bool align) noexcept {
    return popup_impl(anchor, items, count, align, nullptr);
}

unsigned popup_context_menu(HWND anchor, POINT screen, const PopupItem *items, int count) noexcept {
    return popup_impl(anchor, items, count, false, &screen);
}

unsigned popup_context_menu_compact(HWND anchor, POINT screen, const PopupItem *items, int count) noexcept {
    return popup_impl(anchor, items, count, false, &screen, nullptr, 0, nullptr, nullptr, true);
}

unsigned popup_cascade(HWND anchor, const PopupItem *items, int count, bool align) noexcept {
    Cascade cascade;
    return popup_impl(anchor, items, count, align, nullptr, &cascade);
}

unsigned popup_context_cascade(HWND anchor, POINT screen, const PopupItem *items, int count) noexcept {
    Cascade cascade;
    return popup_impl(anchor, items, count, false, &screen, &cascade);
}

namespace {
constexpr wchar_t panel_class[] = L"GDIEngine.InteractivePopup";

struct PanelState {
    const PopupPanelConfig &config;
    unsigned dpi;
    Theme theme;
    bool initialized = false, attempted = false, done = false, opening = true;
};

RECT panel_content(HWND h, unsigned dpi) noexcept {
    RECT r{};
    GetClientRect(h, &r);
    const int inset = popup_content_inset(dpi);
    InflateRect(&r, -inset, -inset);
    return r;
}

// Owned nested menus/ComboBoxes are part of this panel's focus family.
bool panel_family(HWND panel, HWND target) noexcept {
    if (!target)
        return false;
    if (target == panel || IsChild(panel, target))
        return true;
    auto root = GetAncestor(target, GA_ROOT);
    for (unsigned i = 0; root && i < 32; ++i, root = GetWindow(root, GW_OWNER))
        if (root == panel)
            return true;
    return false;
}

void panel_dismiss(HWND h, PanelState &s) noexcept {
    s.done = true;
    PostMessageW(h, WM_NULL, 0, 0); // wake a blocked nested GetMessage, no timer
}

void panel_paint(HWND h, HDC dc, PanelState &s) noexcept {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    detail::paint_popup_surface(dc, r, s.dpi, s.theme);
    if (s.initialized && s.config.paint) {
        auto content = panel_content(h, s.dpi);
        DcState clip(dc);
        if (clip && content.right > content.left && content.bottom > content.top) {
            IntersectClipRect(dc, content.left, content.top, content.right, content.bottom);
            s.config.paint(dc, content, s.dpi, s.theme, s.config.context);
        }
    }
}

LRESULT CALLBACK panel_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<PanelState *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<PanelState *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
        return TRUE;
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    if (m == gdi_engine_theme_changed() && m) {
        s->theme = has_window_palette(h) ? theme_for_window(h) : effective_window_theme(w != 0);
        set_container_background(h, s->theme.surface);
        InvalidateRect(h, nullptr, FALSE);
    }
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { panel_paint(h, dc, *s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { panel_paint(h, dc, *s); });
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE && !s->opening && !panel_family(h, reinterpret_cast<HWND>(l)))
            panel_dismiss(h, *s);
        break;
    case WM_CLOSE:
    case WM_DPICHANGED:
        panel_dismiss(h, *s);
        return 0;
    case WM_KEYDOWN:
        if (w == VK_ESCAPE) {
            panel_dismiss(h, *s);
            return 0;
        }
        break;
    case WM_DESTROY:
        s->initialized = false;
        if (s->attempted) {
            s->attempted = false;
            if (s->config.destroy)
                s->config.destroy(h, s->config.context);
        }
        set_container_background(h, CLR_INVALID);
        break;
    case WM_NCDESTROY:
        s->done = true;
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        return DefWindowProcW(h, m, w, l);
    default:
        break;
    }
    LRESULT result = 0;
    if (s->initialized && s->config.message && s->config.message(h, m, w, l, result, s->config.context))
        return result;
    return DefWindowProcW(h, m, w, l);
}
}

bool is_popup_panel(HWND h) noexcept {
    wchar_t cls[80]{};
    return h && GetClassNameW(h, cls, 80) && lstrcmpW(cls, panel_class) == 0;
}

bool show_popup_panel(HWND anchor, const PopupPanelConfig &cfg) noexcept {
    if (!anchor || !IsWindow(anchor) || GetWindowThreadProcessId(anchor, nullptr) != GetCurrentThreadId() ||
        !cfg.initialize || cfg.width < 16 || cfg.height < 16 || cfg.width > 4096 || cfg.height > 4096)
        return false;
    const auto dpi = window_dpi(anchor);
    RECT a{};
    if (!GetWindowRect(anchor, &a))
        return false;
    MONITORINFO mi{sizeof(mi)};
    if (!GetMonitorInfoW(MonitorFromWindow(anchor, MONITOR_DEFAULTTONEAREST), &mi))
        return false;
    const auto b = popup_panel_bounds(
        {int(mi.rcWork.left), int(mi.rcWork.top), int(mi.rcWork.right - mi.rcWork.left),
         int(mi.rcWork.bottom - mi.rcWork.top)},
        {int(a.left), int(a.top), int(a.right - a.left), int(a.bottom - a.top)}, scale(cfg.width, dpi),
        scale(cfg.height, dpi), scale(standard_visual_metrics.gap, dpi), cfg.right_align, cfg.prefer_above);
    const int inset = popup_content_inset(dpi);
    if (b.width <= 2 * inset || b.height <= 2 * inset)
        return false;
    WNDCLASSW wc{};
    wc.lpfnWndProc = panel_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = panel_class;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;
    auto owner = GetAncestor(anchor, GA_ROOT), old_focus = GetFocus();
    PanelState s{cfg, dpi, theme_for_window(anchor)};
    auto h = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_CONTROLPARENT, panel_class, cfg.title ? cfg.title : L"",
                             WS_POPUP | WS_CLIPCHILDREN, b.x, b.y, b.width, b.height, owner, nullptr,
                             wc.hInstance, &s);
    if (!h)
        return false;
    if (!detail::shape_popup(h, b.width, b.height, dpi) || !set_container_background(h, s.theme.surface)) {
        DestroyWindow(h);
        return false;
    }
    s.attempted = true;
    const bool initialized = cfg.initialize(h, panel_content(h, dpi), dpi, cfg.context);
    if (!initialized || !IsWindow(h) || s.done) {
        if (IsWindow(h))
            DestroyWindow(h);
        return false;
    }
    s.initialized = true;
    ShowWindow(h, SW_SHOW);
    if (!IsWindow(h))
        return true;
    if (auto first = GetNextDlgTabItem(h, nullptr, FALSE))
        SetFocus(first);
    else
        SetFocus(h);
    s.opening = false;
    MSG msg{};
    while (!s.done && IsWindow(h) && IsWindow(anchor)) {
        const int rc = GetMessageW(&msg, nullptr, 0, 0);
        if (rc <= 0) {
            if (rc == 0)
                PostQuitMessage(static_cast<int>(msg.wParam));
            break;
        }
        if (s.done || !IsWindow(h))
            break;
        const bool own = panel_family(h, msg.hwnd);
        const bool direct = msg.hwnd == h || IsChild(h, msg.hwnd);
        // Escape/Tab in an asynchronously opened ComboBox belong to that popup,
        // not to its containing panel. The child handles and restores its own focus.
        if ((msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN) && msg.wParam == VK_ESCAPE && direct)
            break;
        if (!own && (msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN ||
                     msg.message == WM_MBUTTONDOWN || msg.message == WM_NCLBUTTONDOWN ||
                     msg.message == WM_NCRBUTTONDOWN))
            break;
        update_focus_input(msg);
        if (!direct || !IsDialogMessageW(h, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (IsWindow(h) && !panel_family(h, GetActiveWindow()))
            break;
    }
    s.opening = true;
    if (IsWindow(h))
        DestroyWindow(h);
    if (IsWindow(owner) && GetActiveWindow() == owner) {
        auto target = IsWindow(old_focus) && IsWindowEnabled(old_focus) ? old_focus : anchor;
        if (IsWindow(target) && IsWindowEnabled(target))
            SetFocus(target);
    }
    return true;
}

namespace {
constexpr UINT_PTR multi_id = 0x5A3;

struct Multi {
    std::vector<std::wstring> labels;
    std::vector<unsigned char> checked;
    bool open = false, hot = false;
};

LRESULT CALLBACK multi_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

Multi *multi_state(HWND h) {
    DWORD_PTR p = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, multi_proc, multi_id, &p)
               ? reinterpret_cast<Multi *>(p)
               : nullptr;
}

int checked_count(const Multi &s) {
    return static_cast<int>(std::count(s.checked.begin(), s.checked.end(), static_cast<unsigned char>(1)));
}

void multi_paint(HWND h, HDC dc, Multi &s) {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto d = window_dpi(h);
    bool dark = inherited_dark(h).value_or(false);
    auto t = theme_for_window(h);
    if (t.selected_text == CLR_INVALID && !has_window_palette(h)) {
        const auto bg = t.background;
        t = dark ? dark_theme() : dropdown_light_theme();
        t.background = bg;
    }
    t.background = control_background(h, t.background);
    DrawContext c(dc, d, t);
    bool enabled = IsWindowEnabled(h) != FALSE;
    auto colors = control_colors(t, {!enabled, s.hot, s.open, GetFocus() == h, false});
    paint_rounded_frame(dc, r, scale(standard_visual_metrics.button_radius, d), t.background, colors.paper,
                        colors.border);
    wchar_t label[80]{};
    swprintf_s(label, 80, L"%d de %d seleccionadas", checked_count(s), static_cast<int>(s.labels.size()));
    auto font = reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0));
    auto text = r;
    text.left += scale(10, d);
    text.right -= scale(24, d);
    c.text(text, label, font, colors.ink);
    int x = r.right - scale(14, d), y = (r.top + r.bottom) / 2, n = scale(4, d);
    DcState pen(dc);
    if (pen) {
        SelectObject(dc, GetStockObject(DC_PEN));
        SetDCPenColor(dc, colors.ink);
        POINT pts[] = {{x - n, y - n / 2}, {x, y + n / 2}, {x + n, y - n / 2}};
        Polyline(dc, pts, 3);
    }
}

void multi_open(HWND h, Multi &s) {
    if (s.open || !IsWindowEnabled(h))
        return;
    try {
        auto labels = s.labels;
        std::vector<PopupItem> items;
        items.reserve(labels.size());
        for (std::size_t i = 0; i < labels.size(); ++i)
            items.push_back({static_cast<unsigned>(i + 1), labels[i].c_str(), true, s.checked[i] != 0});
        s.open = true;
        InvalidateRect(h, nullptr, FALSE);
        popup_impl(h, items.data(), static_cast<int>(items.size()), false, nullptr, nullptr, 0, nullptr,
                   items.data());
        auto current = multi_state(h);
        if (current != &s)
            return;
        s.open = false;
        bool changed = false;
        for (std::size_t i = 0; i < items.size(); ++i) {
            auto v = static_cast<unsigned char>(items[i].checked);
            if (s.checked[i] != v) {
                s.checked[i] = v;
                changed = true;
            }
        }
        InvalidateRect(h, nullptr, FALSE);
        if (changed)
            SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), CBN_SELCHANGE),
                         reinterpret_cast<LPARAM>(h));
    } catch (...) {
        if (multi_state(h) == &s)
            s.open = false;
    }
}

LRESULT CALLBACK multi_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<Multi *>(ref);
    switch (m) {
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, multi_proc, id);
        delete s;
        return DefSubclassProc(h, m, w, l);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { multi_paint(h, dc, *s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { multi_paint(h, dc, *s); });
        return 0;
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(h)) {
            SetFocus(h);
            if (multi_state(h) == s)
                multi_open(h, *s);
        }
        return 0;
    case WM_GETDLGCODE:
        if (l) {
            auto msg = reinterpret_cast<MSG *>(l);
            if (msg->wParam == VK_SPACE || msg->wParam == VK_RETURN)
                return DLGC_WANTMESSAGE;
        }
        return DLGC_WANTARROWS;
    case WM_KEYDOWN:
        if (w == VK_DOWN || w == VK_SPACE || w == VK_RETURN) {
            multi_open(h, *s);
            return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if (!s->hot) {
            s->hot = true;
            TRACKMOUSEEVENT ev{sizeof(ev), TME_LEAVE, h, 0};
            TrackMouseEvent(&ev);
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSELEAVE:
        s->hot = false;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_ENABLE:
    case WM_SETFONT:
    case WM_DPICHANGED_AFTERPARENT:
    case WM_SETTINGCHANGE:
    case WM_SYSCOLORCHANGE:
    case WM_THEMECHANGED:
        InvalidateRect(h, nullptr, FALSE);
        break;
    default:
        if (m == gdi_engine_theme_changed())
            InvalidateRect(h, nullptr, FALSE);
        break;
    }
    return DefSubclassProc(h, m, w, l);
}
}

HWND create_multi_dropdown(HWND p, int id, const wchar_t *const *labels, int count) noexcept {
    if (!p || id < 1 || id > 65535 || GetDlgItem(p, id) ||
        GetWindowThreadProcessId(p, nullptr) != GetCurrentThreadId() || !labels || count < 1 || count > 4096)
        return nullptr;
    auto s = new (std::nothrow) Multi;
    if (!s)
        return nullptr;
    try {
        s->labels.reserve(count);
        for (int i = 0; i < count; ++i)
            s->labels.emplace_back(labels[i] ? labels[i] : L"");
        s->checked.resize(count);
    } catch (...) {
        delete s;
        return nullptr;
    }
    auto h =
        CreateWindowW(L"STATIC", L"Selector múltiple", WS_CHILD | WS_TABSTOP | SS_NOTIFY, 0, 0, 1, 1, p,
                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    if (!h || !SetWindowSubclass(h, multi_proc, multi_id, reinterpret_cast<DWORD_PTR>(s))) {
        delete s;
        if (h)
            DestroyWindow(h);
        return nullptr;
    }
    SendMessageW(h, WM_SETFONT, SendMessageW(p, WM_GETFONT, 0, 0), FALSE);
    ShowWindow(h, SW_SHOWNA);
    return h;
}

bool multi_dropdown_set(HWND h, int index, bool checked) noexcept {
    auto s = multi_state(h);
    if (!s || s->open || index < 0 || index >= static_cast<int>(s->checked.size()))
        return false;
    s->checked[index] = checked;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool multi_dropdown_get(HWND h, int index) noexcept {
    auto s = multi_state(h);
    return s && index >= 0 && index < static_cast<int>(s->checked.size()) && s->checked[index];
}

int multi_dropdown_count(HWND h) noexcept {
    auto s = multi_state(h);
    return s ? checked_count(*s) : -1;
}

int popup_choose_option(HWND h, POINT pt, const wchar_t *const *labels, int count, int selected) noexcept {
    if (!labels || count < 1 || count > 4096)
        return -1;
    try {
        std::vector<std::wstring> copies;
        copies.reserve(count);
        for (int i = 0; i < count; ++i)
            copies.emplace_back(labels[i] ? labels[i] : L"");
        std::vector<PopupItem> items;
        items.reserve(count);
        for (int i = 0; i < count; ++i)
            items.push_back({static_cast<unsigned>(i + 1), copies[i].c_str(), true, i == selected});
        auto id = popup_context_menu(h, pt, items.data(), count);
        return id ? static_cast<int>(id) - 1 : -1;
    } catch (...) {
        return -1;
    }
}
}
