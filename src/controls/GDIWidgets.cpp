#include "GDIWidgets.hpp"
#include "GDILoading.hpp"
#include <cmath>
#include "GDISmoothControls.hpp"
#include "GDIAdvancedModel.hpp"
#include "GDIGridModel.hpp"
#include <windowsx.h>
#include <string>
#include <new>

namespace gdi_engine {
namespace {
constexpr UINT_PTR radio_id = 0x590, progress_id = 0x591, expand_id = 0x594;

HWND child(HWND p, int id, const wchar_t *cls, const wchar_t *text, DWORD style, DWORD ex = 0) {
    if (!p || id < 1 || id > 65535 || GetDlgItem(p, id) ||
        GetWindowThreadProcessId(p, nullptr) != GetCurrentThreadId())
        return nullptr;
    auto h = CreateWindowExW(ex, cls, text ? text : L"", WS_CHILD | WS_VISIBLE | style, 0, 0, 1, 1, p,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr),
                             nullptr);
    if (h) {
        auto f = SendMessageW(p, WM_GETFONT, 0, 0);
        SendMessageW(h, WM_SETFONT, f ? f : reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),
                     FALSE);
    }
    return h;
}

void paint_radio(HWND h, HDC dc, bool hover) {
    if (!dc)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto t = control_theme_for_window(h);
    auto d = window_dpi(h);
    DrawContext c(dc, d, t);
    c.background(r);
    const bool enabled = IsWindowEnabled(h) != FALSE,
               checked = SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const int rad = std::min<int>(scale(8, d), r.bottom / 2 - 1), x = scale(4, d) + rad, y = r.bottom / 2;
    if (rad > 0 && r.right > x + rad) {
        const bool focused = keyboard_focus_visible(h);
        const auto edge = !enabled ? t.muted : (checked || focused || hover) ? t.accent : t.border;
        smooth_controls::disc(dc, x, y, rad, t.background, enabled ? t.surface : t.disabled, edge,
                              focused ? std::max(2, scale(2, d)) : std::max(1, scale(1, d)),
                              checked ? std::max(1, rad * 5 / 9) : 0);
    }
    wchar_t text[512]{};
    GetWindowTextW(h, text, 512);
    r.left = x + rad + scale(6, d);
    auto f = reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0));
    c.text(r, text, f, enabled ? t.text : t.muted);
}

LRESULT CALLBACK radio_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, radio_proc, id);
        return DefSubclassProc(h, m, w, l);
    }
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_MOUSEMOVE && !ref) {
        TRACKMOUSEEVENT e{sizeof(e), TME_LEAVE, h, 0};
        if (TrackMouseEvent(&e)) {
            SetWindowSubclass(h, radio_proc, id, 1);
            InvalidateRect(h, nullptr, FALSE);
        }
    }
    if (m == WM_MOUSELEAVE && ref) {
        SetWindowSubclass(h, radio_proc, id, 0);
        InvalidateRect(h, nullptr, FALSE);
    }
    if (m == WM_PAINT) {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { paint_radio(h, dc, ref != 0); });
        return 0;
    }
    if (m == WM_PRINTCLIENT) {
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { paint_radio(h, dc, ref != 0); });
        return 0;
    }
    auto result = DefSubclassProc(h, m, w, l);
    switch (m) {
    case BM_SETCHECK:
    case BM_SETSTATE:
    case WM_SETTEXT:
    case WM_SETFONT:
    case WM_ENABLE:
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_UPDATEUISTATE:
    case WM_DPICHANGED_AFTERPARENT:
    case WM_SETTINGCHANGE:
    case WM_SYSCOLORCHANGE:
    case WM_THEMECHANGED:
        if (IsWindow(h))
            InvalidateRect(h, nullptr, FALSE);
        break;
    default:
        if (m == gdi_engine_theme_changed() && IsWindow(h))
            InvalidateRect(h, nullptr, FALSE);
        break;
    }
    return result;
}

struct ProgressControl {
    ProgressModel model;
    HFONT font = nullptr;
    unsigned phase = 500;
};

LRESULT CALLBACK progress_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

ProgressControl *progress_state(HWND h) noexcept {
    DWORD_PTR ref = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, progress_proc, progress_id, &ref)
               ? reinterpret_cast<ProgressControl *>(ref)
               : nullptr;
}

void stop_progress(HWND h, ProgressControl &) noexcept {
    set_loading_animation(h, false);
}

LoadingStyle progress_style(const ProgressControl &s) noexcept {
    LoadingStyle style;
    style.fps = s.model.options.animation_fps;
    style.period_ms = s.model.options.animation_period_ms;
    return style;
}

void sync_progress(HWND h, ProgressControl &s) noexcept {
    if (!s.model.animates(true, IsWindowEnabled(h) != FALSE)) {
        stop_progress(h, s);
        return;
    }
    RECT r{};
    GetClientRect(h, &r);
    if (r.right <= r.left || r.bottom <= r.top) {
        stop_progress(h, s);
        return;
    }
    set_loading_animation(h, true, r, progress_style(s));
}

