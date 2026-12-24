#include "../studio/studio.hpp"
// Development-only gallery for additional widgets and the active card. No real hardware or logs.
#include "GDIControls.hpp"
#include "GDIWidgets.hpp"
#include "GDIPredatorActiveCard.hpp"
#include "GDIInput.hpp"
#include "GDIChart.hpp"
#include "GDIGrid.hpp"
#include <windowsx.h>
#include <cwchar>
using namespace gdi_engine;

namespace {
enum {
    range_id = 1,
    segment_id,
    split_id,
    toolbar_id,
    edit_id,
    log_id,
    search_id,
    theme_action = 101,
    copy_action,
    follow_action,
    clear_filter_action,
    save_action,
    save_as_action,
    style_action
};

const PopupItem save_menu[] = {{save_as_action, L"Guardar como"}, {clear_filter_action, L"Quitar filtro"}};

struct State {
    bool dark = false, follow = false, notice = true;
    int log_count = 1000, log_style = 0;
    GdiOwner<HFONT> font, value_font, battery_font;
    wchar_t message[100] = L"Demostración sin operaciones de hardware";
};

unsigned dpi(HWND h) {
    auto d = GetDpiForWindow(h);
    return d ? d : 96;
}

void search_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    int n = std::min<int>(r.right - r.left, r.bottom - r.top);
    detail::cached_geometry(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, n,
                            {detail::IconFamily::UiDetail, 2}, ink, paper, [](GlyphCanvas &c) {
                                c.circle(10, 10, 6);
                                c.line(14, 14, 20, 20);
                            });
}

void save_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    int n = std::min<int>(r.right - r.left, r.bottom - r.top);
    detail::cached_geometry(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, n,
                            {detail::IconFamily::UiDetail, 10}, ink, paper, [](GlyphCanvas &c) {
                                c.path({{4, 4}, {17, 4}, {20, 7}, {20, 20}, {4, 20}, {4, 4}});
                                c.path({{8, 4}, {8, 10}, {16, 10}, {16, 4}});
                                c.rounded(8, 14, 16, 20, 2);
                            });
}

bool log_read(void *, int row, LogRecord &out) noexcept {
    out.severity = static_cast<LogSeverity>(row % 5);
    swprintf_s(out.time, 32, L"14:%02d:%02d", row / 60 % 60, row % 60);
    swprintf_s(out.message, 512, L"Registro de demostración %d", row + 1);
    return true;
}

BOOL CALLBACK setfont(HWND h, LPARAM l) {
    SendMessageW(h, WM_SETFONT, static_cast<WPARAM>(l), FALSE);
    return TRUE;
}

void fonts(HWND h, State &s) {
    GdiOwner<HFONT> f(create_font(dpi(h), standard_visual_metrics.text_size, default_font_face)),
        v(create_font(dpi(h), 22, L"Segoe UI", FW_SEMIBOLD));
    if (f) {
        EnumChildWindows(h, setfont, reinterpret_cast<LPARAM>(f.get()));
        s.font = std::move(f);
    }
    if (v)
        s.value_font = std::move(v);
    GdiOwner<HFONT> b(create_font(dpi(h), 20, L"Segoe UI"));
    if (b)
        s.battery_font = std::move(b);
}

void layout(HWND h) {
    RECT r{};
    GetClientRect(h, &r);
    auto d = dpi(h);
    auto p = [d](int v) { return scale(v, d); };
    int w = std::max(1, static_cast<int>(r.right) - p(24)), half = std::max(1, (w - p(12)) / 2),
        x = p(24) + half;
    auto at = [&](int id, int left, int y, int width, int ht) {
        place(GetDlgItem(h, id), left, p(y), width, p(ht));
    };
    at(toolbar_id, p(12), 12, w, 36);
    at(range_id, p(12), 82, half, 32);
    at(segment_id, x, 82, half, 32);
    at(edit_id, p(12), 124, half, 32);
    at(split_id, x, 124, half, 32);
    at(search_id, p(12), 480, w, 32);
    place(GetDlgItem(h, log_id), p(12), p(520), w, std::max(1, static_cast<int>(r.bottom) - p(532)));
}

