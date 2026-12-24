#pragma once
#include "GDIChart.hpp"
#include "GDITheme.hpp"
#include <windowsx.h>
#include <new>
#include <cwchar>

namespace gdi_engine {
inline constexpr unsigned GDI_ENGINE_ROTARY_CHANGED = 0x7107;

namespace rotary_detail {
struct State {
    int value = 50;
    HFONT font{};
};

inline State *state(HWND h) noexcept {
    return reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
}

inline void change(HWND h, State &s, int v, bool notify) noexcept {
    v = std::clamp(v, 0, 100);
    if (v == s.value)
        return;
    s.value = v;
    InvalidateRect(h, nullptr, FALSE);
    if (notify) {
        auto p = GetParent(h);
        if (p)
            SendMessageW(p, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), GDI_ENGINE_ROTARY_CHANGED),
                         reinterpret_cast<LPARAM>(h));
    }
}

inline void mouse(HWND h, State &s, LPARAM l) noexcept {
    RECT b{};
    GetClientRect(h, &b);
    change(h, s,
           rotary_value_at(GET_X_LPARAM(l) - (b.right - b.left) / 2.,
                           GET_Y_LPARAM(l) - (b.bottom - b.top) / 2., s.value),
           true);
}

inline LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = state(h);
    if (m == WM_NCCREATE) {
        auto cfg = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        s = new (std::nothrow) State(*cfg);
        if (!s)
            return FALSE;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_SIZE:
    case WM_DPICHANGED_AFTERPARENT:
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT b{};
            GetClientRect(h, &b);
            auto t = control_theme_for_window(h);
            GdiOwner<HFONT> fallback(s->font ? nullptr : create_font(window_dpi(h)));
            gauge_chart(dc, b, window_dpi(h), t, s->font ? s->font : fallback.get(), s->value, 0, 100,
                        IsWindowEnabled(h) ? t.accent : t.muted);
            if (GetFocus() == h)
                DrawFocusRect(dc, &b);
        });
        return 0;
    }
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        if (l)
            InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(h)) {
            SetFocus(h);
            SetCapture(h);
            if (GetCapture() == h)
                mouse(h, *s, l);
        }
        return 0;
    case WM_MOUSEMOVE:
        if (GetCapture() == h && IsWindowEnabled(h))
            mouse(h, *s, l);
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == h)
            ReleaseCapture();
        return 0;
    case WM_CANCELMODE:
        if (GetCapture() == h)
            ReleaseCapture();
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS;
    case WM_KEYDOWN:
        if (IsWindowEnabled(h)) {
            int v = s->value;
            if (w == VK_LEFT || w == VK_DOWN)
                --v;
            else if (w == VK_RIGHT || w == VK_UP)
                ++v;
            else if (w == VK_HOME)
                v = 0;
            else if (w == VK_END)
                v = 100;
            else
                break;
            change(h, *s, v, true);
            return 0;
        }
        break;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_ENABLE:
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_NCDESTROY:
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        delete s;
        return DefWindowProcW(h, m, w, l);
    default:
        if (m == gdi_engine_theme_changed()) {
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

inline HWND create_rotary(HWND parent, int id, int value = 50) noexcept {
    if (!parent || id < 1 || id > 65535 || GetDlgItem(parent, id) ||
        GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId())
        return nullptr;
    WNDCLASSW wc{};
    wc.lpfnWndProc = rotary_detail::proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"GDI.Rotary";
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;
    rotary_detail::State cfg{std::clamp(value, 0, 100)};
    return CreateWindowW(wc.lpszClassName, L"Control giratorio", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 1,
                         1, parent, reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, &cfg);
}

inline int rotary_value(HWND h) noexcept {
    wchar_t name[32]{};
    if (!GetClassNameW(h, name, 32) || wcscmp(name, L"GDI.Rotary"))
        return -1;
    auto s = rotary_detail::state(h);
    return s ? s->value : -1;
}

inline bool set_rotary(HWND h, int value) noexcept {
    if (rotary_value(h) < 0 || value < 0 || value > 100)
        return false;
    rotary_detail::change(h, *rotary_detail::state(h), value, false);
    return true;
}
}
