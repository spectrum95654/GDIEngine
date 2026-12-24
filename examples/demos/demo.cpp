#include "../studio/studio.hpp"
#include "GDIControls.hpp"
#include "GDIChart.hpp"
#include "GDITheme.hpp"
#include "GDIPredator.hpp"
#include "GDIWidgets.hpp"
#include "GDIPopup.hpp"
#include <string>
#include <array>
#include <cwchar>
using namespace gdi_engine;

namespace {
constexpr int toggle_id = 100, slider_id = 101, combo_id = 102, menu_id = 103;
constexpr const wchar_t *ranges[] = {L"30 segundos", L"1 min",  L"2 min",  L"5 min",
                                     L"10 min",      L"15 min", L"30 min", L"1 hora"};

class Demo {
    HWND hwnd_{}, toggle_{}, slider_{}, combo_{}, menu_{};
    Theme theme_ = light_theme();
    ToggleStyle style_{&theme_, nullptr};
    GdiOwner<HFONT> font_;
    IconWorkspace icons_;
    TemperatureHistory history_;
    std::uint64_t now_ = 3600000;
    RECT chart_{}, value_{};
    unsigned dpi_ = 96;
    int selected_ = 3;

    void fonts() {
        GdiOwner<HFONT> next(create_font(dpi_, 14, L"Segoe UI"));
        if (!next)
            return;
        for (auto w : {toggle_, slider_, combo_, menu_})
            SendMessageW(w, WM_SETFONT, reinterpret_cast<WPARAM>(next.get()), TRUE);
        style_.font = next.get();
        font_ = std::move(next);
    }