void paint_progress(HWND h, HDC dc, ProgressControl &s) {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto t = control_theme_for_window(h);
    auto d = window_dpi(h);
    const bool enabled = IsWindowEnabled(h) != FALSE;
    if (s.model.options.shape == ProgressShape::Ring || s.model.options.shape == ProgressShape::Semicircle) {
        DrawContext c(dc, d, t);
        c.background(r);
        paint_progress_ring(dc, r, d, t, s.model, s.phase, s.font, enabled);
    } else
        DrawContext(dc, d, t).progress(r, s.model, s.phase, s.font, enabled);
}

int native_progress_status(ProgressStatus s) noexcept {
    return s == ProgressStatus::Error ? PBST_ERROR : s == ProgressStatus::Paused ? PBST_PAUSED : PBST_NORMAL;
}

LRESULT CALLBACK progress_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<ProgressControl *>(ref);
    auto &model = s->model;
    auto repaint = [&] {
        sync_progress(h, *s);
        InvalidateRect(h, nullptr, FALSE);
    };
    switch (m) {
    case WM_NCDESTROY:
        stop_progress(h, *s);
        RemoveWindowSubclass(h, progress_proc, id);
        delete s;
        return DefSubclassProc(h, m, w, l);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        sync_progress(h, *s);
        if (loading_animation_active(h))
            s->phase = loading_phase(GetTickCount64(), progress_style(*s));
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { paint_progress(h, dc, *s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { paint_progress(h, dc, *s); });
        return 0;

    case WM_SHOWWINDOW:
        if (!w)
            stop_progress(h, *s);
        break;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        if (l)
            InvalidateRect(h, nullptr, FALSE);
        return 0;
    case PBM_GETPOS:
        return model.value;
    case PBM_GETRANGE:
        if (l) {
            auto r = reinterpret_cast<PBRANGE *>(l);
            r->iLow = model.low;
            r->iHigh = model.high;
        }
        return w ? model.low : model.high;
    case PBM_SETRANGE:
    case PBM_SETRANGE32: {
        auto old = MAKELRESULT(model.low, model.high);
        const int low = m == PBM_SETRANGE ? static_cast<int>(LOWORD(l)) : static_cast<int>(w);
        const int high = m == PBM_SETRANGE ? static_cast<int>(HIWORD(l)) : static_cast<int>(l);
        if (model.set_range(low, high))
            repaint();
        return old;
    }
    case PBM_SETPOS: {
        const auto old = model.set_value(static_cast<int>(w));
        if (old != model.value)
            repaint();
        return old;
    }
    case PBM_DELTAPOS:
    case PBM_STEPIT: {
        const auto old = model.advance(m == PBM_STEPIT ? model.step : static_cast<int>(w));
        if (old != model.value)
            repaint();
        return old;
    }
    case PBM_SETSTEP: {
        auto old = model.step;
        model.step = static_cast<int>(w);
        return old;
    }
    case PBM_GETSTEP:
        return model.step;
    case PBM_GETSTATE:
        return native_progress_status(model.options.status);
    case PBM_SETSTATE: {
        auto old = native_progress_status(model.options.status);
        if (w == PBST_NORMAL || w == PBST_ERROR || w == PBST_PAUSED) {
            model.options.status = w == PBST_ERROR    ? ProgressStatus::Error
                                   : w == PBST_PAUSED ? ProgressStatus::Paused
                                                      : ProgressStatus::Normal;
            repaint();
        }
        return old;
    }
    case PBM_SETMARQUEE:
        model.options.mode = w ? ProgressMode::Indeterminate : ProgressMode::Determinate;
        if (w && l > 0) {
            const auto interval = std::clamp<LPARAM>(l, 16, 1000);
            model.options.animation_fps = static_cast<unsigned>(1000 / interval);
        }
        repaint();
        return TRUE;
    }
    auto result = DefSubclassProc(h, m, w, l);
    if (progress_state(h) == s) {
        switch (m) {
        case WM_SHOWWINDOW:
            if (!w) {
                stop_progress(h, *s);
                break;
            }
            repaint();
            break;
        case WM_WINDOWPOSCHANGED:
        case WM_SIZE:
        case WM_ENABLE:
        case WM_DPICHANGED_AFTERPARENT:
        case WM_SETTINGCHANGE:
        case WM_SYSCOLORCHANGE:
        case WM_THEMECHANGED:
            repaint();
            break;
        default:
            if (m == gdi_engine_theme_changed())
                repaint();
            break;
        }
    }
    return result;
}

struct GDITabs {
    struct Item {
        std::wstring text;
        LPARAM param = 0;
        WidgetIconPainter icon = nullptr;
    };

    std::vector<Item> items;
    int selected = 0, hot = -1;
    int height = 36;
    bool vertical_icon = false;
    HFONT font = nullptr;
};

constexpr UINT_PTR own_tabs_id = 0x59A;
LRESULT CALLBACK own_tabs_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

GDITabs *own_tabs(HWND h) {
    DWORD_PTR p = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, own_tabs_proc, own_tabs_id, &p)
               ? reinterpret_cast<GDITabs *>(p)
               : nullptr;
}

