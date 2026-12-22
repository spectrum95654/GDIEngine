#include "GDIPopup.hpp"
#include "GDIResources.hpp"
#include <commctrl.h>
#include <new>
#include <memory>

namespace gdi_engine {
namespace {
constexpr wchar_t tip_class[] = L"GDIEngine.Tooltip";
constexpr wchar_t tip_property[] = L"GDIEngine.Tooltip.Attachment";

bool reg(const wchar_t *name, WNDPROC proc) {
    WNDCLASSW c{};
    c.lpfnWndProc = proc;
    c.hInstance = GetModuleHandleW(nullptr);
    c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    c.lpszClassName = name;
    return RegisterClassW(&c) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

LRESULT CALLBACK tip_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_NCDESTROY)
        RemovePropW(h, tip_property);
    if (m == WM_NCHITTEST)
        return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_PAINT) {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto d = window_dpi(h);
            auto t = effective_window_theme(GetWindowLongPtrW(h, GWLP_USERDATA) != 0);
            fill(dc, r, t.background);
            rounded(dc, r, scale(12, d), t.surface, t.border);
            wchar_t text[512]{};
            GetWindowTextW(h, text, 512);
            GdiOwner<HFONT> f(create_font(d, font_secondary));
            InflateRect(&r, -scale(8, d), -scale(4, d));
            DrawContext c(dc, d, t);
            c.text(r, text, f.get(), t.text);
        });
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}

HWND show_gdi_engine_tooltip(HWND anchor, const wchar_t *text, bool dark) noexcept {
    if (!anchor || !text || !*text || !reg(tip_class, tip_proc))
        return nullptr;
    RECT a{};
    if (!GetWindowRect(anchor, &a))
        return nullptr;
    auto d = window_dpi(anchor);
    auto dc = GetDC(anchor);
    SIZE z{};
    GdiOwner<HFONT> f(create_font(d, font_secondary));
    if (dc) {
        {
            DcState guard(dc);
            if (f)
                SelectObject(dc, f.get());
            GetTextExtentPoint32W(dc, text, lstrlenW(text), &z);
        }
        ReleaseDC(anchor, dc);
    }
    MONITORINFO mi{sizeof(mi)};
    if (!GetMonitorInfoW(MonitorFromWindow(anchor, MONITOR_DEFAULTTONEAREST), &mi))
        return nullptr;
    int width =
            std::min<int>(std::max<int>(scale(30, d), z.cx + scale(16, d)), mi.rcWork.right - mi.rcWork.left),
        height = scale(26, d);
    int x = std::clamp<int>(a.left, mi.rcWork.left, mi.rcWork.right - width), y = a.bottom + scale(4, d);
    if (y + height > mi.rcWork.bottom)
        y = a.top - height - scale(4, d);
    y = std::clamp<int>(y, mi.rcWork.top, std::max<int>(mi.rcWork.top, mi.rcWork.bottom - height));
    auto h = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, tip_class, text,
                             WS_POPUP, x, y, width, height, GetAncestor(anchor, GA_ROOT), nullptr,
                             GetModuleHandleW(nullptr), nullptr);
    if (h) {
        SetWindowLongPtrW(h, GWLP_USERDATA, dark);
        ShowWindow(h, SW_SHOWNOACTIVATE);
    }
    return h;
}