    void layout() {
        int p = scale(16, dpi_);
        place(menu_, p + scale(548, dpi_), p, scale(38, dpi_), scale(29, dpi_));
        chart_ = {p, p + scale(36, dpi_), p + scale(586, dpi_), p + scale(422, dpi_)};
        place(toggle_, p, p + scale(456, dpi_), scale(180, dpi_), scale(30, dpi_));
        place(slider_, p, p + scale(494, dpi_), scale(500, dpi_), scale(30, dpi_));
        value_ = {p + scale(508, dpi_), p + scale(494, dpi_), p + scale(586, dpi_), p + scale(524, dpi_)};
        place(combo_, p, p + scale(532, dpi_), scale(586, dpi_), scale(28, dpi_));
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void change_range(int i) {
        if (i < 0 || i >= static_cast<int>(history_ranges.size()) || i == selected_)
            return;
        selected_ = i;
        history_.range = history_ranges[static_cast<std::size_t>(i)];
        set_dropdown(combo_, i);
        InvalidateRect(hwnd_, &chart_, FALSE);
    }

    void paint() {
        PaintScope paint(hwnd_);
        if (!paint.dc())
            return;
        paint_frame(hwnd_, paint.dc(), [&](HDC dc) {
            DrawContext c(dc, dpi_, theme_, &icons_);
            c.background(paint.dirty());
            wchar_t text[32];
            swprintf_s(text, 32, L"%d %%", slider_value(slider_));
            c.text(value_, text, font_.get(), theme_.text);
            temperature_chart(dc, chart_, dpi_, font_.get(), theme_, history_, now_);
            std::wstring hint = L"Historial de temperaturas · ";
            hint += ranges[selected_];
            c.text(
                {chart_.left, chart_.bottom + scale(3, dpi_), chart_.right, chart_.bottom + scale(27, dpi_)},
                hint.c_str(), font_.get(), theme_.muted);
        });
    }

public:
    LRESULT handle(HWND w, UINT m, WPARAM p, LPARAM l) {
        if (m == gdi_engine_theme_changed() && m) {
            theme_ = effective_window_theme(p != 0);
            if (toggle_)
                set_toggle(toggle_, p != 0);
            if (combo_)
                set_dropdown_theme(combo_, p ? theme_ : dropdown_light_theme());
            InvalidateRect(w, nullptr, FALSE);
            return 0;
        }
        switch (m) {
        case WM_CREATE: {
            hwnd_ = w;
            theme_ = effective_window_theme(inherited_dark(w).value_or(false));
            dpi_ = GetDpiForWindow(w);
            toggle_ = create_toggle(w, toggle_id, L"Tema oscuro", inherited_dark(w).value_or(false));
            slider_ = create_slider(w, slider_id, 0, 100, 50);
            combo_ = create_dropdown(w, combo_id, ranges, 8, selected_);
            menu_ = CreateWindowW(L"BUTTON", L"Intervalo (menú)",
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 1, 1, w,
                                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(menu_id)),
                                  GetModuleHandleW(nullptr), nullptr);
            if (!toggle_ || !slider_ || !combo_ || !menu_ || !style_toggle(toggle_, style_))
                return -1;
            set_gdi_engine_tooltip(menu_, L"Intervalo del historial");
            // Synthetic data only, generated once. No monitoring and no timer.
            for (unsigned i = 0; i <= 3600; ++i) {
                history_.add(0, i * 1000ull, 42 + (i % 97) / 3);
                history_.add(1, i * 1000ull, 35 + (i % 61) / 4);
                history_.add(2, i * 1000ull, 27 + (i % 43) / 5);
            }
            fonts();
            layout();
            return 0;
        }
        case WM_SIZE:
            if (toggle_)
                layout();
            return 0;
        case WM_DPICHANGED_AFTERPARENT:
        case WM_DPICHANGED: {
            dpi_ = GetDpiForWindow(w);
            fonts();
            auto r = reinterpret_cast<RECT *>(l);
            if (m == WM_DPICHANGED && r)
                SetWindowPos(w, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                             SWP_NOZORDER | SWP_NOACTIVATE);
            layout();
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto v = reinterpret_cast<MINMAXINFO *>(l);
            v->ptMinTrackSize = {scale(480, dpi_), scale(420, dpi_)};
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(p) == toggle_id && HIWORD(p) == BN_CLICKED) {
                set_window_theme(w, toggle_value(toggle_));
                theme_ = toggle_value(toggle_) ? dark_theme() : light_theme();
                InvalidateRect(w, nullptr, FALSE);
                set_dropdown_theme(combo_, toggle_value(toggle_) ? dark_theme() : dropdown_light_theme());
                for (auto c : {toggle_, slider_, menu_})
                    InvalidateRect(c, nullptr, FALSE);
                return 0;
            }
            if (LOWORD(p) == combo_id && HIWORD(p) == CBN_SELCHANGE) {
                change_range(dropdown_value(combo_));
                return 0;
            }
            if (LOWORD(p) == menu_id && HIWORD(p) == BN_CLICKED) {
                auto i = popup_dropdown(menu_, ranges, 8, selected_);
                if (i)
                    change_range(i - 1);
                return 0;
            }
            break;
        case WM_HSCROLL:
            if (reinterpret_cast<HWND>(l) == slider_) {
                InvalidateRect(w, &value_, FALSE);
                return 0;
            }
            break;
        case WM_NOTIFY: {
            auto n = reinterpret_cast<NMHDR *>(l);
            if (n && n->hwndFrom == slider_ && n->code == NM_CUSTOMDRAW)
                return paint_slider(*reinterpret_cast<NMCUSTOMDRAW *>(l), theme_);
            break;
        }
        case WM_DRAWITEM: {
            auto d = reinterpret_cast<DRAWITEMSTRUCT *>(l);
            if (d && d->CtlID == menu_id) {
                draw_history_menu_button(*d);
                return TRUE;
            }
            break;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            paint();
            return 0;
        case WM_DESTROY:
            return 0;
        }
        return DefWindowProcW(w, m, p, l);
    }
};

LRESULT CALLBACK proc(HWND w, UINT m, WPARAM p, LPARAM l) {
    auto demo = reinterpret_cast<Demo *>(GetWindowLongPtrW(w, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        demo = static_cast<Demo *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(w, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(demo));
    }
    return demo ? demo->handle(w, m, p, l) : DefWindowProcW(w, m, p, l);
}
}

studio::PagePtr studio::graphs(HWND parent) {
    return make_page<Demo>(parent, L"GDIEngine.Demo", proc, L"Demostración");
}