RECT own_tab_rect(HWND h, GDITabs &s, int i) {
    RECT r{};
    GetClientRect(h, &r);
    int n = static_cast<int>(s.items.size()), width = r.right;
    r.left = tab_edge(i, width, n);
    r.right = tab_edge(i + 1, width, n);
    r.bottom = std::min<LONG>(r.bottom, scale(s.height, window_dpi(h)));
    return r;
}

void tab_dirty(HWND h, GDITabs &s, int i) {
    if (i >= 0 && i < static_cast<int>(s.items.size())) {
        auto r = own_tab_rect(h, s, i);
        InvalidateRect(h, &r, FALSE);
    }
}

void tab_choose(HWND h, GDITabs &s, int i) {
    if (i < 0 || i >= static_cast<int>(s.items.size()) || i == s.selected || !IsWindowEnabled(h))
        return;
    NMHDR n{h, static_cast<UINT_PTR>(GetDlgCtrlID(h)), TCN_SELCHANGING};
    if (SendMessageW(GetParent(h), WM_NOTIFY, n.idFrom, reinterpret_cast<LPARAM>(&n)))
        return;
    auto now = own_tabs(h);
    if (now != &s || i >= static_cast<int>(s.items.size()))
        return;
    int old = s.selected;
    s.selected = i;
    tab_dirty(h, s, old);
    tab_dirty(h, s, i);
    n.code = TCN_SELCHANGE;
    SendMessageW(GetParent(h), WM_NOTIFY, n.idFrom, reinterpret_cast<LPARAM>(&n));
}

