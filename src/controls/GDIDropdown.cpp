#include "GDITheme.hpp"
#include "GDIDropdown.hpp"
#include "GDIDropdownModel.hpp"
#include "GDIScrollBar.hpp"
#include "GDIResources.hpp"
#include "detail/GDISystemTheme.hpp"
#include "detail/GDIPopupFrame.hpp"
#include "detail/GDISelectionPaint.hpp"
#include "GDISmoothControls.hpp"
#include <windowsx.h>
#include <algorithm>
#include <optional>
#include <vector>
#include <string>
#include <new>
#include <cwchar>
#include <cwctype>
#include <climits>
#include <utility>

namespace gdi_engine {
namespace {
constexpr wchar_t popup_class[] = L"GDIEngine.DropdownPopup";
constexpr UINT dismiss_msg = WM_APP + 91, scroll_id = 1;

struct Item {
    std::wstring text;
    LPARAM data = 0;
    DropdownIconPainter icon = nullptr;
    std::optional<NoticeKind> tone{};
};

struct State {
    HWND hwnd = nullptr, popup = nullptr;
    Theme theme = dropdown_light_theme();
    HFONT font = nullptr;
    std::vector<Item> items;
    int selected = -1;
    bool sorted = false, hot = false;
};

struct Popup {
    State *owner;
    ScrollBar scroll;
    int rows = 0, row = 0, first = 0, highlight = -1;
    unsigned dpi = 96;
};

LRESULT CALLBACK anchor_proc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK popup_proc(HWND, UINT, WPARAM, LPARAM);

State *state(HWND h) noexcept {
    return reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
}

Popup *popup(HWND h) noexcept {
    return reinterpret_cast<Popup *>(GetWindowLongPtrW(h, GWLP_USERDATA));
}

int px(HWND h, int v) noexcept {
    return scale(v, window_dpi(h));
}

int count(const State &s) noexcept {
    return static_cast<int>(s.items.size());
}

bool valid(const State &s, int i) noexcept {
    return i >= 0 && i < count(s);
}

Theme palette(const State &s) noexcept {
    return detail::system_contrast_theme(s.theme, COLOR_WINDOW);
}

Theme scroll_palette(const State &s) noexcept {
    auto t = palette(s);
    t.background = t.surface;
    return t;
}

void notify(HWND h, UINT code) noexcept {
    if (IsWindow(h))
        SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), code),
                     reinterpret_cast<LPARAM>(h));
}