namespace {
constexpr UINT_PTR tooltip_id = 0x578;

struct Tooltip {
    HWND anchor = nullptr, owner = nullptr, tip = nullptr;
    bool tracking = false;
    int explicit_dark = -1;
    std::unique_ptr<wchar_t[]> text;
};

void dismiss(Tooltip &s) {
    auto h = s.tip;
    s.tip = nullptr;
    if (h && GetPropW(h, tip_property) == reinterpret_cast<HANDLE>(&s)) {
        RemovePropW(h, tip_property);
        DestroyWindow(h);
    }
}

void cancel_tracking(HWND h, Tooltip &s) {
    if (s.tracking) {
        TRACKMOUSEEVENT t{sizeof(t), TME_CANCEL | TME_HOVER | TME_LEAVE, h, 0};
        TrackMouseEvent(&t);
        s.tracking = false;
    }
    dismiss(s);
}

LRESULT CALLBACK owner_subclass(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<Tooltip *>(ref);
    if (m == WM_NCDESTROY) {
        cancel_tracking(s->anchor, *s);
        s->owner = nullptr;
        RemoveWindowSubclass(h, owner_subclass, id);
    } else if ((m == WM_ACTIVATE && LOWORD(w) == WA_INACTIVE) || m == WM_WINDOWPOSCHANGED ||
               m == WM_SHOWWINDOW || m == WM_CANCELMODE || m == WM_DPICHANGED)
        cancel_tracking(s->anchor, *s);
    return DefSubclassProc(h, m, w, l);
}

void detach(HWND h, Tooltip &s) {
    cancel_tracking(h, s);
    if (s.owner && s.owner != h)
        RemoveWindowSubclass(s.owner, owner_subclass, reinterpret_cast<UINT_PTR>(h));
}

LRESULT CALLBACK tooltip_subclass(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<Tooltip *>(ref);
    if (m == gdi_engine_theme_changed() && m) {
        cancel_tracking(h, *s);
        return DefSubclassProc(h, m, w, l);
    }
    switch (m) {
    case WM_MOUSEMOVE:
        if (!s->tracking && IsWindowEnabled(h)) {
            TRACKMOUSEEVENT t{sizeof(t), TME_HOVER | TME_LEAVE, h, HOVER_DEFAULT};
            s->tracking = TrackMouseEvent(&t) != FALSE;
        }
        break;
    case WM_MOUSEHOVER:
        if (s->tracking && !s->tip && IsWindowVisible(h) && IsWindowEnabled(h)) {
            s->tip = show_gdi_engine_tooltip(
                h, s->text.get(),
                (s->explicit_dark < 0 ? inherited_dark(h).value_or(false) : s->explicit_dark != 0));
            if (s->tip && !SetPropW(s->tip, tip_property, reinterpret_cast<HANDLE>(s))) {
                DestroyWindow(s->tip);
                s->tip = nullptr;
            }
        }
        break;
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE)
            cancel_tracking(h, *s);
        break;
    case WM_MOUSELEAVE:
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
    case WM_CANCELMODE:
    case WM_KILLFOCUS:
    case WM_SHOWWINDOW:
    case WM_ENABLE:
    case WM_WINDOWPOSCHANGED:
    case WM_DPICHANGED_AFTERPARENT:
        cancel_tracking(h, *s);
        break;
    case WM_NCDESTROY:
        detach(h, *s);
        RemoveWindowSubclass(h, tooltip_subclass, id);
        delete s;
        break;
    }
    return DefSubclassProc(h, m, w, l);
}
}

static bool attach_tooltip(HWND h, const wchar_t *text, int explicit_dark) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    DWORD_PTR ref = 0;
    auto existing = GetWindowSubclass(h, tooltip_subclass, tooltip_id, &ref);
    auto s = reinterpret_cast<Tooltip *>(ref);
    if (!text || !*text) {
        if (existing) {
            detach(h, *s);
            RemoveWindowSubclass(h, tooltip_subclass, tooltip_id);
            delete s;
        }
        return true;
    }
    const auto length = std::min(511, lstrlenW(text));
    auto copied =
        std::unique_ptr<wchar_t[]>(new (std::nothrow) wchar_t[static_cast<std::size_t>(length) + 1]);
    if (!copied)
        return false;
    lstrcpynW(copied.get(), text, length + 1);
    if (!existing) {
        s = new (std::nothrow) Tooltip{};
        if (!s)
            return false;
        s->anchor = h;
        s->owner = GetAncestor(h, GA_ROOT);
        if (!SetWindowSubclass(h, tooltip_subclass, tooltip_id, reinterpret_cast<DWORD_PTR>(s))) {
            delete s;
            return false;
        }
        if (s->owner && s->owner != h &&
            !SetWindowSubclass(s->owner, owner_subclass, reinterpret_cast<UINT_PTR>(h),
                               reinterpret_cast<DWORD_PTR>(s))) {
            RemoveWindowSubclass(h, tooltip_subclass, tooltip_id);
            delete s;
            return false;
        }
    } else
        cancel_tracking(h, *s);
    s->explicit_dark = explicit_dark;
    s->text = std::move(copied);
    POINT pt{};
    if (IsWindowVisible(h) && IsWindowEnabled(h) && GetCursorPos(&pt) && WindowFromPoint(pt) == h) {
        TRACKMOUSEEVENT t{sizeof(t), TME_HOVER | TME_LEAVE, h, HOVER_DEFAULT};
        s->tracking = TrackMouseEvent(&t) != FALSE;
    }
    return true;
}

bool set_gdi_engine_tooltip(HWND h, const wchar_t *text) noexcept {
    return attach_tooltip(h, text, -1);
}

bool set_gdi_engine_tooltip_theme(HWND h, const wchar_t *text, bool dark) noexcept {
    return attach_tooltip(h, text, dark ? 1 : 0);
}

}