void own_tab_paint(HWND h, HDC dc, GDITabs &s) {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto t = control_theme_for_window(h);
    auto d = window_dpi(h);
    DrawContext c(dc, d, t);
    c.background(r);
    bool enabled = IsWindowEnabled(h) != FALSE;
    for (int i = 0; i < static_cast<int>(s.items.size()); ++i) {
        auto b = own_tab_rect(h, s, i);
        if (!RectVisible(dc, &b))
            continue;
        InflateRect(&b, -1, -1);
        if (b.right <= b.left || b.bottom <= b.top)
            continue;
        bool active = i == s.selected;
        auto colors =
            control_colors(t, {!enabled, i == s.hot, false, active && keyboard_focus_visible(h), active});
        paint_focus_frame(dc, b, d, scale(control_radius, d) / 2, t, colors.paper, colors.border,
                          active && keyboard_focus_visible(h));
        RECT label = b;
        if (auto icon = s.items[i].icon) {
            int n = std::min({scale(24, d), static_cast<int>(b.right - b.left) / 2,
                              static_cast<int>(b.bottom - b.top) / (s.vertical_icon ? 2 : 1)});
            if (n > 0) {
                RECT a = s.vertical_icon ? RECT{(b.left + b.right - n) / 2, b.top + 1,
                                                (b.left + b.right + n) / 2, b.top + 1 + n}
                                         : RECT{b.left + 2, (b.top + b.bottom - n) / 2, b.left + 2 + n,
                                                (b.top + b.bottom + n) / 2};
                try {
                    icon(dc, a, colors.ink, colors.paper);
                } catch (...) {}
                if (s.vertical_icon)
                    label.top = a.bottom;
                else
                    label.left = a.right + 2;
            }
        }
        c.text(label, s.items[i].text.c_str(), s.font, colors.ink,
               DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
}

LRESULT CALLBACK own_tabs_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR p) {
    auto s = reinterpret_cast<GDITabs *>(p);
    int n = static_cast<int>(s->items.size());
    switch (m) {
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, own_tabs_proc, id);
        delete s;
        return DefSubclassProc(h, m, w, l);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope paint(h);
        paint_frame(h, paint.dc(), [&](HDC dc) { own_tab_paint(h, dc, *s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { own_tab_paint(h, dc, *s); });
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case TCM_GETITEMCOUNT:
        return n;
    case TCM_GETCURSEL:
        return s->selected;
    case TCM_SETCURSEL: {
        int old = s->selected, i = static_cast<int>(w);
        if (i < -1 || i >= n)
            return -1;
        s->selected = i;
        tab_dirty(h, *s, old);
        tab_dirty(h, *s, i);
        return old;
    }
    case TCM_GETITEMRECT:
        if (w >= static_cast<WPARAM>(n) || !l)
            return FALSE;
        *reinterpret_cast<RECT *>(l) = own_tab_rect(h, *s, static_cast<int>(w));
        return TRUE;
    case TCM_GETITEMW: {
        if (w >= static_cast<WPARAM>(n) || !l)
            return FALSE;
        auto a = reinterpret_cast<TCITEMW *>(l);
        if (a->mask & ~(TCIF_TEXT | TCIF_PARAM))
            return FALSE;
        if ((a->mask & TCIF_TEXT) && a->pszText && a->cchTextMax > 0)
            lstrcpynW(a->pszText, s->items[w].text.c_str(), a->cchTextMax);
        if (a->mask & TCIF_PARAM)
            a->lParam = s->items[w].param;
        return TRUE;
    }
    case TCM_INSERTITEMW:
    case TCM_SETITEMW: {
        bool insert = m == TCM_INSERTITEMW;
        auto a = reinterpret_cast<TCITEMW *>(l);
        if (!a || w > static_cast<WPARAM>(n) || (!insert && w == static_cast<WPARAM>(n)) ||
            (insert && n >= 256) || (a->mask & ~(TCIF_TEXT | TCIF_PARAM)))
            return insert ? -1 : FALSE;
        try {
            GDITabs::Item v = insert ? GDITabs::Item{} : s->items[w];
            if (a->mask & TCIF_TEXT) {
                if (a->pszText == LPSTR_TEXTCALLBACKW)
                    return insert ? -1 : FALSE;
                v.text = a->pszText ? a->pszText : L"";
            }
            if (a->mask & TCIF_PARAM)
                v.param = a->lParam;
            if (insert) {
                s->items.insert(s->items.begin() + w, std::move(v));
                if (n == 0)
                    s->selected = 0;
                else if (s->selected >= static_cast<int>(w))
                    ++s->selected;
            } else
                s->items[w] = std::move(v);
        } catch (...) {
            return insert ? -1 : FALSE;
        }
        InvalidateRect(h, nullptr, FALSE);
        return insert ? static_cast<LRESULT>(w) : TRUE;
    }
    case TCM_DELETEITEM:
        if (w >= static_cast<WPARAM>(n))
            return FALSE;
        s->items.erase(s->items.begin() + w);
        if (s->selected > static_cast<int>(w))
            --s->selected;
        else if (s->selected == static_cast<int>(w))
            s->selected = std::min(s->selected, n - 2);
        s->hot = -1;
        InvalidateRect(h, nullptr, FALSE);
        return TRUE;
    case TCM_DELETEALLITEMS:
        s->items.clear();
        s->selected = s->hot = -1;
        InvalidateRect(h, nullptr, FALSE);
        return TRUE;
    case TCM_ADJUSTRECT:
        if (l) {
            auto r = reinterpret_cast<RECT *>(l);
            r->top += w ? -scale(s->height, window_dpi(h)) : scale(s->height, window_dpi(h));
        }
        return 0;
    case WM_GETDLGCODE:
        if (l) {
            auto a = reinterpret_cast<MSG *>(l);
            if (a->wParam == VK_HOME || a->wParam == VK_END)
                return DLGC_WANTMESSAGE;
        }
        return DLGC_WANTARROWS;
    case WM_KEYDOWN:
        if (n) {
            int i = s->selected;
            switch (w) {
            case VK_LEFT:
            case VK_UP:
                i = std::max(0, i - 1);
                break;
            case VK_RIGHT:
            case VK_DOWN:
                i = std::min(n - 1, i + 1);
                break;
            case VK_HOME:
                i = 0;
                break;
            case VK_END:
                i = n - 1;
                break;
            default:
                return DefSubclassProc(h, m, w, l);
            }
            tab_choose(h, *s, i);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(h)) {
            SetFocus(h);
            if (own_tabs(h) != s)
                return 0;
            RECT r{};
            GetClientRect(h, &r);
            if (GET_Y_LPARAM(l) >= 0 && GET_Y_LPARAM(l) < scale(s->height, window_dpi(h)))
                tab_choose(h, *s, tab_at(GET_X_LPARAM(l), r.right, n));
        }
        return 0;
    case WM_MOUSEMOVE: {
        RECT r{};
        GetClientRect(h, &r);
        int next =
            GET_Y_LPARAM(l) < scale(s->height, window_dpi(h)) ? tab_at(GET_X_LPARAM(l), r.right, n) : -1;
        if (next != s->hot) {
            int old = s->hot;
            s->hot = next;
            tab_dirty(h, *s, old);
            tab_dirty(h, *s, next);
        }
        TRACKMOUSEEVENT ev{sizeof(ev), TME_LEAVE, h, 0};
        TrackMouseEvent(&ev);
        return 0;
    }
    case WM_MOUSELEAVE: {
        int old = s->hot;
        s->hot = -1;
        tab_dirty(h, *s, old);
        return 0;
    }
    case WM_ENABLE:
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_UPDATEUISTATE:
    case WM_SIZE:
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

void paint_expand(HWND h, HDC dc) {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto t = control_theme_for_window(h);
    auto d = window_dpi(h);
    DrawContext c(dc, d, t);
    c.background(r);
    bool checked = SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED, enabled = IsWindowEnabled(h) != FALSE;
    auto state = SendMessageW(h, BM_GETSTATE, 0, 0);
    auto colors = control_colors(t, {!enabled, false, (state & BST_PUSHED) != 0, GetFocus() == h, false});
    paint_focus_frame(dc, r, d, scale(control_radius, d) / 2, t, colors.paper, colors.border,
                      keyboard_focus_visible(h));
    wchar_t text[512]{};
    GetWindowTextW(h, text, 512);
    RECT label = r;
    label.left += scale(10, d);
    label.right -= scale(25, d);
    c.text(label, text, reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0)), colors.ink);
    int x = r.right - scale(14, d), y = r.bottom / 2, n = scale(4, d);
    DcState pen(dc);
    if (pen && r.right > scale(25, d) && r.bottom > 2 * n) {
        SelectObject(dc, GetStockObject(DC_PEN));
        SetDCPenColor(dc, colors.ink);
        int dir = checked ? -1 : 1;
        POINT pts[] = {{x - n, y - dir * n / 2}, {x, y + dir * n / 2}, {x + n, y - dir * n / 2}};
        Polyline(dc, pts, 3);
    }
}

LRESULT CALLBACK expand_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, expand_proc, id);
        return DefSubclassProc(h, m, w, l);
    }
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_PAINT) {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { paint_expand(h, dc); });
        return 0;
    }
    if (m == WM_PRINTCLIENT) {
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { paint_expand(h, dc); });
        return 0;
    }
    auto result = DefSubclassProc(h, m, w, l);
    if (IsWindow(h))
        switch (m) {
        case BM_SETCHECK:
        case BM_SETSTATE:
        case WM_SETTEXT:
        case WM_SETFONT:
        case WM_ENABLE:
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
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
    return result;
}

}