RECT notice_rect(HWND h) {
    RECT r{};
    GetClientRect(h, &r);
    auto d = dpi(h);
    return {scale(12, d), scale(175, d), r.right - scale(12, d), scale(233, d)};
}

void paint(HWND h, HDC dc, State &s) {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto d = dpi(h);
    auto p = [d](int v) { return scale(v, d); };
    auto t = effective_window_theme(s.dark);
    DrawContext c(dc, d, t);
    c.background(r);
    int width = std::max(1, static_cast<int>(r.right) - p(24)), half = (width - p(12)) / 2, x = p(24) + half;
    RangeValues v;
    get_range_slider(GetDlgItem(h, range_id), v);
    wchar_t label[64]{};
    swprintf_s(label, 64, L"Rango: %d — %d", v.lower, v.upper);
    c.text({p(12), p(56), p(12) + half, p(80)}, label, s.font.get(), t.text);
    c.text({x, p(56), r.right - p(12), p(80)}, L"Selector segmentado", s.font.get(), t.text);
    paint_validation_message(dc, {p(12), p(158), p(12) + half, p(174)}, d, t, s.font.get(),
                             input_validation(GetDlgItem(h, edit_id)), L"Escriba un entero de 0 a 100");
    if (s.notice)
        paint_notice(dc, notice_rect(h), d, t, s.font.get(), NoticeKind::Info, L"GDIEngine", s.message, true);
    paint_state_indicator(dc, {p(12), p(240), p(12) + half, p(260)}, d, t, s.font.get(), NoticeKind::Success,
                          L"Dispositivo de ejemplo");
    paint_capacity(dc, {p(12), p(264), p(12) + half, p(305)}, d, t, s.font.get(), L"Capacidad", L"80 %", 80,
                   0, 100, 70, 90);
    paint_info_card(dc, {p(12), p(307), p(12) + half, p(365)}, d, t, s.font.get(), s.value_font.get(),
                    L"Temperatura", L"45 °C", nullptr);
    const ChartBar bars[] = {{L"CPU", 25}, {L"GPU", 65}, {L"RAM", 45}, {L"SSD", 80}};
    bar_chart(dc, {x, p(240), r.right - p(12), p(330)}, d, t, s.font.get(), bars, 4, 0, 100);
    const int samples[] = {5, 30, 20, 35, 90, 45, 60, 35, 80, 45, 65};
    ChartSeriesView series{samples, nullptr, 11, t.accent};
    sparkline(dc, {x, p(337), r.right - p(12), p(365)}, d, series, 0, 100);
    PredatorActiveCardData card;
    card.profile = segmented_selection(GetDlgItem(h, segment_id)) + 1;
    card.source = CardPowerSource::AC;
    card.battery_percent = 80;
    card.pl1 = L"—";
    card.pl2 = L"—";
    card.gpu_reference = L"—";
    auto card_theme = s.dark || t.selected_text != CLR_INVALID ? t : predator_active_card_light_theme();
    paint_predator_active_card(dc, {p(12), p(370), p(12) + std::min(width, p(586)), p(466)}, d, card_theme,
                               s.font.get(), s.value_font.get(), s.battery_font.get(), card);
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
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
        const wchar_t *options[] = {L"Automático", L"Manual", L"Máximo"};
        const ToolbarItem tools[] = {
            {theme_action, L"Tema", L"Cambiar tema"},
            {},
            {copy_action, L"Copiar", L"Copiar registros seleccionados", save_icon},
            {follow_action, L"Seguir", L"Alternar seguimiento"},
            {clear_filter_action, L"Quitar filtro", L"Mostrar todos los registros", search_icon},
            {style_action, L"Estilo", L"Moderno / compacto / alternado"}};
        if (!create_range_slider(h, range_id, {0, 100, 20, 80, 1}) ||
            !create_segmented(h, segment_id, options, 3) ||
            !create_split_button(h, split_id, L"Guardar", save_action, save_menu, 2) ||
            !create_toolbar(h, toolbar_id, tools, 6) || !create_input(h, edit_id, L"120") ||
            !create_log_view(h, log_id, s->log_count, log_read, s) || !create_search_input(h, search_id, L""))
            return -1;
        set_input_validation(GetDlgItem(h, edit_id), InputValidation::Error);
        fonts(h, *s);
        layout(h);
        return 0;
    }
    case WM_COMMAND: {
        unsigned id = LOWORD(w), code = HIWORD(w);
        auto log = GetDlgItem(h, log_id);
        if (id == range_id && code == GDI_ENGINE_RANGE_CHANGED) {
            RECT r{};
            GetClientRect(h, &r);
            auto d = dpi(h);
            int width = std::max(1, static_cast<int>(r.right) - scale(24, d)),
                half = std::max(1, (width - scale(12, d)) / 2);
            RECT label{scale(12, d), scale(56, d), scale(12, d) + half, scale(80, d)};
            InvalidateRect(h, &label, FALSE);
        } else if (id == segment_id && code == GDI_ENGINE_SEGMENT_CHANGED) {
            swprintf_s(s->message, 100, L"Modo seleccionado: %d",
                       segmented_selection(GetDlgItem(h, segment_id)) + 1);
            s->notice = true;
            InvalidateRect(h, nullptr, FALSE);
        } else if (id == edit_id && code == EN_CHANGE) {
            int value = 0;
            auto e = GetDlgItem(h, edit_id);
            set_input_validation(e, read_numeric_input(e, 0, 100, value) ? InputValidation::Valid
                                                                         : InputValidation::Error);
            InvalidateRect(h, nullptr, FALSE);
        } else if (id == search_id && code == EN_CHANGE) {
            wchar_t query[128]{};
            GetWindowTextW(GetDlgItem(h, search_id), query, 128);
            log_view_filter(log, log_all_severities, query);
        } else if (code == BN_CLICKED) {
            if (id == theme_action) {
                s->dark = !s->dark;
                set_window_theme(h, s->dark);
            } else if (id == copy_action) {
                wcscpy_s(s->message, 100,
                         log_view_copy(log) ? L"Registros copiados" : L"Selecciona registros para copiar");
                s->notice = true;
            } else if (id == follow_action) {
                s->follow = !s->follow;
                log_view_follow_tail(log, s->follow);
                wcscpy_s(s->message, 100, s->follow ? L"Seguimiento activo" : L"Seguimiento desactivado");
                s->notice = true;
            } else if (id == style_action) {
                s->log_style = (s->log_style + 1) % 3;
                GridStyle style;
                style.row_height = s->log_style == 1 ? 22 : 28;
                style.alternate = s->log_style == 2;
                style.horizontal_lines = s->log_style != 2;
                grid_set_style(log, style);
            } else if (id == clear_filter_action)
                SetWindowTextW(GetDlgItem(h, search_id), L"");
            else if (id == save_action || id == save_as_action) {
                wcscpy_s(s->message, 100, L"Acción de ejemplo; no se escribió ningún archivo");
                s->notice = true;
            }
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP:
        if (s->notice) {
            auto close = notice_close_bounds(notice_rect(h), dpi(h));
            POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            if (PtInRect(&close, p)) {
                s->notice = false;
                auto r = notice_rect(h);
                InvalidateRect(h, &r, FALSE);
            }
        }
        return 0;
    case WM_SIZE:
        layout(h);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
    case WM_DPICHANGED: {
        auto r = reinterpret_cast<RECT *>(l);
        if (m == WM_DPICHANGED && r)
            SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        fonts(h, *s);
        layout(h);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto mm = reinterpret_cast<MINMAXINFO *>(l);
        mm->ptMinTrackSize.x = scale(650, dpi(h));
        mm->ptMinTrackSize.y = scale(720, dpi(h));
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { paint(h, dc, *s); });
        return 0;
    }
    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}

studio::PagePtr studio::extras(HWND parent) {
    return make_page<State>(parent, L"GDIEngine.ExtraCatalog", proc, L"Demostración");
}
