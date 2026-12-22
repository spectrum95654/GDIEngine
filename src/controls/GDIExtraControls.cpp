#include "GDIControls.hpp"
#include "GDITheme.hpp"
#include <windowsx.h>
#include <vector>
#include <string>
#include <memory>
#include <cstdlib>
#include <new>
#include "GDISmoothControls.hpp"

namespace gdi_engine {
namespace {
constexpr UINT_PTR extra_id = 0x5B1;
enum class Kind { Range, Segment, Split, Toolbar };

struct Item {
    unsigned id = 0;
    std::wstring label, tip;
    PopupIconPainter icon = nullptr;
    bool enabled = true;
};

struct Extra {
    Kind kind;
    RangeValues range{};
    std::vector<Item> items;
    int selected = 0, hot = -1, down = -1, focus = 0;
    bool upper = false, drag = false, vertical = false, compact = false;
    HFONT font = nullptr;
    const PopupItem *menu = nullptr;
    int menu_count = 0;
};

LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

Extra *get(HWND h) {
    DWORD_PTR p = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, proc, extra_id, &p)
               ? reinterpret_cast<Extra *>(p)
               : nullptr;
}

int padding(HWND h, RECT r) {
    return std::min<int>(scale(10, window_dpi(h)), std::max<LONG>(0, (r.right - r.left - 1) / 2));
}

int count(const Extra &s) {
    return s.kind == Kind::Split ? 2 : static_cast<int>(s.items.size());
}

RECT part(HWND h, const Extra &s, int i) {
    RECT r{};
    GetClientRect(h, &r);
    int width = r.right;
    const int n = count(s);
    if (i < 0 || i >= n)
        return {};
    if (s.kind == Kind::Split) {
        int split = std::max(0, width - scale(30, window_dpi(h)));
        r.left = i ? split : 0;
        r.right = i ? width : split;
    } else if (s.kind == Kind::Toolbar) { // Allocate a narrow fixed separator; equal flex for all buttons.
        int separators = 0;
        for (const auto &it : s.items)
            if (!it.id)
                ++separators;
        int sep = separators ? std::min(scale(8, window_dpi(h)), width / std::max(1, separators)) : 0;
        int buttons = n - separators, free = width - separators * sep, pos = 0, j = 0;
        for (int k = 0; k <= i; ++k) {
            int w = sep;
            if (s.items[k].id) {
                w = segment_edge(free, j + 1, buttons) - segment_edge(free, j, buttons);
                ++j;
            }
            if (k == i) {
                r.left = pos;
                r.right = pos + w;
                return r;
            }
            pos += w;
        }
    } else if (s.vertical) {
        int height = r.bottom;
        r.top = segment_edge(height, i, n);
        r.bottom = segment_edge(height, i + 1, n);
    } else {
        r.left = segment_edge(width, i, n);
        r.right = segment_edge(width, i + 1, n);
    }
    return r;
}

void invalidate_part(HWND h, const Extra &s, int i) {
    if (i < 0 || i >= count(s))
        return;
    auto r = part(h, s, i);
    InvalidateRect(h, &r, FALSE);
}

void invalidate_parts(HWND h, const Extra &s, int old, int next) {
    if (old == next)
        return;
    invalidate_part(h, s, old);
    invalidate_part(h, s, next);
}

bool usable(const Extra &s, int i) {
    return i >= 0 && i < count(s) &&
           (s.kind == Kind::Split || s.kind == Kind::Segment || (s.items[i].id && s.items[i].enabled));
}

int hit(HWND h, const Extra &s, POINT p) {
    if (s.kind == Kind::Segment) {
        RECT r{};
        GetClientRect(h, &r);
        return PtInRect(&r, p)
                   ? segment_hit(s.vertical ? r.bottom : r.right, s.vertical ? p.y : p.x, count(s))
                   : -1;
    }
    for (int i = 0; i < count(s); ++i) {
        auto r = part(h, s, i);
        if (PtInRect(&r, p))
            return usable(s, i) ? i : -1;
    }
    return -1;
}

void notify(HWND h, unsigned id, unsigned code) {
    auto parent = GetParent(h);
    if (parent)
        SendMessageW(parent, WM_COMMAND, MAKEWPARAM(id, code), reinterpret_cast<LPARAM>(h));
}

void choose(HWND h, Extra &s, int i) {
    if (!usable(s, i) || !IsWindowEnabled(h))
        return;
    if (s.kind == Kind::Segment) {
        if (s.selected != i) {
            const int old = s.selected;
            s.selected = i;
            invalidate_parts(h, s, old, i);
            notify(h, GetDlgCtrlID(h), GDI_ENGINE_SEGMENT_CHANGED);
        }
        return;
    }
    if (s.kind == Kind::Split && i == 1) {
        const auto menu = s.menu;
        const int n = s.menu_count;
        auto id = popup_menu(h, menu, n, true);
        if (id && id <= 65535 && get(h) == &s)
            notify(h, id, BN_CLICKED);
        return;
    }
    auto id = s.items[s.kind == Kind::Split ? 0 : i].id;
    if (id)
        notify(h, id, BN_CLICKED);
}

void circle(HDC dc, int x, int y, int radius, COLORREF paper, COLORREF border) {
    if (radius < 1)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, paper);
    SetDCPenColor(dc, border);
    Ellipse(dc, x - radius, y - radius, x + radius + 1, y + radius + 1);
}