void label(HDC dc, RECT r, const State &s, int i, COLORREF ink) noexcept {
    if (!valid(s, i) || r.right <= r.left)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    SelectObject(dc, s.font ? s.font : GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, ink);
    DrawTextW(dc, s.items[i].text.c_str(), -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

// Draws the option icon centred on the row, starting at x.
void item_icon(HDC dc, int x, const RECT &row, int size, DropdownIconPainter paint, COLORREF ink,
               COLORREF paper) noexcept {
    if (!paint || size <= 0)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    const int y = (row.top + row.bottom - size) / 2;
    paint(dc, {x, y, x + size, y + size}, ink, paper);
}

// Tone colour readable on the given theme; `fallback` when there is none or in high contrast.
COLORREF tone_ink(const Theme &t, const std::optional<NoticeKind> &tone, COLORREF fallback) noexcept {
    if (!tone || t.selected_text != CLR_INVALID)
        return fallback;
    const COLORREF ink = notice_ink(t, *tone);
    return progress_contrast(t.surface) == RGB(255, 255, 255) ? mix_color(ink, RGB(255, 255, 255), 30) : ink;
}

void paint_anchor(HWND h, HDC dc, const State &s) noexcept {
    RECT r{};
    GetClientRect(h, &r);
    if (!dc || r.right <= 0 || r.bottom <= 0)
        return;
    auto t = has_window_palette(h) ? theme_for_window(h) : palette(s);
    if (auto mode = inherited_dark(h))
        t.background = theme_for_window(h).background;
    t.background = control_background(h, t.background);
    bool en = IsWindowEnabled(h) != FALSE;
    const bool active = en && (GetFocus() == h || s.popup);
    auto colors = control_colors(t, {!en, en && s.hot, false, active, en && s.popup});
    const std::optional<NoticeKind> tone =
        en && valid(s, s.selected) ? s.items[s.selected].tone : std::nullopt;
    if (tone && *tone != NoticeKind::Inactive && t.selected_text == CLR_INVALID) {
        colors.border = tone_ink(t, tone, colors.border);
        colors.paper = mix_color(colors.paper, colors.border, 12);
    }
    const int radius = px(h, standard_visual_metrics.button_radius);
    paint_focus_frame(dc, r, window_dpi(h), radius, t, colors.paper, colors.border,
                      keyboard_focus_visible(h));
    const int area = px(h, 28);
    RECT tr = r;
    tr.left += px(h, 10);
    tr.right -= area;
    if (valid(s, s.selected) && s.items[s.selected].icon) {
        item_icon(dc, tr.left, r, px(h, 16), s.items[s.selected].icon,
                  tone_ink(t, tone, colors.ink), colors.paper);
        tr.left += px(h, 24);
    }
    label(dc, tr, s, s.selected, colors.ink);
    if (r.right < area)
        return;
    const int n = std::min({px(h, 16), static_cast<int>(r.bottom), area});
    if (n < 2)
        return;
    const int x = r.right - area / 2, y = (r.top + r.bottom) / 2;
    detail::cached_geometry(dc, x, y, n, {detail::IconFamily::UiDetail, s.popup ? 6u : 7u}, colors.ink,
                            colors.paper, [&](GlyphCanvas &g) {
                                if (s.popup)
                                    g.path({{6, 15}, {12, 9}, {18, 15}});
                                else
                                    g.path({{6, 9}, {12, 15}, {18, 9}});
                            });
}

void paint_popup(HWND h, HDC dc, const Popup &p) noexcept {
    RECT r{};
    GetClientRect(h, &r);
    if (!dc)
        return;
    auto &s = *p.owner;
    auto t = has_window_palette(h) ? theme_for_window(h) : palette(s);
    detail::paint_popup_surface(dc, r, p.dpi, t);
    const int inset = popup_content_inset(p.dpi);
    InflateRect(&r, -inset, -inset);
    if (p.scroll.visible())
        r.right -= scale(14, p.dpi);
    // One icon column for the whole list, so the texts stay aligned.
    const bool icons =
        std::any_of(s.items.begin(), s.items.end(), [](const Item &a) { return a.icon != nullptr; });
    for (int j = 0; j < p.rows; ++j) {
        int i = p.first + j;
        if (!valid(s, i))
            break;
        RECT row{r.left, r.top + j * p.row, r.right, r.top + (j + 1) * p.row};
        if (!RectVisible(dc, &row))
            continue;
        auto paper = i == p.highlight ? t.selected : t.surface;
        auto ink = i == p.highlight && t.selected_text != CLR_INVALID ? t.selected_text : t.text;
        if (i == p.highlight)
            paint_rounded_frame(dc, row, scale(popup_radius, p.dpi), t.surface, paper, paper);
        if (i == s.selected)
            detail::paint_check(dc, row.left + scale(12, p.dpi), (row.top + row.bottom) / 2, scale(16, p.dpi),
                                t.selected_text != CLR_INVALID ? ink : t.accent, paper);
        row.left += scale(28, p.dpi);
        row.right -= scale(4, p.dpi);
        if (icons) {
            item_icon(dc, row.left, row, scale(16, p.dpi), s.items[i].icon, tone_ink(t, s.items[i].tone, ink), paper);
            row.left += scale(24, p.dpi);
        }
        label(dc, row, s, i, ink);
    }
}

void redraw(State &s) noexcept {
    InvalidateRect(s.hwnd, nullptr, FALSE);
    if (s.popup)
        InvalidateRect(s.popup, nullptr, FALSE);
}

void close_popup(State &s, bool commit = false, bool restore = false, int index = -1) noexcept {
    HWND a = s.hwnd, p = s.popup;
    if (!p)
        return;
    const int old = s.selected;
    if (commit && valid(s, index))
        s.selected = index;
    bool changed = old != s.selected;
    s.popup = nullptr;
    DestroyWindow(p);
    if (!IsWindow(a))
        return;
    InvalidateRect(a, nullptr, FALSE);
    if (restore && IsWindowEnabled(a))
        SetFocus(a);
    if (!IsWindow(a))
        return;
    if (changed)
        notify(a, CBN_SELCHANGE);
    if (IsWindow(a))
        notify(a, commit ? CBN_SELENDOK : CBN_SELENDCANCEL);
    if (IsWindow(a))
        notify(a, CBN_CLOSEUP);
}

void highlight(HWND h, Popup &p, int i, bool reveal) noexcept {
    if (!valid(*p.owner, i))
        return;
    int old = p.highlight;
    p.highlight = i;
    int first = p.first;
    if (reveal)
        p.first = p.scroll.set_position(dropdown_reveal(p.first, i, count(*p.owner), p.rows));
    if (first != p.first)
        InvalidateRect(h, nullptr, FALSE);
    else if (old != i) {
        RECT r{};
        GetClientRect(h, &r);
        if (p.scroll.visible())
            r.right -= scale(14, p.dpi);
        for (int n : {old, i})
            if (n >= p.first && n - p.first < p.rows) {
                const int inset = popup_content_inset(p.dpi);
                RECT a{inset, inset + (n - p.first) * p.row, r.right - inset,
                       inset + (n - p.first + 1) * p.row};
                InvalidateRect(h, &a, FALSE);
            }
    }
}

bool register_class(const wchar_t *name, WNDPROC proc) noexcept {
    WNDCLASSEXW w{};
    w.cbSize = sizeof(w);
    w.lpfnWndProc = proc;
    w.hInstance = GetModuleHandleW(nullptr);
    w.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    w.lpszClassName = name;
    return RegisterClassExW(&w) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

void open_popup(State &s) noexcept {
    if (s.popup || !IsWindowEnabled(s.hwnd) || !count(s))
        return;
    auto a = s.hwnd;
    RECT r{};
    GetWindowRect(a, &r);
    MONITORINFO mi{sizeof(mi)};
    if (!GetMonitorInfoW(MonitorFromWindow(a, MONITOR_DEFAULTTONEAREST), &mi))
        return;
    auto d = window_dpi(a);
    int row = std::max(1, scale(dropdown_row_height, d));
    const int inset = popup_content_inset(d);
    auto extent =
        padded_dropdown_extent(count(s), row, mi.rcWork.bottom - r.bottom, r.top - mi.rcWork.top, inset);
    if (!extent.rows)
        return;
    int width =
        std::min<int>(std::max<int>(r.right - r.left, scale(60, d)), mi.rcWork.right - mi.rcWork.left);
    int x = std::clamp<int>(r.left, mi.rcWork.left, mi.rcWork.right - width);
    int y = extent.above ? r.top - extent.height : r.bottom;
    if (!register_class(popup_class, popup_proc))
        return;
    // The window owns its popup data from WM_NCCREATE to WM_NCDESTROY.
    auto p =
        CreateWindowExW(WS_EX_TOOLWINDOW, popup_class, L"Options", WS_POPUP | WS_CLIPCHILDREN, x, y, width,
                        extent.height, GetAncestor(a, GA_ROOT), nullptr, GetModuleHandleW(nullptr), &s);
    if (!p)
        return;
    detail::shape_popup(p, width, extent.height, d);
    auto *q = popup(p);
    q->rows = extent.rows;
    q->row = row;
    q->dpi = d;
    q->highlight = valid(s, s.selected) ? s.selected : 0;
    if (count(s) > q->rows) {
        if (!q->scroll.create(p, scroll_id, Axis::Vertical, scroll_palette(s), false, false)) {
            DestroyWindow(p);
            return;
        }
        q->scroll.place(width - inset - scale(14, d), inset, extent.height - 2 * inset, d);
        q->scroll.set_range(count(s), q->rows, 1);
        q->first = q->scroll.set_position(dropdown_reveal(0, q->highlight, count(s), q->rows));
    }
    s.popup = p;
    notify(a, CBN_DROPDOWN);
    if (!IsWindow(a) || !IsWindow(p) || state(a)->popup != p)
        return;
    ShowWindow(p, SW_SHOW);
    SetFocus(p);
    InvalidateRect(a, nullptr, FALSE);
}

int find_text(const State &s, int start, const wchar_t *text, bool exact) noexcept {
    if (!text || !count(s))
        return CB_ERR;
    int n = count(s);
    if (start < -1 || start >= n)
        start = -1;
    auto len = wcslen(text);
    if (len > INT_MAX)
        return CB_ERR;
    for (int j = 1; j <= n; ++j) {
        int i = (start + j) % n;
        auto &t = s.items[i].text;
        if ((!exact || t.size() == len) && t.size() >= len &&
            (!len || CompareStringOrdinal(t.c_str(), static_cast<int>(len), text, static_cast<int>(len),
                                          TRUE) == CSTR_EQUAL))
            return i;
    }
    return CB_ERR;
}

void user_selection(State &s, int i) noexcept {
    if (!valid(s, i) || i == s.selected)
        return;
    auto h = s.hwnd;
    s.selected = i;
    redraw(s);
    notify(h, CBN_SELCHANGE);
}

LRESULT CALLBACK popup_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto *p = popup(h);
    if (m == WM_NCCREATE) {
        auto *s = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        p = new (std::nothrow) Popup{s};
        if (!p)
            return FALSE;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(p));
        return TRUE;
    }
    if (!p)
        return DefWindowProcW(h, m, w, l);
    auto &s = *p->owner;
    switch (m) {
    case WM_NCDESTROY:
        if (s.popup == h)
            s.popup = nullptr;
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        delete p;
        return DefWindowProcW(h, m, w, l);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope ps(h);
        paint_frame(h, ps.dc(), [&](HDC dc) { paint_popup(h, dc, *p); });
        return 0;
    }
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE)
            PostMessageW(h, dismiss_msg, 0, 0);
        return 0;
    case dismiss_msg:
        if (s.popup == h && GetActiveWindow() != h)
            close_popup(s);
        return 0;
    case WM_CANCELMODE:
        if (s.popup == h)
            close_popup(s);
        return 0;
    case WM_NOTIFY: {
        auto *n = reinterpret_cast<ScrollNotification *>(l);
        if (n && n->hdr.hwndFrom == p->scroll.hwnd() && n->hdr.code == GDI_ENGINE_SCROLL_CHANGED) {
            p->first = n->position;
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    case WM_MOUSEWHEEL:
        p->scroll.wheel(GET_WHEEL_DELTA_WPARAM(w));
        return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP: {
        RECT r{};
        GetClientRect(h, &r);
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        if (p->scroll.visible())
            r.right -= scale(14, p->dpi);
        const int inset = popup_content_inset(p->dpi);
        if (x >= inset && x < r.right - inset && y >= inset && y < r.bottom - inset) {
            int i = p->first + (y - inset) / p->row;
            if (valid(s, i)) {
                if (m == WM_LBUTTONUP) {
                    close_popup(s, true, true, i);
                    return 0;
                }
                highlight(h, *p, i, false);
            }
        }
        return 0;
    }
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        int i = p->highlight;
        switch (w) {
        case VK_ESCAPE:
        case VK_F4:
            close_popup(s, false, true);
            return 0;
        case VK_RETURN:
        case VK_SPACE:
            close_popup(s, true, true, i);
            return 0;
        case VK_TAB: {
            auto a = s.hwnd;
            auto next = GetNextDlgTabItem(GetParent(a), a, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
            close_popup(s, false, true);
            if (next && IsWindow(next) && IsWindow(a))
                SetFocus(next);
            return 0;
        }
        case VK_UP:
            if (m == WM_SYSKEYDOWN) {
                close_popup(s, false, true);
                return 0;
            }
            --i;
            break;
        case VK_DOWN:
            if (m == WM_SYSKEYDOWN) {
                close_popup(s, false, true);
                return 0;
            }
            ++i;
            break;
        case VK_HOME:
            i = 0;
            break;
        case VK_END:
            i = count(s) - 1;
            break;
        case VK_PRIOR:
            i -= p->rows;
            break;
        case VK_NEXT:
            i += p->rows;
            break;
        default:
            return DefWindowProcW(h, m, w, l);
        }
        highlight(h, *p, std::clamp(i, 0, count(s) - 1), true);
        return 0;
    }
    case WM_CHAR:
        if (w >= 32 && w <= 0xffff) {
            wchar_t text[] = {static_cast<wchar_t>(w), 0};
            int i = find_text(s, p->highlight, text, false);
            if (i != CB_ERR)
                highlight(h, *p, i, true);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

LRESULT CALLBACK anchor_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto *s = state(h);
    if (m == WM_NCCREATE) {
        auto *theme = static_cast<const Theme *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        s = new (std::nothrow) State;
        if (!s)
            return FALSE;
        s->hwnd = h;
        if (theme)
            s->theme = *theme;
        s->sorted = (reinterpret_cast<CREATESTRUCTW *>(l)->style & CBS_SORT) != 0;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
        return TRUE;
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    if (m == gdi_engine_theme_changed() && m) {
        set_dropdown_theme(h, w ? dark_theme() : dropdown_light_theme());
        return 0;
    }
    int i = static_cast<int>(w);
    switch (m) {
    case WM_NCDESTROY:
        if (s->popup) {
            HWND p = s->popup;
            s->popup = nullptr;
            DestroyWindow(p);
        }
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        delete s;
        return DefWindowProcW(h, m, w, l);
    case WM_PAINT: {
        PaintScope ps(h);
        paint_frame(h, ps.dc(), [&](HDC dc) { paint_anchor(h, dc, *s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { paint_anchor(h, dc, *s); });
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        redraw(*s);
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_ENABLE:
    case WM_SHOWWINDOW:
        if (!w)
            s->hot = false;
        if (!w && s->popup)
            close_popup(*s);
        if (IsWindow(h))
            InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_CANCELMODE:
        if (s->popup)
            close_popup(*s);
        return 0;
    case WM_SIZE:
    case WM_MOVE:
    case WM_DPICHANGED_AFTERPARENT:
        if (s->popup)
            close_popup(*s);
        if (IsWindow(h))
            InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_UPDATEUISTATE: {
        auto result = DefWindowProcW(h, m, w, l);
        if (IsWindow(h))
            InvalidateRect(h, nullptr, FALSE);
        return result;
    }
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_SETTINGCHANGE:
    case WM_THEMECHANGED:
    case WM_SYSCOLORCHANGE:
        redraw(*s);
        return 0;
    case WM_GETDLGCODE:
        if (l) {
            auto *msg = reinterpret_cast<const MSG *>(l);
            if (msg->message == WM_KEYDOWN &&
                (msg->wParam == VK_F4 || msg->wParam == VK_SPACE || msg->wParam == VK_HOME ||
                 msg->wParam == VK_END || msg->wParam == VK_PRIOR || msg->wParam == VK_NEXT))
                return DLGC_WANTMESSAGE;
        }
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
    case WM_MOUSEMOVE:
        if (!s->hot && IsWindowEnabled(h)) {
            s->hot = true;
            TRACKMOUSEEVENT e{sizeof(e), TME_LEAVE, h, 0};
            TrackMouseEvent(&e);
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSELEAVE:
        s->hot = false;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(h)) {
            if (s->popup)
                close_popup(*s, false, true);
            else {
                SetFocus(h);
                if (IsWindow(h))
                    open_popup(*state(h));
            }
        }
        return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (!IsWindowEnabled(h))
            return 0;
        switch (w) {
        case VK_F4:
        case VK_SPACE:
            if (s->popup)
                close_popup(*s, false, true);
            else
                open_popup(*s);
            return 0;
        case VK_DOWN:
        case VK_UP:
            if (m == WM_SYSKEYDOWN) {
                open_popup(*s);
                return 0;
            }
            if (count(*s))
                user_selection(*s, std::clamp(s->selected + (w == VK_DOWN ? 1 : -1), 0, count(*s) - 1));
            return 0;
        case VK_HOME:
            user_selection(*s, 0);
            return 0;
        case VK_END:
            user_selection(*s, count(*s) - 1);
            return 0;
        default:
            break;
        }
        break;
    case WM_CHAR:
        if (w >= 32 && w <= 0xffff && w != VK_SPACE) {
            wchar_t text[] = {static_cast<wchar_t>(w), 0};
            user_selection(*s, find_text(*s, s->selected, text, false));
            return 0;
        }
        break;
    case CB_GETCOUNT:
        return count(*s);
    case CB_GETCURSEL:
        return s->selected;
    case CB_SETCURSEL:
        if (i != -1 && !valid(*s, i))
            return CB_ERR;
        s->selected = i;
        if (s->popup && i >= 0) {
            auto *p = popup(s->popup);
            if (p)
                highlight(s->popup, *p, i, true);
        }
        redraw(*s);
        return i;
    case CB_GETITEMDATA:
        return valid(*s, i) ? s->items[i].data : CB_ERR;
    case CB_SETITEMDATA:
        if (!valid(*s, i))
            return CB_ERR;
        s->items[i].data = l;
        return 0;
    case CB_GETLBTEXTLEN:
        return valid(*s, i) ? static_cast<LRESULT>(s->items[i].text.size()) : CB_ERR;
    case CB_GETLBTEXT: {
        if (!valid(*s, i) || !l)
            return CB_ERR;
        // As with the native ComboBox, the caller supplies CB_GETLBTEXTLEN + 1 wchar_t.
        const auto &text = s->items[i].text;
        std::wmemcpy(reinterpret_cast<wchar_t *>(l), text.c_str(), text.size() + 1);
        return static_cast<LRESULT>(text.size());
    }
    case CB_FINDSTRING:
    case CB_FINDSTRINGEXACT:
        return find_text(*s, i, reinterpret_cast<const wchar_t *>(l), m == CB_FINDSTRINGEXACT);
    case CB_SELECTSTRING:
        i = find_text(*s, i, reinterpret_cast<const wchar_t *>(l), false);
        if (i != CB_ERR) {
            s->selected = i;
            redraw(*s);
        }
        return i;
    case CB_ADDSTRING:
    case CB_INSERTSTRING: {
        if (!l || count(*s) >= 65535)
            return CB_ERR;
        if (s->popup)
            return CB_ERR;
        try {
            Item item{reinterpret_cast<const wchar_t *>(l), 0};
            if (s->sorted) {
                i = static_cast<int>(std::lower_bound(s->items.begin(), s->items.end(), item,
                                                      [](const Item &a, const Item &b) {
                                                          return lstrcmpiW(a.text.c_str(), b.text.c_str()) <
                                                                 0;
                                                      }) -
                                     s->items.begin());
            } else if (m == CB_ADDSTRING || i == -1)
                i = count(*s);
            if (i < 0 || i > count(*s))
                return CB_ERR;
            s->items.insert(s->items.begin() + i, std::move(item));
            if (s->selected >= i)
                ++s->selected;
            redraw(*s);
            return i;
        } catch (...) {
            return CB_ERRSPACE;
        }
    }
    case CB_DELETESTRING:
        if (!valid(*s, i) || s->popup)
            return CB_ERR;
        s->items.erase(s->items.begin() + i);
        if (s->selected == i)
            s->selected = -1;
        else if (s->selected > i)
            --s->selected;
        redraw(*s);
        return count(*s);
    case CB_RESETCONTENT:
        if (s->popup)
            return CB_ERR;
        s->items.clear();
        s->selected = -1;
        redraw(*s);
        return 0;
    case CB_GETDROPPEDSTATE:
        return s->popup != nullptr;
    case CB_SHOWDROPDOWN:
        if (w) {
            open_popup(*s);
            return IsWindow(h) && state(h)->popup ? TRUE : FALSE;
        }
        close_popup(*s);
        return TRUE;
    case CB_GETITEMHEIGHT:
        return px(h, i == -1 ? dropdown_anchor_height - 2 : dropdown_row_height);
    case WM_GETTEXTLENGTH:
        return valid(*s, s->selected) ? static_cast<LRESULT>(s->items[s->selected].text.size()) : 0;
    case WM_GETTEXT:
        if (!w || !l)
            return 0;
        {
            auto *out = reinterpret_cast<wchar_t *>(l);
            const wchar_t *text = valid(*s, s->selected) ? s->items[s->selected].text.c_str() : L"";
            auto n = std::min<std::size_t>(w - 1, wcslen(text));
            std::wmemcpy(out, text, n);
            out[n] = 0;
            return static_cast<LRESULT>(n);
        }
    }
    return DefWindowProcW(h, m, w, l);
}
}

HWND create_rounded_dropdown(HWND parent, int id, const Theme &theme, DWORD style) noexcept {
    if (!parent || id <= 0 || !register_class(dropdown_class_name, anchor_proc))
        return nullptr;
    const auto mode = inherited_dark(parent);
    auto effective = mode ? (*mode ? dark_theme() : dropdown_light_theme()) : theme;
    return CreateWindowExW(0, dropdown_class_name, L"",
                           WS_CHILD | (style & (WS_VISIBLE | WS_TABSTOP | WS_DISABLED | WS_GROUP | CBS_SORT)),
                           0, 0, 1, px(parent, dropdown_anchor_height), parent,
                           reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr),
                           &effective);
}

bool is_rounded_dropdown(HWND h) noexcept {
    wchar_t cls[64]{};
    return h && GetClassNameW(h, cls, 64) && lstrcmpW(cls, dropdown_class_name) == 0;
}

bool replace_dropdown_items(HWND h, const wchar_t *const *items, int n, int selected) noexcept {
    if (!is_rounded_dropdown(h) || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId() || n < 0 ||
        n > 65535 || (n && !items) || selected < -1 || selected >= n)
        return false;
    auto *s = state(h);
    if (!s)
        return false;
    try {
        std::vector<Item> next;
        next.reserve(n);
        for (int i = 0; i < n; ++i) {
            if (!items[i])
                return false;
            next.push_back({items[i], 0});
        }
        if (s->sorted)
            std::stable_sort(next.begin(), next.end(), [](const Item &a, const Item &b) {
                return lstrcmpiW(a.text.c_str(), b.text.c_str()) < 0;
            });
        // Closing a popup may notify the host. Recheck identity before using state.
        if (s->popup) {
            close_popup(*s);
            if (!IsWindow(h) || state(h) != s || s->popup)
                return false;
        }
        s->items.swap(next);
        s->selected = selected;
        redraw(*s);
        return true;
    } catch (...) {
        return false;
    }
}

bool set_dropdown_item_icon(HWND h, int index, DropdownIconPainter icon) noexcept {
    if (!is_rounded_dropdown(h) || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    auto *s = state(h);
    if (!s || !valid(*s, index))
        return false;
    s->items[index].icon = icon;
    redraw(*s);
    return true;
}

bool set_dropdown_item_tone(HWND h, int index, NoticeKind tone) noexcept {
    if (!is_rounded_dropdown(h) || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    auto *s = state(h);
    if (!s || !valid(*s, index))
        return false;
    s->items[index].tone = tone;
    redraw(*s);
    return true;
}

bool is_dropdown_popup(HWND h) noexcept {
    wchar_t cls[64]{};
    return h && GetClassNameW(h, cls, 64) && lstrcmpW(cls, popup_class) == 0;
}

bool set_dropdown_theme(HWND h, const Theme &theme) noexcept {
    if (!is_rounded_dropdown(h))
        return false;
    auto *s = state(h);
    if (!s)
        return false;
    s->theme = theme;
    if (s->popup) {
        auto *p = popup(s->popup);
        if (p)
            p->scroll.set_theme(scroll_palette(*s));
    }
    redraw(*s);
    return true;
}
}
