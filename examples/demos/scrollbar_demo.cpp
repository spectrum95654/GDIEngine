#include "GDIAction.hpp"
#include "../studio/studio.hpp"
#include "GDIScrollBar.hpp"
#include "GDITheme.hpp"
#include "GDIResources.hpp"
#include <windowsx.h>
#include <cwchar>
using namespace gdi_engine;

namespace {
struct State {
    ScrollBar v, h;
    bool dark = false;
    RECT view{};
    unsigned dpi = 96;
};

void layout(HWND w, State &s) {
    RECT r{};
    GetClientRect(w, &r);
    s.dpi = GetDpiForWindow(w);
    if (!s.dpi)
        s.dpi = 96;
    const int bar = scale(14, s.dpi);
    int width = std::max(0, static_cast<int>(r.right)),
        height = std::max(0, static_cast<int>(r.bottom) - scale(34, s.dpi));
    const int cw = scale(960, s.dpi), ch = scale(1600, s.dpi);
    bool v = ch > height, h = cw > width;
    if (v)
        h = cw > std::max(0, width - bar);
    if (h)
        v = ch > std::max(0, height - bar);
    s.view = {0, scale(34, s.dpi), std::max(0, width - (v ? bar : 0)),
              scale(34, s.dpi) + std::max(0, height - (h ? bar : 0))};
    place(GetDlgItem(w, 103), scale(4, s.dpi), scale(3, s.dpi), scale(120, s.dpi), scale(26, s.dpi));
    s.v.place(s.view.right, s.view.top, s.view.bottom - s.view.top, s.dpi);
    s.h.place(0, s.view.bottom, s.view.right, s.dpi);
    s.v.set_range(ch, s.view.bottom - s.view.top, scale(32, s.dpi));
    s.h.set_range(cw, s.view.right, scale(32, s.dpi));
    InvalidateRect(w, nullptr, FALSE);
}

LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    auto *s = reinterpret_cast<State *>(GetWindowLongPtrW(w, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(lp)->lpCreateParams);
        SetWindowLongPtrW(w, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(w, m, wp, lp);
    if (m == gdi_engine_theme_changed() && m) {
        s->dark = wp != 0;
        s->v.set_theme(effective_window_theme(s->dark));
        s->h.set_theme(effective_window_theme(s->dark));
        InvalidateRect(w, nullptr, FALSE);
        return 0;
    }
    switch (m) {
    case WM_CREATE: {
        s->dark = inherited_dark(w).value_or(false);
        if (!s->v.create(w, 101, Axis::Vertical) || !s->h.create(w, 102, Axis::Horizontal))
            return -1;
        auto b = create_action_button(w, 103, L"Cambiar tema");
        if (!b)
            return -1;
        place(b, 4, 3, 120, 26);
        layout(w, *s);
        return 0;
    }
    case WM_SIZE:
        layout(w, *s);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
    case WM_DPICHANGED: {
        auto *r = reinterpret_cast<RECT *>(lp);
        if (m == WM_DPICHANGED && r)
            SetWindowPos(w, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        layout(w, *s);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == 103) {
            s->dark = !s->dark;
            set_window_theme(w, s->dark);
            auto t = s->dark ? dark_theme() : light_theme();
            s->v.set_theme(t);
            s->h.set_theme(t);
            InvalidateRect(w, nullptr, FALSE);
        }
        return 0;
    case WM_NOTIFY: {
        auto *n = reinterpret_cast<NMHDR *>(lp);
        if (n->code == GDI_ENGINE_SCROLL_CHANGED)
            InvalidateRect(w, &s->view, FALSE);
        return 0;
    }
    case WM_MOUSEWHEEL:
        if (GET_KEYSTATE_WPARAM(wp) & MK_SHIFT)
            s->h.wheel(GET_WHEEL_DELTA_WPARAM(wp));
        else
            s->v.wheel(GET_WHEEL_DELTA_WPARAM(wp));
        return 0;
    case WM_MOUSEHWHEEL:
        s->h.wheel(GET_WHEEL_DELTA_WPARAM(wp), true);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(w);
        if (!p.dc())
            return 0;
        paint_frame(w, p.dc(), [&](HDC dc) {
            auto t = s->dark ? dark_theme() : light_theme();
            fill(dc, p.dirty(), t.background);
            DcState guard(dc);
            if (!guard)
                return;
            IntersectClipRect(dc, s->view.left, s->view.top, s->view.right, s->view.bottom);
            GdiOwner<HFONT> font(create_font(s->dpi, 13, L"Segoe UI"));
            DrawContext c(dc, s->dpi, t);
            const int step = scale(32, s->dpi), y = s->v.position(), x = s->h.position(), first = y / step;
            for (int i = first; i < 50; ++i) {
                int top = s->view.top + i * step - y;
                if (top >= s->view.bottom)
                    break;
                for (int j = 0; j < 6; ++j) {
                    int left = scale(160 * j, s->dpi) - x;
                    RECT r{left, top, left + scale(157, s->dpi), top + step - 2};
                    if (!RectVisible(dc, &r))
                        continue;
                    rounded(dc, r, scale(6, s->dpi), t.surface, t.border);
                    wchar_t text[64]{};
                    swprintf_s(text, 64, L"Fila %d · Columna %d", i + 1, j + 1);
                    r.left += scale(8, s->dpi);
                    c.text(r, text, font.get(), t.text);
                }
            }
        });
        return 0;
    }
    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}
}

studio::PagePtr studio::scrollbars(HWND parent) {
    return make_page<State>(parent, L"GDI.Scroll.Demo", proc, L"Demostración");
}