void paint(HWND h, HDC dc, const Extra &s) {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    const auto d = window_dpi(h);
    auto t = control_theme_for_window(h);
    DrawContext c(dc, d, t);
    c.background(r);
    const bool enabled = IsWindowEnabled(h) != FALSE, focused = keyboard_focus_visible(h);
    auto font = s.font ? s.font : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    if (s.kind == Kind::Range) {
        int pad = padding(h, r), width = r.right - 2 * pad, cy = r.bottom / 2,
            rad = std::min<int>(scale(9, d), std::max<LONG>(0, r.bottom / 2 - 1));
        if (width <= 0 || rad < 1)
            return;
        int a = pad + slider_offset(s.range.lower, s.range.minimum, s.range.maximum, width),
            b = pad + slider_offset(s.range.upper, s.range.minimum, s.range.maximum, width);
        smooth_controls::slider(dc, pad, pad + width, cy, a, b, rad, std::max(1, scale(2, d)), t.background,
                                t.border, enabled ? t.accent : t.muted, enabled ? t.surface : t.disabled,
                                t.border, true, true, focused, s.drag, s.upper);
        return;
    }
    for (int i = 0; i < count(s); ++i) {
        auto b = part(h, s, i);
        if (b.right <= b.left || !RectVisible(dc, &b))
            continue;
        if (s.kind == Kind::Toolbar && !s.items[i].id) {
            int x = (b.left + b.right) / 2;
            fill(dc, {x, b.top + scale(6, d), x + 1, b.bottom - scale(6, d)}, t.border);
            continue;
        }
        auto colors =
            control_colors(t, {!enabled || !usable(s, i), s.hot == i, s.down == i, focused && s.focus == i,
                               s.kind == Kind::Segment && s.selected == i});
        paint_focus_frame(dc, b, d, scale(control_radius, d) / 2, t, colors.paper, colors.border,
                          focused && s.focus == i && enabled && usable(s, i));
        if (s.kind == Kind::Split && i == 1) {
            int x = (b.left + b.right) / 2, y = (b.top + b.bottom) / 2, n = scale(4, d);
            DcState guard(dc);
            if (guard) {
                SelectObject(dc, GetStockObject(DC_PEN));
                SetDCPenColor(dc, colors.ink);
                POINT p[] = {{x - n, y - n / 2}, {x, y + n / 2}, {x + n, y - n / 2}};
                Polyline(dc, p, 3);
            }
        } else {
            const auto &it = s.items[s.kind == Kind::Split ? 0 : i];
            RECT text = b;
            if (it.icon) {
                int n = std::min<int>(scale(18, d), std::min(b.right - b.left, b.bottom - b.top));
                if (n > 0) {
                    int x = (it.label.empty() || s.compact) ? (b.left + b.right - n) / 2
                                                            : b.left + scale(5, d),
                        y = (b.top + b.bottom - n) / 2;
                    try {
                        it.icon(dc, {x, y, x + n, y + n}, colors.ink, colors.paper);
                    } catch (...) {}
                    if (!it.label.empty() && !s.compact)
                        text.left = x + n + scale(4, d);
                }
            }
            if (!s.compact || !it.icon)
                c.text(text, it.label.c_str(), font, colors.ink,
                       DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        }
    }
}

void range_mouse(HWND h, Extra &s, int x) {
    RECT r{};
    GetClientRect(h, &r);
    int p = padding(h, r);
    if (s.range.move(s.upper, s.range.at(x - p, r.right - 2 * p))) {
        InvalidateRect(h, nullptr, FALSE);
        if (IsWindow(h))
            notify(h, GetDlgCtrlID(h), GDI_ENGINE_RANGE_CHANGED);
    }
}

void release(HWND h, Extra &s) {
    const int old = s.down;
    const bool drag = s.drag;
    s.drag = false;
    s.down = -1;
    if (s.kind == Kind::Range) {
        if (drag)
            InvalidateRect(h, nullptr, FALSE);
    } else
        invalidate_part(h, s, old);
    if (GetCapture() == h)
        ReleaseCapture();
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<Extra *>(ref);
    switch (m) {
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, proc, id);
        delete s;
        return DefSubclassProc(h, m, w, l);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { paint(h, dc, *s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { paint(h, dc, *s); });
        return 0;
    case WM_GETDLGCODE:
        if (l) {
            auto msg = reinterpret_cast<const MSG *>(l);
            if (msg->message == WM_KEYDOWN && (msg->wParam == VK_RETURN || msg->wParam == VK_SPACE))
                return DLGC_WANTMESSAGE;
        }
        return DLGC_WANTARROWS | DLGC_WANTCHARS | DLGC_BUTTON;
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        if (l)
            InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_MOUSEMOVE: {
        if (s->kind == Kind::Range) {
            if (s->drag && GetCapture() == h)
                range_mouse(h, *s, GET_X_LPARAM(l));
            return 0;
        }
        int i = hit(h, *s, {GET_X_LPARAM(l), GET_Y_LPARAM(l)});
        if (i != s->hot) {
            const int old = s->hot;
            s->hot = i;
            TRACKMOUSEEVENT tr{sizeof(tr), TME_LEAVE, h, 0};
            TrackMouseEvent(&tr);
            invalidate_parts(h, *s, old, i);
            if (s->kind == Kind::Toolbar)
                set_gdi_engine_tooltip(h, i >= 0 ? s->items[i].tip.c_str() : nullptr);
        }
        return 0;
    }
    case WM_MOUSELEAVE: {
        const int old = s->hot;
        s->hot = -1;
        invalidate_part(h, *s, old);
        return 0;
    }
    case WM_LBUTTONDOWN:
        if (!IsWindowEnabled(h))
            return 0;
        SetFocus(h);
        if (get(h) != s)
            return 0;
        if (s->kind == Kind::Range) {
            RECT r{};
            GetClientRect(h, &r);
            int p = padding(h, r), width = r.right - 2 * p;
            int a = p + slider_offset(s->range.lower, s->range.minimum, s->range.maximum, width),
                b = p + slider_offset(s->range.upper, s->range.minimum, s->range.maximum, width),
                x = GET_X_LPARAM(l);
            if (a == b)
                s->upper = x > a ? true : x < a ? false : !s->upper;
            else
                s->upper = std::abs(x - b) < std::abs(x - a);
            SetCapture(h);
            if (get(h) != s)
                return 0;
            s->drag = GetCapture() == h;
            InvalidateRect(h, nullptr, FALSE);
            if (s->drag)
                range_mouse(h, *s, x);
            return 0;
        }
        s->down = hit(h, *s, {GET_X_LPARAM(l), GET_Y_LPARAM(l)});
        if (s->down >= 0) {
            const int old = s->focus;
            s->focus = s->down;
            SetCapture(h);
            if (get(h) != s)
                return 0;
            invalidate_part(h, *s, s->down);
            invalidate_parts(h, *s, old, s->focus);
        }
        return 0;
    case WM_LBUTTONUP: {
        int i = s->kind == Kind::Range ? -1 : hit(h, *s, {GET_X_LPARAM(l), GET_Y_LPARAM(l)});
        bool fire = i >= 0 && i == s->down && GetCapture() == h;
        release(h, *s);
        if (fire && get(h) == s)
            choose(h, *s, i);
        return 0;
    }
    case WM_CAPTURECHANGED: {
        const int old = s->down;
        const bool drag = s->drag;
        s->drag = false;
        s->down = -1;
        if (s->kind == Kind::Range) {
            if (drag)
                InvalidateRect(h, nullptr, FALSE);
        } else
            invalidate_part(h, *s, old);
        return 0;
    }
    case WM_CANCELMODE:
        release(h, *s);
        return 0;
    case WM_KEYDOWN:
        if (!IsWindowEnabled(h))
            return 0;
        if (s->kind == Kind::Range) {
            bool change = false;
            if (w == VK_SPACE) {
                s->upper = !s->upper;
                InvalidateRect(h, nullptr, FALSE);
                return 0;
            }
            if (w == VK_LEFT || w == VK_DOWN || w == VK_RIGHT || w == VK_UP)
                change = s->range.advance(s->upper, w == VK_LEFT || w == VK_DOWN ? -1 : 1);
            else if (w == VK_HOME || w == VK_END)
                change = s->range.move(s->upper, w == VK_HOME ? s->range.minimum : s->range.maximum);
            else
                break;
            if (change) {
                InvalidateRect(h, nullptr, FALSE);
                notify(h, GetDlgCtrlID(h), GDI_ENGINE_RANGE_CHANGED);
            }
            return 0;
        }
        if (w == VK_LEFT || w == VK_RIGHT || w == VK_HOME || w == VK_END ||
            (s->vertical && (w == VK_UP || w == VK_DOWN))) {
            int i = w == VK_HOME  ? -1
                    : w == VK_END ? count(*s)
                                  : s->focus,
                dir = w == VK_LEFT || w == VK_UP || w == VK_END ? -1 : 1;
            for (i += dir; i >= 0 && i < count(*s); i += dir)
                if (usable(*s, i)) {
                    const int old = s->focus;
                    s->focus = i;
                    invalidate_parts(h, *s, old, i);
                    if (s->kind == Kind::Segment)
                        choose(h, *s, i);
                    break;
                }
            return 0;
        }
        if (w == VK_SPACE || w == VK_RETURN) {
            choose(h, *s, s->focus);
            return 0;
        }
        if (s->kind == Kind::Split && w == VK_DOWN) {
            choose(h, *s, 1);
            return 0;
        }
        break;
    case BM_CLICK:
        if (s->kind != Kind::Range)
            choose(h, *s, s->focus);
        return 0;
    case WM_ENABLE:
    case WM_SHOWWINDOW:
        if (!w) {
            release(h, *s);
            if (get(h) != s)
                return 0;
        }
        [[fallthrough]];
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_SIZE:
    case WM_DPICHANGED_AFTERPARENT:
    case WM_SYSCOLORCHANGE:
    case WM_SETTINGCHANGE:
    case WM_UPDATEUISTATE:
        InvalidateRect(h, nullptr, FALSE);
        break;
    default:
        if (m == gdi_engine_theme_changed())
            InvalidateRect(h, nullptr, FALSE);
        break;
    }
    return DefSubclassProc(h, m, w, l);
}

HWND make(HWND p, int id, std::unique_ptr<Extra> s, const wchar_t *text) noexcept {
    if (!p || id <= 0 || id > 65535 || GetDlgItem(p, id) ||
        GetWindowThreadProcessId(p, nullptr) != GetCurrentThreadId())
        return nullptr;
    auto h =
        CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 1, 1, p,
                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    if (!h)
        return nullptr;
    if (!SetWindowSubclass(h, proc, extra_id, reinterpret_cast<DWORD_PTR>(s.get()))) {
        DestroyWindow(h);
        return nullptr;
    }
    s.release();
    return h;
}
}

