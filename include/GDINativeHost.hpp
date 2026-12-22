#pragma once
// Shared Win32 host adapters; all custom painting delegates to GDIEngine.
#include "GDIControls.hpp"
#include "GDIAction.hpp"
#include "GDIWidgets.hpp"
#include "GDIInput.hpp"
#include "GDIRoundedCheckbox.hpp"
#include <new>
#include <string>
#include <cwchar>
#include <climits>

namespace gdi_engine {
// Same-thread, changed-only setters. Return success, not whether a change occurred.
inline bool native_host_window(HWND h) noexcept {
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId();
}

inline bool set_native_visible(HWND h, bool visible) noexcept {
    if (!native_host_window(h))
        return false;
    if (((GetWindowLongPtrW(h, GWL_STYLE) & WS_VISIBLE) != 0) != visible)
        ShowWindow(h, visible ? SW_SHOWNA : SW_HIDE);
    return ((GetWindowLongPtrW(h, GWL_STYLE) & WS_VISIBLE) != 0) == visible;
}

inline bool set_native_enabled(HWND h, bool enabled) noexcept {
    if (!native_host_window(h))
        return false;
    if ((IsWindowEnabled(h) != FALSE) != enabled)
        EnableWindow(h, enabled ? TRUE : FALSE);
    return (IsWindowEnabled(h) != FALSE) == enabled;
}

inline bool set_native_text(HWND h, const wchar_t *text) noexcept {
    if (!native_host_window(h) || !text)
        return false;
    try {
        const auto size = std::wcslen(text);
        if (size > INT_MAX - 1)
            return false;
        if (static_cast<std::size_t>(GetWindowTextLengthW(h)) == size) {
            std::wstring old(size + 1, L'\0');
            const int n = GetWindowTextW(h, old.data(), static_cast<int>(old.size()));
            if (n == static_cast<int>(size) && std::wmemcmp(old.data(), text, size) == 0)
                return true;
        }
        return SetWindowTextW(h, text) != FALSE;
    } catch (...) {
        return false;
    }
}

// Preserve an active drag; unavailable values disable the slider without replacing its position.
inline bool sync_native_slider(HWND h, int value, bool available = true, bool writable = true) noexcept {
    if (!native_host_window(h))
        return false;
    if (available && GetCapture() != h)
        set_slider(h, value);
    return set_native_enabled(h, available && writable);
}

inline LRESULT native_control_colors(UINT message, HDC dc, HWND control, COLORREF background = CLR_INVALID,
                                     COLORREF ink = CLR_INVALID) noexcept {
    const auto t = control_theme_for_window(control);
    if (background == CLR_INVALID)
        background = t.background;
    if (ink == CLR_INVALID)
        ink = IsWindowEnabled(control) ? t.text : t.muted;
    SetTextColor(dc, ink);
    SetBkColor(dc, background);
    SetBkMode(dc, message == WM_CTLCOLOREDIT ? OPAQUE : TRANSPARENT);
    SetDCBrushColor(dc, background);
    return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
}

inline LRESULT erase_host_background(HWND h, HDC dc, COLORREF background) noexcept {
    RECT r{};
    if (GetClientRect(h, &r))
        fill(dc, r, background);
    return 1;
}

// Data-driven switches may represent unavailable hardware (known=false). The
// caller retains command routing and the authoritative checked state.
inline void paint_host_toggle(const DRAWITEMSTRUCT &d, bool on, bool known = true) noexcept {
    const auto t = control_theme_for_window(d.hwndItem);
    const auto dpi = window_dpi(d.hwndItem);
    paint_region(d.hDC, d.rcItem, [&](HDC dc) {
        DrawContext c(dc, dpi, t);
        c.background(d.rcItem);
        if (!known)
            return;
        c.toggle(d.rcItem, on, !(d.itemState & ODS_DISABLED) && IsWindowEnabled(d.hwndItem));
        if (keyboard_focus_visible(d))
            paint_focus_outline(dc, d.rcItem, dpi, t.accent);
    });
}

// Compact owner-drawn selectors retain the host's logical selected state.
inline void paint_host_choice(const DRAWITEMSTRUCT &d, bool selected, const wchar_t *text,
                              ActionIconPainter painter = nullptr, COLORREF ink = CLR_INVALID, int radius = 3,
                              int icon_size = 18) noexcept {
    const auto t = control_theme_for_window(d.hwndItem);
    const auto dpi = window_dpi(d.hwndItem);
    const auto focused = keyboard_focus_visible(d);
    const auto colors =
        control_colors(t, {(d.itemState & ODS_DISABLED) != 0, (d.itemState & ODS_HOTLIGHT) != 0,
                           (d.itemState & ODS_SELECTED) != 0, focused, selected});
    paint_region(d.hDC, d.rcItem, [&](HDC dc) {
        const auto r = d.rcItem;
        paint_rounded_frame(dc, r, (std::max)(1, scale(radius, dpi)), t.background, colors.paper,
                            colors.border);
        if (focused)
            paint_focus_outline(dc, r, dpi, t.accent);
        const auto color = ink == CLR_INVALID ? colors.ink : ink;
        if (painter) {
            int n = (std::min)({scale(icon_size, dpi), static_cast<int>(r.right - r.left),
                                static_cast<int>(r.bottom - r.top)});
            if (n > 0) {
                LONG x = (r.left + r.right - n) / 2, y = (r.top + r.bottom - n) / 2;
                painter(dc, {x, y, x + n, y + n}, color, colors.paper);
            }
        } else if (text)
            DrawContext(dc, dpi, t)
                .text(r, text, reinterpret_cast<HFONT>(SendMessageW(d.hwndItem, WM_GETFONT, 0, 0)), color,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    });
}

template <Glyph glyph> inline void host_glyph_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    draw_ui_glyph(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                  (std::min)(r.right - r.left, r.bottom - r.top), glyph, ink, paper);
}

// Retains caller's logical composition but buffers it with the shared DIB cache.
template <class Painter> bool paint_owner_item(const DRAWITEMSTRUCT &d, Painter painter) noexcept {
    return paint_region(d.hDC, d.rcItem, [&](HDC dc) {
        auto copy = d;
        copy.hDC = dc;
        painter(copy);
    });
}

struct LabelPresentation {
    bool muted = false;
    ActionIconPainter painter = nullptr;
    int icon_size = 16, gap = 5;
};

namespace native_host_detail {
inline constexpr UINT_PTR label_id = 0x47444C42;

inline LRESULT CALLBACK label_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    auto p = reinterpret_cast<LabelPresentation *>(data);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, label_proc, id);
        delete p;
        return DefSubclassProc(h, m, w, l);
    }
    if (m == WM_ERASEBKGND)
        return 1;
    auto paint = [&](HDC target) {
        paint_frame(h, target, [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            const auto t = control_theme_for_window(h);
            const auto dpi = window_dpi(h);
            fill(dc, r, t.background);
            wchar_t text[256]{};
            GetWindowTextW(h, text, 256);
            const auto ink = IsWindowEnabled(h) && !p->muted ? t.text : t.muted;
            if (p->painter) {
                const int n = (std::min)({scale(p->icon_size, dpi), static_cast<int>(r.right - r.left),
                                          static_cast<int>(r.bottom - r.top)});
                if (n > 0) {
                    const LONG top = r.top + (r.bottom - r.top - n) / 2;
                    RECT icon{r.left, top, r.left + n, top + n};
                    p->painter(dc, icon, ink, t.background);
                    r.left += n + scale(p->gap, dpi);
                }
            }
            const auto style = GetWindowLongPtrW(h, GWL_STYLE) & SS_TYPEMASK;
            DrawContext(dc, dpi, t)
                .text(r, text, reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0)), ink,
                      (style == SS_CENTER  ? DT_CENTER
                       : style == SS_RIGHT ? DT_RIGHT
                                           : DT_LEFT) |
                          DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        });
    };
    if (m == WM_PAINT) {
        PaintScope scope(h);
        paint(scope.dc());
        return 0;
    }
    if (m == WM_PRINTCLIENT) {
        paint(reinterpret_cast<HDC>(w));
        return 0;
    }
    if (m == WM_ENABLE || m == WM_DPICHANGED_AFTERPARENT || m == gdi_engine_theme_changed())
        InvalidateRect(h, nullptr, FALSE);
    if (m == WM_SETTEXT || m == WM_SETFONT) {
        const auto result = DefSubclassProc(h, m, w, l);
        InvalidateRect(h, nullptr, FALSE);
        return result;
    }
    return DefSubclassProc(h, m, w, l);
}
}

