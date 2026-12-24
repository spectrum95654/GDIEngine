#include "GDIDialog.hpp"
#include "GDIDialogLayout.hpp"
#include "GDIAction.hpp"
#include "GDIWindow.hpp"
#include "GDIScrollBar.hpp"
#include <windowsx.h>

namespace gdi_engine {
namespace {
constexpr UINT scroll_id = 200;

struct State {
    const DialogConfig &config;
    HWND owner, hwnd{}, ok{}, cancel{};
    WindowHeader header;
    ScrollBar scroll;
    GdiOwner<HFONT> font, action_font;
    Theme theme{};
    DialogLayout geometry{};
    unsigned dpi = 96;
    int text_height = 0;
    bool dark = false, initialized = false;

    State(const DialogConfig &c, HWND o) : config(c), owner(o) {}

    const wchar_t *accept_label() const noexcept {
        return config.accept ? config.accept : action_spec(config.accept_action).label;
    }

    const wchar_t *cancel_label() const noexcept {
        return config.cancel ? config.cancel : action_spec(config.cancel_action).label;
    }
};

RECT rect(Box b) noexcept {
    return {b.x, b.y, b.x + b.width, b.y + b.height};
}

int measure(State &s, int width) noexcept {
    auto dc = GetDC(s.hwnd);
    if (!dc)
        return 0;
    int saved = SaveDC(dc);
    if (s.font)
        SelectObject(dc, s.font.get());
    RECT r{0, 0, std::max(1, width), 0};
    DrawTextW(dc, s.config.message ? s.config.message : L"", -1, &r,
              DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
    if (saved)
        RestoreDC(dc, saved);
    ReleaseDC(s.hwnd, dc);
    return std::max(0, static_cast<int>(r.bottom));
}

bool layout(State &s, bool center) noexcept {
    s.dpi = window_dpi(s.hwnd);
    s.font.reset(create_font(s.dpi));
    s.action_font.reset(create_font(s.dpi, action_font_size));
    RECT owner{};
    GetWindowRect(s.owner, &owner);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(MonitorFromWindow(center ? s.owner : s.hwnd, MONITOR_DEFAULTTONEAREST), &mi))
        mi.rcWork = {0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    const int mw = std::max(1, static_cast<int>(mi.rcWork.right - mi.rcWork.left) - scale(16, s.dpi)),
              mh = std::max(1, static_cast<int>(mi.rcWork.bottom - mi.rcWork.top) - scale(16, s.dpi));
    const bool confirm = s.config.kind == DialogKind::Confirmation;
    auto dc = GetDC(s.hwnd);
    const int aw = measure_action_button(dc, s.action_font.get(), s.accept_label(), s.dpi),
              cw = confirm ? measure_action_button(dc, s.action_font.get(), s.cancel_label(), s.dpi) : 0;
    if (dc)
        ReleaseDC(s.hwnd, dc);
    auto g = dialog_layout(s.dpi, mw, mh, 0, confirm, aw, cw);
    s.text_height = measure(s, g.message.width);
    g = dialog_layout(s.dpi, mw, mh, s.text_height, confirm, aw, cw);
    if (g.scroll.width) {
        s.text_height = measure(s, g.message.width);
        g = dialog_layout(s.dpi, mw, mh, s.text_height, confirm, aw, cw);
    }
    s.geometry = g;
    RECT old{};
    GetWindowRect(s.hwnd, &old);
    int x = center ? (owner.left + owner.right - g.width) / 2 : old.left,
        y = center ? (owner.top + owner.bottom - g.height) / 2 : old.top;
    x = std::clamp(x, static_cast<int>(mi.rcWork.left),
                   std::max(static_cast<int>(mi.rcWork.left), static_cast<int>(mi.rcWork.right) - g.width));
    y = std::clamp(y, static_cast<int>(mi.rcWork.top),
                   std::max(static_cast<int>(mi.rcWork.top), static_cast<int>(mi.rcWork.bottom) - g.height));
    SetWindowPos(s.hwnd, nullptr, x, y, g.width, g.height, SWP_NOZORDER | SWP_NOACTIVATE);
    s.header.place(g.width, s.dpi);
    place(s.ok, g.accept.x, g.accept.y, g.accept.width, g.accept.height);
    if (s.cancel)
        place(s.cancel, g.cancel.x, g.cancel.y, g.cancel.width, g.cancel.height);
    if (g.scroll.width && !s.scroll.hwnd() &&
        !s.scroll.create(s.hwnd, scroll_id, Axis::Vertical, s.theme, true, false)) {
        return false;
    }
    if (s.scroll.hwnd()) {
        s.scroll.place(g.scroll.x, g.scroll.y, g.scroll.height, s.dpi);
        s.scroll.set_range(s.text_height, g.viewport, scale(20, s.dpi));
    }
    InvalidateRect(s.hwnd, nullptr, FALSE);
    return true;
}

void set_theme(State &s, bool dark) noexcept {
    s.dark = dark;
    s.theme = window_theme(dark);
    s.header.set_dark(dark);
    apply_window_frame(s.hwnd, dark);
    s.scroll.set_theme(s.theme);
    RedrawWindow(s.hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

INT_PTR CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, DWLP_USER));
    if (m == WM_INITDIALOG) {
        s = reinterpret_cast<State *>(l);
        s->hwnd = h;
        SetWindowLongPtrW(h, DWLP_USER, l);
        s->dark = inherited_dark(s->owner).value_or(false);
        s->theme = window_theme(s->dark);
        HeaderButton close{0, L"Cerrar", HeaderCommand::Close};
        if (!s->header.create(h, {s->config.title, s->config.subtitle, s->config.icon, s->dark, &close, 1})) {
            EndDialog(h, -2);
            return TRUE;
        }
        auto button = [&](int id, const wchar_t *text) {
            return CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
                                   0, 1, 1, h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                   GetModuleHandleW(nullptr), nullptr);
        };
        s->ok = button(IDOK, s->accept_label());
        if (s->config.kind == DialogKind::Confirmation)
            s->cancel = button(IDCANCEL, s->cancel_label());
        if (!s->ok || !track_action_hover(s->ok) ||
            (s->config.kind == DialogKind::Confirmation && (!s->cancel || !track_action_hover(s->cancel)))) {
            EndDialog(h, -2);
            return TRUE;
        }
        SetWindowTextW(h, s->config.title ? s->config.title : L"");
        set_theme(*s, s->dark);
        if (!layout(*s, true)) {
            EndDialog(h, -2);
            return TRUE;
        }
        s->initialized = true;
        SendMessageW(h, DM_SETDEFID, s->cancel ? IDCANCEL : IDOK, 0);
        SetFocus(s->cancel ? s->cancel : s->ok);
        return FALSE;
    }
    if (!s)
        return FALSE;
    if (m == gdi_engine_theme_changed() && m) {
        set_theme(*s, w != 0);
        return TRUE;
    }
    switch (m) {
    case WM_PAINT: {
        PaintScope p(h);
        if (!p.dc())
            return TRUE;
        paint_frame(h, p.dc(), [&](HDC dc) {
            fill(dc, p.dirty(), s->theme.background);
            auto r = rect(s->geometry.message);
            DcState save(dc);
            if (save) {
                IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
                r.top -= s->scroll.position();
                r.bottom = r.top + s->text_height;
                SetBkMode(dc, TRANSPARENT);
                SetTextColor(dc, s->theme.text);
                if (s->font)
                    SelectObject(dc, s->font.get());
                DrawTextW(dc, s->config.message ? s->config.message : L"", -1, &r,
                          DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
            }
        });
        return TRUE;
    }
    case WM_DRAWITEM:
        if (l) {
            auto &d = *reinterpret_cast<const DRAWITEMSTRUCT *>(l);
            if (d.CtlID == IDOK || d.CtlID == IDCANCEL) {
                paint_region(d.hDC, d.rcItem, [&](HDC dc) {
                    auto item = d;
                    item.hDC = dc;
                    paint_action_button(item, s->theme, s->action_font.get(),
                                        item.CtlID == IDOK ? s->config.accept_action
                                                           : s->config.cancel_action);
                });
                return TRUE;
            }
        }
        break;
    case WM_ERASEBKGND:
        return TRUE;
    case WM_NOTIFY:
        if (l && reinterpret_cast<NMHDR *>(l)->code == GDI_ENGINE_SCROLL_CHANGED) {
            auto r = rect(s->geometry.message);
            InvalidateRect(h, &r, FALSE);
            return TRUE;
        }
        break;
    case WM_MOUSEWHEEL:
        if (s->scroll.wheel(GET_WHEEL_DELTA_WPARAM(w)))
            return TRUE;
        break;
    case WM_DPICHANGED:
        if (s->initialized) {
            auto r = reinterpret_cast<const RECT *>(l);
            SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            if (!layout(*s, false))
                EndDialog(h, -2);
            return TRUE;
        }
        break;
    case WM_COMMAND:
        if (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL) {
            EndDialog(h, LOWORD(w));
            return TRUE;
        }
        break;
    case WM_CLOSE:
        EndDialog(h, IDCANCEL);
        return TRUE;
    case WM_NCDESTROY:
        SetWindowLongPtrW(h, DWLP_USER, 0);
        break;
    }
    return FALSE;
}

// Standard DLGTEMPLATE followed by empty menu/class/title (no resource dependency).
#pragma pack(push, 2)

struct Template {
    DLGTEMPLATE dialog;
    WORD menu, klass, title;
};

#pragma pack(pop)
}

DialogResult show_dialog(HWND owner, const DialogConfig &config) noexcept {
    if (!owner || !action_available(config.accept_action) ||
        (config.kind == DialogKind::Confirmation && !action_available(config.cancel_action)) ||
        GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId())
        return DialogResult::Failed;
    State s{config, owner};
    alignas(DWORD) Template t{};
    t.dialog.style = WS_POPUP | WS_SYSMENU | WS_CLIPCHILDREN;
    t.dialog.dwExtendedStyle = WS_EX_CONTROLPARENT;
    t.dialog.cx = 200;
    t.dialog.cy = 100;
    auto result = DialogBoxIndirectParamW(GetModuleHandleW(nullptr), &t.dialog, owner, proc,
                                          reinterpret_cast<LPARAM>(&s));
    return !s.initialized || result < 0 ? DialogResult::Failed
           : result == IDOK             ? DialogResult::Accepted
                                        : DialogResult::Cancelled;
}

DialogResult show_standalone_dialog(const DialogConfig &config, bool dark) noexcept {
    POINT point{};
    GetCursorPos(&point);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (GetMonitorInfoW(MonitorFromPoint(point, MONITOR_DEFAULTTONEAREST), &mi)) {
        point.x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left) / 2;
        point.y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top) / 2;
    }
    auto owner = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, point.x, point.y, 1, 1, nullptr,
                                 nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!owner)
        return DialogResult::Failed;
    const auto result = set_window_theme(owner, dark) ? show_dialog(owner, config) : DialogResult::Failed;
    DestroyWindow(owner);
    return result;
}
}
