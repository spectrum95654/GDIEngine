#include "GDIColorPalette.hpp"
#include "GDITheme.hpp"
#include <windowsx.h>
#include <vector>
#include <new>
#include <cwchar>

namespace gdi_engine {
namespace {
constexpr wchar_t cls[] = L"GDI.ColorPalette";

struct State {
    std::vector<COLORREF> colors;
    ColorPaletteStyle style;
    int selected = -1, cursor = 0, hover = -1;
};

State *get(HWND h) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return nullptr;
    wchar_t name[32]{};
    if (!GetClassNameW(h, name, 32) || lstrcmpW(name, cls))
        return nullptr;
    return reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
}

RECT cell(HWND h, const State &s, int i) {
    RECT r{};
    GetClientRect(h, &r);
    auto d = window_dpi(h);
    auto b = palette_cell(r.right, static_cast<int>(s.colors.size()), i, s.style.columns,
                          scale(s.style.height, d), scale(s.style.gap, d), s.style.shape);
    return {b.x, b.y, b.x + b.w, b.y + b.h};
}

void dirty(HWND h, const State &s, int i) {
    if (i < 0)
        return;
    auto r = cell(h, s, i);
    InvalidateRect(h, &r, FALSE);
}

void text(HWND h, COLORREF c) {
    wchar_t b[48]{};
    swprintf_s(b, L"#%02X%02X%02X · RGB %u, %u, %u", unsigned(GetRValue(c)), unsigned(GetGValue(c)),
               unsigned(GetBValue(c)), unsigned(GetRValue(c)), unsigned(GetGValue(c)),
               unsigned(GetBValue(c)));
    SetWindowTextW(h, b);
}

void commit(HWND h, State &s, int i) {
    if (i < 0 || i >= static_cast<int>(s.colors.size()) || !IsWindowEnabled(h))
        return;
    const int old = s.selected, old_cursor = s.cursor;
    s.selected = s.cursor = i;
    dirty(h, s, old);
    dirty(h, s, old_cursor);
    dirty(h, s, i);
    text(h, s.colors[i]);
    SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), BN_CLICKED),
                 reinterpret_cast<LPARAM>(h));
}