// Reuses the native STATIC's text, font, alignment and accessibility. Reattaching
// updates its presentation without duplicating a subclass or allocating another state.
inline bool attach_painted_label(HWND h, LabelPresentation presentation = {}) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    wchar_t cls[16]{};
    if (!GetClassNameW(h, cls, 16) || lstrcmpiW(cls, L"STATIC"))
        return false;
    DWORD_PTR existing = 0;
    if (GetWindowSubclass(h, native_host_detail::label_proc, native_host_detail::label_id, &existing)) {
        *reinterpret_cast<LabelPresentation *>(existing) = presentation;
        InvalidateRect(h, nullptr, FALSE);
        return true;
    }
    auto p = new (std::nothrow) LabelPresentation(presentation);
    if (!p)
        return false;
    if (!SetWindowSubclass(h, native_host_detail::label_proc, native_host_detail::label_id,
                           reinterpret_cast<DWORD_PTR>(p))) {
        delete p;
        return false;
    }
    InvalidateRect(h, nullptr, FALSE);
    return true;
}
// Adapt legacy native class specifications to the existing engine factories.
// Coordinates are already physical pixels. Native label/edit/button classes retain
// their Win32 semantics. Dropdowns and tabs always use engine factories.
enum class NativeHostKind { Label, Edit, Button, Dropdown, Slider, Tabs };