HWND create_radio(HWND p, int id, const wchar_t *label, bool first, bool checked) noexcept {
    auto h = child(p, id, L"BUTTON", label, BS_AUTORADIOBUTTON | WS_TABSTOP | (first ? WS_GROUP : 0));
    if (h && !SetWindowSubclass(h, radio_proc, radio_id, 0)) {
        DestroyWindow(h);
        return nullptr;
    }
    if (h && checked)
        SendMessageW(h, BM_SETCHECK, BST_CHECKED, 0);
    return h;
}

HWND create_progress(HWND p, int id, int lo, int hi, int value) noexcept {
    return create_progress(p, id, lo, hi, value, {});
}

HWND create_progress(HWND p, int id, int lo, int hi, int value, const ProgressOptions &options) noexcept {
    if (lo >= hi)
        return nullptr;
    auto s = new (std::nothrow) ProgressControl;
    if (!s)
        return nullptr;
    s->model.set_range(lo, hi);
    s->model.set_value(value);
    s->model.options = options;
    auto h = child(p, id, L"STATIC", L"Progreso", 0);
    if (!h || !SetWindowSubclass(h, progress_proc, progress_id, reinterpret_cast<DWORD_PTR>(s))) {
        delete s;
        if (h)
            DestroyWindow(h);
        return nullptr;
    }
    s->font = reinterpret_cast<HFONT>(SendMessageW(p, WM_GETFONT, 0, 0));
    if (!s->font)
        s->font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    sync_progress(h, *s);
    InvalidateRect(h, nullptr, FALSE);
    return h;
}

bool set_progress_options(HWND h, const ProgressOptions &options) noexcept {
    auto s = progress_state(h);
    if (!s)
        return false;
    s->model.options = options;
    sync_progress(h, *s);
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool get_progress_options(HWND h, ProgressOptions &options) noexcept {
    auto s = progress_state(h);
    if (!s)
        return false;
    options = s->model.options;
    return true;
}

bool progress_animation_active(HWND h) noexcept {
    auto s = progress_state(h);
    return s && loading_animation_active(h);
}

HWND create_tabs(HWND p, int id, const wchar_t *const *labels, int count) noexcept {
    if (!labels || count < 1 || count > 256)
        return nullptr;
    auto s = new (std::nothrow) GDITabs;
    if (!s)
        return nullptr;
    try {
        s->items.reserve(count);
        for (int i = 0; i < count; ++i)
            s->items.push_back({labels[i] ? labels[i] : L"", 0});
    } catch (...) {
        delete s;
        return nullptr;
    }
    auto h = child(p, id, L"STATIC", L"Pestañas", WS_TABSTOP | SS_NOTIFY);
    if (!h) {
        delete s;
        return nullptr;
    }
    s->font = reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0));
    if (!SetWindowSubclass(h, own_tabs_proc, own_tabs_id, reinterpret_cast<DWORD_PTR>(s))) {
        delete s;
        DestroyWindow(h);
        return nullptr;
    }
    InvalidateRect(h, nullptr, FALSE);
    return h;
}

HWND create_expandable(HWND p, int id, const wchar_t *label, bool expanded) noexcept {
    auto h = child(p, id, L"BUTTON", label, WS_TABSTOP | BS_AUTOCHECKBOX | BS_PUSHLIKE);
    if (h && !SetWindowSubclass(h, expand_proc, expand_id, 0)) {
        DestroyWindow(h);
        return nullptr;
    }
    if (h)
        SendMessageW(h, BM_SETCHECK, expanded ? BST_CHECKED : BST_UNCHECKED, 0);
    return h;
}

bool sync_expandable(HWND toggle, HWND panel) noexcept {
    if (!toggle || !panel || toggle == panel || !IsWindow(toggle) || !IsWindow(panel) ||
        GetParent(toggle) != GetParent(panel))
        return false;
    const bool expanded = SendMessageW(toggle, BM_GETCHECK, 0, 0) == BST_CHECKED;
    auto f = GetFocus();
    if (!expanded && (f == panel || IsChild(panel, f)))
        SetFocus(toggle);
    if (!IsWindow(toggle) || !IsWindow(panel))
        return false;
    ShowWindow(panel, expanded ? SW_SHOWNA : SW_HIDE);
    return true;
}