bool is_gdi_extra_control(HWND h) noexcept {
    return get(h) != nullptr;
}

HWND create_range_slider(HWND p, int id, const RangeValues &v) noexcept {
    if (!v.valid())
        return nullptr;
    auto s = std::unique_ptr<Extra>(new (std::nothrow) Extra{Kind::Range});
    if (!s)
        return nullptr;
    s->range = v;
    return make(p, id, std::move(s), L"Rango: espacio cambia el límite activo");
}

bool get_range_slider(HWND h, RangeValues &v) noexcept {
    auto s = get(h);
    if (!s || s->kind != Kind::Range)
        return false;
    v = s->range;
    return true;
}

bool set_range_slider(HWND h, const RangeValues &v) noexcept {
    auto s = get(h);
    if (!s || s->kind != Kind::Range || !v.valid())
        return false;
    if (s->range.minimum == v.minimum && s->range.maximum == v.maximum && s->range.lower == v.lower &&
        s->range.upper == v.upper && s->range.step == v.step)
        return true;
    s->range = v;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

HWND create_segmented(HWND p, int id, const wchar_t *const *labels, int n, int selected) noexcept {
    if (!labels || n < 1 || n > 64 || selected < 0 || selected >= n)
        return nullptr;
    try {
        auto s = std::make_unique<Extra>(Extra{Kind::Segment});
        s->selected = s->focus = selected;
        s->items.reserve(n);
        for (int i = 0; i < n; ++i) {
            if (!labels[i])
                return nullptr;
            s->items.push_back({static_cast<unsigned>(i + 1), labels[i]});
        }
        return make(p, id, std::move(s), L"Selector segmentado");
    } catch (...) {
        return nullptr;
    }
}

int segmented_selection(HWND h) noexcept {
    auto s = get(h);
    return s && s->kind == Kind::Segment ? s->selected : -1;
}

bool set_segmented_selection(HWND h, int i) noexcept {
    auto s = get(h);
    if (!s || s->kind != Kind::Segment || !usable(*s, i))
        return false;
    const int old = s->selected, focus = s->focus;
    s->selected = s->focus = i;
    invalidate_parts(h, *s, old, i);
    invalidate_parts(h, *s, focus, i);
    return true;
}

HWND create_split_button(HWND p, int id, const wchar_t *label, unsigned primary, const PopupItem *menu,
                         int n) noexcept {
    if (!label || !primary || primary > 65535 || !menu || n < 1 || n > 4096)
        return nullptr;
    try {
        auto s = std::make_unique<Extra>(Extra{Kind::Split});
        s->items.push_back({primary, label});
        s->menu = menu;
        s->menu_count = n;
        return make(p, id, std::move(s), label);
    } catch (...) {
        return nullptr;
    }
}

HWND create_toolbar(HWND p, int id, const ToolbarItem *items, int n) noexcept {
    if (!items || n < 1 || n > 64)
        return nullptr;
    try {
        auto s = std::make_unique<Extra>(Extra{Kind::Toolbar});
        s->focus = -1;
        s->items.reserve(n);
        for (int i = 0; i < n; ++i) {
            const auto &v = items[i];
            if (v.id > 65535 || (v.id && !v.label && !v.icon))
                return nullptr;
            for (const auto &it : s->items)
                if (v.id && it.id == v.id)
                    return nullptr;
            s->items.push_back(
                {v.id, v.label ? v.label : L"", v.tooltip ? v.tooltip : L"", v.icon, v.enabled});
            if (s->focus < 0 && v.id && v.enabled)
                s->focus = i;
        }
        return make(p, id, std::move(s), L"Barra de herramientas");
    } catch (...) {
        return nullptr;
    }
}

bool toolbar_enable(HWND h, unsigned action, bool enabled) noexcept {
    auto s = get(h);
    if (!s || s->kind != Kind::Toolbar || !action)
        return false;
    for (auto &it : s->items)
        if (it.id == action) {
            it.enabled = enabled;
            InvalidateRect(h, nullptr, FALSE);
            return true;
        }
    return false;
}
}

namespace gdi_engine {
bool set_segment_icon(HWND h, int i, PopupIconPainter icon) noexcept {
    auto s = get(h);
    if (!s || s->kind != Kind::Segment || !usable(*s, i))
        return false;
    if (s->items[i].icon != icon) {
        s->items[i].icon = icon;
        invalidate_part(h, *s, i);
    }
    return true;
}

HWND create_navigation(HWND p, int id, const wchar_t *const *labels, int n, int selected) noexcept {
    auto h = create_segmented(p, id, labels, n, selected);
    if (auto s = get(h))
        s->vertical = true;
    return h;
}

bool set_navigation_compact(HWND h, bool compact) noexcept {
    auto s = get(h);
    if (!s || !s->vertical)
        return false;
    if (s->compact != compact) {
        s->compact = compact;
        InvalidateRect(h, nullptr, FALSE);
    }
    return true;
}
}