inline HWND create_native_control(DWORD ex, NativeHostKind kind, const wchar_t *text, DWORD style, int x,
                                  int y, int width, int height, HWND parent, HMENU menu, HINSTANCE instance,
                                  void *data, const Theme &theme) {
    const int id = static_cast<int>(reinterpret_cast<INT_PTR>(menu));
    HWND control{};
    if (kind == NativeHostKind::Dropdown) {
        int unique = id;
        if (!unique) {
            unique = 30000;
            while (GetDlgItem(parent, unique))
                ++unique;
        }
        control = create_rounded_dropdown(parent, unique, theme, style);
        height = (std::min)(height, scale(30, window_dpi(parent)));
    } else if (kind == NativeHostKind::Slider)
        control = create_slider(parent, id, 0, 100, 0);
    else if (kind == NativeHostKind::Button &&
             ((style & BS_TYPEMASK) == BS_PUSHBUTTON || (style & BS_TYPEMASK) == BS_DEFPUSHBUTTON)) {
        control = create_action_button(parent, id, text);
        if (control) {
            auto native_style = GetWindowLongPtrW(control, GWL_STYLE);
            native_style |= style & WS_CLIPSIBLINGS;
            if (!(style & WS_TABSTOP))
                native_style &= ~static_cast<LONG_PTR>(WS_TABSTOP);
            SetWindowLongPtrW(control, GWL_STYLE, native_style);
        }
    } else if (kind == NativeHostKind::Tabs) {
        const wchar_t *empty[] = {L""};
        control = create_tabs(parent, id, empty, 1);
        if (control)
            TabCtrl_DeleteAllItems(control);
    } else {
        const wchar_t *cls = kind == NativeHostKind::Label    ? L"STATIC"
                             : kind == NativeHostKind::Edit   ? L"EDIT"
                             : kind == NativeHostKind::Button ? L"BUTTON"
                                                              : nullptr;
        return cls ? CreateWindowExW(ex, cls, text, style, x, y, width, height, parent, menu, instance, data)
                   : nullptr;
    }
    if (control) {
        place(control, x, y, width, height);
        if (!(style & WS_VISIBLE))
            ShowWindow(control, SW_HIDE);
        if (style & WS_DISABLED)
            EnableWindow(control, FALSE);
    }
    return control;
}

inline void attach_native_control(HWND h, const wchar_t *cls, DWORD style) {
    if (lstrcmpiW(cls, L"BUTTON") == 0) {
        if ((style & BS_TYPEMASK) == BS_AUTOCHECKBOX)
            rounded_checkbox::attach(h);
        else if ((style & BS_TYPEMASK) == BS_OWNERDRAW)
            track_action_hover(h);
    } else if (lstrcmpiW(cls, L"EDIT") == 0)
        style_input(h);
}
}