int layout_expandable(HWND toggle, HWND panel, RECT bounds, unsigned d, int toggle_height, int panel_height,
                      int gap) noexcept {
    if (!toggle || !panel || toggle == panel || !IsWindow(toggle) || !IsWindow(panel) ||
        GetParent(toggle) != GetParent(panel) ||
        GetWindowThreadProcessId(toggle, nullptr) != GetCurrentThreadId() || toggle_height <= 0 ||
        panel_height < 0 || gap < 0 || bounds.right <= bounds.left || bounds.bottom <= bounds.top)
        return 0;
    const bool expanded = SendMessageW(toggle, BM_GETCHECK, 0, 0) == BST_CHECKED;
    int available = bounds.bottom - bounds.top;
    int th = std::min(available, scale(toggle_height, d));
    int spacing = expanded ? std::min(available - th, scale(gap, d)) : 0;
    int ph = expanded ? std::min(available - th - spacing, scale(panel_height, d)) : 0;
    place(toggle, bounds.left, bounds.top, bounds.right - bounds.left, th);
    if (!IsWindow(panel) || !IsWindow(toggle))
        return 0;
    if (ph > 0)
        place(panel, bounds.left, bounds.top + th + spacing, bounds.right - bounds.left, ph);
    if (IsWindow(toggle) && IsWindow(panel)) {
        if (ph > 0 || !expanded)
            sync_expandable(toggle, panel);
        else {
            auto f = GetFocus();
            if (f == panel || IsChild(panel, f))
                SetFocus(toggle);
            if (IsWindow(panel))
                ShowWindow(panel, SW_HIDE);
        }
    }
    return th + spacing + ph;
}

