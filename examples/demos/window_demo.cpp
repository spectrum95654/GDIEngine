#include "../studio/studio.hpp"
#include "GDIWindow.hpp"
#include "GDITheme.hpp"
#include "GDIDialog.hpp"
#include "GDIList.hpp"
#include "GDIPredator.hpp"
#include <cwchar>
using namespace gdi_engine;

namespace {
constexpr unsigned theme_id = 100, refresh_id = 101, history_id = 102;

struct State {
    WindowHeader header;
    bool dark = false;
    bool refreshed = false;
    bool live_resize = false;
    WPARAM size_kind = SIZE_RESTORED;
    unsigned range = 300;
    bool close_on_blur = false;
};

void refresh_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, void *) {
    draw_list_glyph(dc, ListGlyph::Refresh, r, ink, paper);
}

void theme_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, void *context) {
    auto s = static_cast<State *>(context);
    draw_list_glyph(dc, s->dark ? ListGlyph::Sun : ListGlyph::Moon, r, ink, paper);
}

void history_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, void *) {
    draw_predator(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, r.right - r.left,
                  PredatorGlyph::ExtraClock, ink, paper);
}

void layout(HWND h, State &s) {
    RECT r{};
    GetClientRect(h, &r);
    s.header.place(r.right, GetDpiForWindow(h));
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    LRESULT res = 0;
    if (window_frame_message(h, m, w, l, res))
        return res;
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    if (m == gdi_engine_theme_changed() && m) {
        s->dark = w != 0;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    switch (m) {
    case WM_CREATE: {
        s->dark = inherited_dark(h).value_or(false);
        if (!set_window_theme(h, inherited_dark(h).value_or(false)))
            return -1;
        HeaderButton a[] = {{refresh_id, L"Actualizar", HeaderCommand::Action, refresh_icon},
                            {history_id, L"Históricos", HeaderCommand::Action, history_icon},
                            {theme_id, L"Cambiar tema", HeaderCommand::Action, theme_icon, s},
                            {0, L"Minimizar", HeaderCommand::Minimize},
                            {0, L"Maximizar / restaurar", HeaderCommand::MaximizeRestore},
                            {0, L"Cerrar", HeaderCommand::Close}};
        if (!s->header.create(h,
                              {L"GDIStudio v0.8.46 x64", L"By Abel Elias Ledo Amachi",
                               LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101)), s->dark, a, 6}))
            return -1;
        apply_window_frame(h, s->dark);
        layout(h, *s);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto p = reinterpret_cast<MINMAXINFO *>(l);
        const auto dpi = GetDpiForWindow(h);
        p->ptMinTrackSize.x = scale(320, dpi);
        p->ptMinTrackSize.y = scale(180, dpi);
        return 0;
    }
    case WM_ENTERSIZEMOVE:
        s->live_resize = true;
        return 0;
    case WM_SIZE: {
        LiveLayoutScope scope(s->live_resize);
        if (w != SIZE_MINIMIZED)
            layout(h, *s);
        if (s->size_kind != w) {
            s->size_kind = w;
            s->header.invalidate_button(4);
        }
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_EXITSIZEMOVE:
        s->live_resize = false;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_DPICHANGED: {
        const auto r = reinterpret_cast<RECT *>(l);
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        layout(h, *s);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED) {
            switch (LOWORD(w)) {
            case theme_id:
                set_window_theme(h, !s->dark);
                break;
            case refresh_id:
                s->refreshed =
                    show_dialog(h, {L"Confirmación", L"GDIEngine", L"¿Actualizar la vista de demostración?",
                                    DialogKind::Confirmation}) == DialogResult::Accepted;
                break;
            case history_id: {
                const int chosen = history_menu(s->header.button(1), s->range, s->close_on_blur);
                if (chosen > 0)
                    s->range = static_cast<unsigned>(chosen);
                else if (chosen == -1)
                    s->close_on_blur = !s->close_on_blur;
                break;
            }
            default:
                break;
            }
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    case WM_PAINT: {
        PaintScope p(h);
        if (!p.dc())
            return 0;
        paint_frame(h, p.dc(), [&](HDC dc) {
            const auto dpi = GetDpiForWindow(h);
            const auto t = list_theme(s->dark);
            DrawContext c(dc, dpi, t);
            c.background(p.dirty());
            RECT r{};
            GetClientRect(h, &r);
            r.left += scale(16, dpi);
            r.right -= scale(16, dpi);
            r.top = s->header.content_top() + scale(4, dpi);
            r.bottom = r.top + scale(36, dpi);
            GdiOwner<HFONT> font(create_font(dpi, font_title));
            c.text(r, s->refreshed ? L"Acción de ejemplo recibida" : L"Encabezado modular de 28 DIP",
                   font.get(), t.text);
            r.top = r.bottom;
            r.bottom += scale(32, dpi);
            wchar_t value[100]{};
            swprintf_s(value, 100, L"Histórico: %u s · Cierre al perder foco: %ls (preferencia de ejemplo)",
                       s->range, s->close_on_blur ? L"Sí" : L"No");
            c.text(r, value, font.get(), t.muted);
        });
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}

studio::PagePtr studio::frame(HWND parent) {
    return make_page<State>(parent, L"GDIEngine.HeaderDemo", proc, L"Ventana y encabezado", true);
}