void paint(HWND h, HDC dc, const State &s) {
    if (!dc)
        return;
    RECT client{};
    GetClientRect(h, &client);
    auto t = control_theme_for_window(h);
    auto dpi = window_dpi(h);
    fill(dc, client, t.background);
    const bool enabled = IsWindowEnabled(h) != FALSE;
    for (int i = 0; i < static_cast<int>(s.colors.size()); ++i) {
        auto r = cell(h, s, i);
        if (r.right <= r.left || r.bottom <= r.top || !RectVisible(dc, &r))
            continue;
        auto color = s.colors[i];
        bool selected = i == s.selected, focus = enabled && i == s.cursor && keyboard_focus_visible(h);
        int radius = s.style.shape == ColorSwatchShape::Circle
                         ? static_cast<int>(std::min(r.right - r.left, r.bottom - r.top) / 2)
                         : scale(s.style.radius, dpi);
        auto edge = selected || focus || i == s.hover ? t.accent : mix_color(color, t.text, 28);
        paint_rounded_frame(dc, r, radius, t.background, color, edge,
                            focus ? std::max(1, scale(2, dpi)) : std::max(1, scale(1, dpi)));
        if (selected) {
            auto ink = palette_dark_mark(GetRValue(color), GetGValue(color), GetBValue(color))
                           ? RGB(0, 0, 0)
                           : RGB(255, 255, 255);
            const int n = std::min({scale(16, dpi), static_cast<int>(r.right - r.left) - 4,
                                    static_cast<int>(r.bottom - r.top) - 4});
            if (n >= 6) {
                detail::cached_geometry(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, n,
                                        {detail::IconFamily::UiDetail, 1}, ink, color,
                                        [](GlyphCanvas &g) { g.path({{4, 12}, {10, 18}, {20, 6}}); });
            }
        }
    }
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto *s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE)
        return TRUE;
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { paint(h, dc, *s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { paint(h, dc, *s); });
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS |
               ((l && reinterpret_cast<MSG *>(l)->message == WM_KEYDOWN && (w == VK_SPACE || w == VK_RETURN))
                    ? DLGC_WANTMESSAGE
                    : 0);
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(h)) {
            SendMessageW(h, WM_CHANGEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS), 0);
            SetFocus(h);
        }
        return 0;
    case WM_LBUTTONUP:
        for (int i = 0; i < static_cast<int>(s->colors.size()); ++i) {
            auto r = cell(h, *s, i);
            if (PtInRect(&r, POINT{GET_X_LPARAM(l), GET_Y_LPARAM(l)})) {
                commit(h, *s, i);
                break;
            }
        }
        return 0;
    case WM_MOUSEMOVE: {
        int next = -1;
        for (int i = 0; i < static_cast<int>(s->colors.size()); ++i) {
            auto r = cell(h, *s, i);
            if (PtInRect(&r, POINT{GET_X_LPARAM(l), GET_Y_LPARAM(l)})) {
                next = i;
                break;
            }
        }
        if (next != s->hover) {
            dirty(h, *s, s->hover);
            s->hover = next;
            dirty(h, *s, next);
            TRACKMOUSEEVENT ev{sizeof(ev), TME_LEAVE, h, 0};
            TrackMouseEvent(&ev);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        dirty(h, *s, s->hover);
        s->hover = -1;
        return 0;
    case WM_KEYDOWN: {
        if (!IsWindowEnabled(h))
            return 0;
        const int count = static_cast<int>(s->colors.size()), cols = std::min(count, s->style.columns);
        int next = s->cursor;
        switch (w) {
        case VK_LEFT:
            --next;
            break;
        case VK_RIGHT:
            ++next;
            break;
        case VK_UP:
            next -= cols;
            break;
        case VK_DOWN:
            next += cols;
            break;
        case VK_HOME:
            next = 0;
            break;
        case VK_END:
            next = count - 1;
            break;
        case VK_SPACE:
        case VK_RETURN:
            commit(h, *s, s->cursor);
            return 0;
        default:
            return DefWindowProcW(h, m, w, l);
        }
        SendMessageW(h, WM_CHANGEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEFOCUS), 0);
        dirty(h, *s, s->cursor);
        s->cursor = std::clamp(next, 0, count - 1);
        dirty(h, *s, s->cursor);
        return 0;
    }
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_ENABLE:
    case WM_SIZE:
    case WM_DPICHANGED_AFTERPARENT:
        InvalidateRect(h, nullptr, FALSE);
        break;
    case WM_UPDATEUISTATE: {
        auto result = DefWindowProcW(h, m, w, l);
        InvalidateRect(h, nullptr, FALSE);
        return result;
    }
    case WM_NCDESTROY:
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        delete s;
        return DefWindowProcW(h, m, w, l);
    default:
        if (m == gdi_engine_theme_changed())
            InvalidateRect(h, nullptr, FALSE);
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

HWND create_color_palette(HWND parent, int id, const COLORREF *colors, int count,
                          ColorPaletteStyle style) noexcept {
    if (!parent || id <= 0 || id > 65535 || GetDlgItem(parent, id) ||
        GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId() || !colors || count < 1 ||
        count > 4096)
        return nullptr;
    auto s = new (std::nothrow) State;
    if (!s)
        return nullptr;
    try {
        s->colors.assign(colors, colors + count);
    } catch (...) {
        delete s;
        return nullptr;
    }
    style.columns = std::clamp(style.columns, 1, count);
    style.height = std::clamp(style.height, 8, 256);
    style.gap = std::clamp(style.gap, 0, 64);
    style.radius = std::clamp(style.radius, 0, 128);
    s->style = style;
    auto module = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hInstance = module;
    wc.lpszClassName = cls;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        delete s;
        return nullptr;
    }
    auto h = CreateWindowExW(0, cls, L"Colores predefinidos", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 1, 1,
                             parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), module, nullptr);
    if (!h) {
        delete s;
        return nullptr;
    }
    SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    return h;
}

bool set_palette_color(HWND h, COLORREF c) noexcept {
    auto s = get(h);
    if (!s)
        return false;
    auto it = std::find(s->colors.begin(), s->colors.end(), c);
    int next = it == s->colors.end() ? -1 : static_cast<int>(it - s->colors.begin());
    if (next == s->selected)
        return true;
    dirty(h, *s, s->selected);
    dirty(h, *s, s->cursor);
    s->selected = next;
    if (next >= 0)
        s->cursor = next;
    dirty(h, *s, next);
    text(h, c);
    return true;
}

COLORREF palette_color(HWND h) noexcept {
    auto s = get(h);
    return s && s->selected >= 0 ? s->colors[s->selected] : CLR_INVALID;
}
}