void paint_status(HDC dc, RECT r, unsigned d, const Theme &t, HFONT f, const wchar_t *left,
                  const wchar_t *right) noexcept {
    if (!dc || !RectVisible(dc, &r))
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    fill(dc, r, t.surface);
    fill(dc, {r.left, r.top, r.right, r.top + 1}, t.border);
    DrawContext c(dc, d, t);
    int mid = r.left + (r.right - r.left) * 2 / 3, pad = scale(8, d);
    c.text({r.left + pad, r.top, mid - pad, r.bottom}, left ? left : L"", f, t.text);
    c.text({mid, r.top, r.right - pad, r.bottom}, right ? right : L"", f, t.muted,
           DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void paint_progress_ring(HDC dc, RECT r, unsigned d, const Theme &t, int value, int low, int high) noexcept {
    ProgressModel model;
    if (!model.set_range(low, high))
        return;
    model.set_value(value);
    paint_progress_ring(dc, r, d, t, model);
}

void paint_progress_ring(HDC dc, RECT r, unsigned d, const Theme &t, const ProgressModel &model,
                         unsigned phase, HFONT font, bool enabled) noexcept {
    if (!dc || !RectVisible(dc, &r) || model.high <= model.low)
        return;
    const bool semi = model.options.shape == ProgressShape::Semicircle;
    const bool indeterminate = model.options.mode == ProgressMode::Indeterminate;
    const int thickness =
        std::max(1, scale(std::clamp(model.options.thickness ? model.options.thickness : 6, 1, 64), d));
    const double fraction =
        indeterminate
            ? 0.25
            : static_cast<double>(static_cast<std::int64_t>(std::clamp(model.value, model.low, model.high)) -
                                  model.low) /
                  (static_cast<std::int64_t>(model.high) - model.low);
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    const auto ink = progress_ink(t, model.options.status, enabled);
    RECT art = r;
    const bool outside = model.options.label == ProgressLabel::Outside;
    if (outside && r.bottom - r.top > scale(24, d))
        art.bottom -= scale(18, d);
    smooth_controls::ring(dc, art, thickness, fraction,
                          indeterminate ? (semi ? 3.141592653589793 * progress_semicircle_phase(phase)
                                                : 6.283185307179586 * (phase % 1000)) /
                                              1000.0
                                        : 0,
                          semi, model.options.segment_count(), model.options.radius != 0, t.background,
                          t.border, ink);
    if (model.options.show_label() && !indeterminate && art.right - art.left >= scale(32, d)) {
        const auto text = progress_percent_text(model.percent());
        RECT label = outside ? RECT{r.left, art.bottom, r.right, r.bottom} : art;
        if (semi && !outside)
            label.top += (art.bottom - art.top) / 2;
        DrawContext(dc, d, t).text(label, text.data(), font, enabled ? t.text : t.muted,
                                   DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
}

namespace {
constexpr UINT_PTR split_id = 0x59B, stack_id = 0x59C;

struct SplitState {
    HWND a = nullptr, b = nullptr;
    bool vertical = true;
    int ratio = 500, min_a = 80, min_b = 80;
    RECT bounds{};
    bool dragging = false;
};

LRESULT CALLBACK split_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

SplitState *split_state(HWND h) {
    DWORD_PTR p = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, split_proc, split_id, &p)
               ? reinterpret_cast<SplitState *>(p)
               : nullptr;
}

void do_split(HWND h, SplitState &s) {
    auto p = GetParent(h);
    if (!p || GetParent(s.a) != p || GetParent(s.b) != p)
        return;
    auto r = s.bounds;
    const auto first = s.a, second = s.b;
    const bool vertical = s.vertical;
    int w = std::max<LONG>(0, r.right - r.left), ht = std::max<LONG>(0, r.bottom - r.top);
    int extent = s.vertical ? w : ht, bar = std::min(extent, scale(8, window_dpi(h)));
    int a = split_extent(extent, bar, scale(s.min_a, window_dpi(h)), scale(s.min_b, window_dpi(h)), s.ratio),
        b = std::max(0, extent - bar - a);
    if (vertical) {
        place(first, r.left, r.top, a, ht);
        if (split_state(h) != &s)
            return;
        place(h, r.left + a, r.top, bar, ht);
        if (split_state(h) == &s && GetParent(second) == p)
            place(second, r.left + a + bar, r.top, b, ht);
    } else {
        place(first, r.left, r.top, w, a);
        if (split_state(h) != &s)
            return;
        place(h, r.left, r.top + a, w, bar);
        if (split_state(h) == &s && GetParent(second) == p)
            place(second, r.left, r.top + a + bar, w, b);
    }
}

void move_split(HWND h, SplitState &s, int ratio) {
    ratio = std::clamp(ratio, 0, 1000);
    if (s.ratio != ratio) {
        s.ratio = ratio;
        do_split(h, s);
    }
}

void split_paint(HWND h, HDC dc, SplitState &s) {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto t = control_theme_for_window(h);
    fill(dc, r, s.dragging ? t.selected : t.background);
    int x = (r.right + r.left) / 2, y = (r.bottom + r.top) / 2;
    int a = scale(2, window_dpi(h)), gap = scale(5, window_dpi(h));
    for (int i = -1; i <= 1; ++i) {
        int xx = x + (s.vertical ? 0 : i * gap), yy = y + (s.vertical ? i * gap : 0);
        fill(dc, {xx - a / 2, yy - a / 2, xx + a / 2 + 1, yy + a / 2 + 1},
             GetFocus() == h ? t.accent : t.muted);
    }
    if (keyboard_focus_visible(h))
        paint_focus_outline(dc, r, window_dpi(h), t.accent);
}

LRESULT CALLBACK split_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<SplitState *>(ref);
    switch (m) {
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, split_proc, id);
        delete s;
        return DefSubclassProc(h, m, w, l);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { split_paint(h, dc, *s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { split_paint(h, dc, *s); });
        return 0;
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, s->vertical ? IDC_SIZEWE : IDC_SIZENS));
        return TRUE;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS;
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(h)) {
            SetFocus(h);
            if (split_state(h) != s)
                return 0;
            SetCapture(h);
            if (GetCapture() == h) {
                s->dragging = true;
                InvalidateRect(h, nullptr, FALSE);
            }
        }
        return 0;
    case WM_MOUSEMOVE:
        if (s->dragging && GetCapture() == h) {
            POINT q{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            MapWindowPoints(h, GetParent(h), &q, 1);
            int extent = s->vertical ? s->bounds.right - s->bounds.left : s->bounds.bottom - s->bounds.top;
            int bar = scale(8, window_dpi(h)), available = extent - bar;
            if (available > 0) {
                int offset = (s->vertical ? q.x - s->bounds.left : q.y - s->bounds.top) - bar / 2;
                move_split(h, *s, MulDiv(std::clamp(offset, 0, available), 1000, available));
            }
            return 0;
        }
        break;
    case WM_LBUTTONUP:
    case WM_CANCELMODE:
    case WM_CAPTURECHANGED:
        s->dragging = false;
        if (GetCapture() == h)
            ReleaseCapture();
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_KEYDOWN:
        if (IsWindowEnabled(h) &&
            (w == (s->vertical ? VK_LEFT : VK_UP) || w == (s->vertical ? VK_RIGHT : VK_DOWN))) {
            move_split(h, *s, s->ratio + (w == VK_LEFT || w == VK_UP ? -20 : 20));
            return 0;
        }
        break;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_UPDATEUISTATE:
    case WM_ENABLE:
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

struct StackState {
    std::vector<ExpandableSection> sections;
    RECT margins{};
    int gap = 4;
    bool busy = false;
    int height = 0;
};

LRESULT CALLBACK stack_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

StackState *stack_state(HWND h) {
    DWORD_PTR p = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, stack_proc, stack_id, &p)
               ? reinterpret_cast<StackState *>(p)
               : nullptr;
}

int stack_layout(HWND h, StackState &s) {
    if (s.busy)
        return s.height;
    s.busy = true;
    RECT r{};
    GetClientRect(h, &r);
    auto d = window_dpi(h);
    r.left = scale(s.margins.left, d);
    r.top = scale(s.margins.top, d);
    r.right -= scale(s.margins.right, d);
    r.bottom -= scale(s.margins.bottom, d);
    int y = r.top;
    for (auto a : s.sections) {
        if (GetParent(a.toggle) != h || GetParent(a.panel) != h)
            continue;
        int ht = scale(a.toggle_height, d), ph = scale(a.panel_height, d), spacing = scale(s.gap, d);
        bool expanded = SendMessageW(a.toggle, BM_GETCHECK, 0, 0) == BST_CHECKED;
        place(a.toggle, r.left, y, std::max<LONG>(1, r.right - r.left), ht);
        if (stack_state(h) != &s)
            return 0;
        y += ht;
        if (expanded) {
            y += spacing;
            place(a.panel, r.left, y, std::max<LONG>(1, r.right - r.left), ph);
            if (stack_state(h) != &s)
                return 0;
            y += ph;
        }
        sync_expandable(a.toggle, a.panel);
        if (stack_state(h) != &s)
            return 0;
        y += spacing;
    }
    s.height = std::max<int>(0, y - r.top);
    s.busy = false;
    return s.height;
}

LRESULT CALLBACK stack_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<StackState *>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, stack_proc, id);
        delete s;
        return DefSubclassProc(h, m, w, l);
    }
    if (m == WM_COMMAND && HIWORD(w) == BN_CLICKED) {
        for (auto a : s->sections)
            if (a.toggle == reinterpret_cast<HWND>(l)) {
                stack_layout(h, *s);
                break;
            }
    }
    if (!IsWindow(h))
        return 0;
    auto result = DefSubclassProc(h, m, w, l);
    if (stack_state(h) == s && (m == WM_SIZE || m == WM_DPICHANGED_AFTERPARENT || m == WM_DPICHANGED))
        stack_layout(h, *s);
    return result;
}
}

HWND create_splitter(HWND p, int id, HWND a, HWND b, bool vertical, int ratio, int min_a,
                     int min_b) noexcept {
    if (!p || !a || !b || a == b || GetParent(a) != p || GetParent(b) != p || min_a < 0 || min_b < 0 ||
        min_a > 8192 || min_b > 8192)
        return nullptr;
    auto s = new (std::nothrow) SplitState;
    if (!s)
        return nullptr;
    s->a = a;
    s->b = b;
    s->vertical = vertical;
    s->ratio = std::clamp(ratio, 0, 1000);
    s->min_a = min_a;
    s->min_b = min_b;
    auto h = child(p, id, L"STATIC", L"Separador", WS_TABSTOP | SS_NOTIFY);
    if (!h || !SetWindowSubclass(h, split_proc, split_id, reinterpret_cast<DWORD_PTR>(s))) {
        delete s;
        if (h)
            DestroyWindow(h);
        return nullptr;
    }
    GetClientRect(p, &s->bounds);
    do_split(h, *s);
    return h;
}

bool layout_splitter(HWND h, RECT bounds) noexcept {
    auto s = split_state(h);
    if (!s || bounds.right < bounds.left || bounds.bottom < bounds.top)
        return false;
    s->bounds = bounds;
    do_split(h, *s);
    return true;
}

int splitter_ratio(HWND h) noexcept {
    auto s = split_state(h);
    return s ? s->ratio : -1;
}

bool set_splitter_ratio(HWND h, int ratio) noexcept {
    auto s = split_state(h);
    if (!s || ratio < 0 || ratio > 1000)
        return false;
    move_split(h, *s, ratio);
    return true;
}

bool bind_expandable_stack(HWND h, const ExpandableSection *sections, int count, RECT margins,
                           int gap) noexcept {
    if (!h || count < 0 || count > 256 || gap < 0 || gap > 1024 ||
        GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    auto old = stack_state(h);
    if (!count) {
        if (old) {
            if (old->busy)
                return false;
            RemoveWindowSubclass(h, stack_proc, stack_id);
            delete old;
        }
        return true;
    }
    if (old || !sections || margins.left < 0 || margins.top < 0 || margins.right < 0 || margins.bottom < 0 ||
        margins.left > 8192 || margins.top > 8192 || margins.right > 8192 || margins.bottom > 8192)
        return false;
    for (int i = 0; i < count; ++i)
        if (!sections[i].toggle || !sections[i].panel || sections[i].toggle == sections[i].panel ||
            GetParent(sections[i].toggle) != h || GetParent(sections[i].panel) != h ||
            sections[i].toggle_height < 1 || sections[i].panel_height < 1 ||
            sections[i].toggle_height > 8192 || sections[i].panel_height > 8192)
            return false;
    auto s = new (std::nothrow) StackState;
    if (!s)
        return false;
    try {
        s->sections.assign(sections, sections + count);
    } catch (...) {
        delete s;
        return false;
    }
    s->margins = margins;
    s->gap = gap;
    if (!SetWindowSubclass(h, stack_proc, stack_id, reinterpret_cast<DWORD_PTR>(s))) {
        delete s;
        return false;
    }
    stack_layout(h, *s);
    return true;
}

int reflow_expandable_stack(HWND h) noexcept {
    auto s = stack_state(h);
    return s ? stack_layout(h, *s) : -1;
}
}

namespace gdi_engine {
bool set_tab_icon(HWND h, int i, WidgetIconPainter painter) noexcept {
    auto s = own_tabs(h);
    if (!s || i < 0 || i >= static_cast<int>(s->items.size()))
        return false;
    s->items[i].icon = painter;
    tab_dirty(h, *s, i);
    return true;
}

bool set_tab_layout(HWND h, bool vertical, int height) noexcept {
    auto s = own_tabs(h);
    if (!s || height < 16 || height > 256)
        return false;
    s->vertical_icon = vertical;
    s->height = height;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}
}
