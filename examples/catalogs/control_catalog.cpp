#include "GDIAction.hpp"
#include "GDINativeHost.hpp"
#include "../studio/studio.hpp"
// Development-only interactive gallery. No hardware or background services.
#include "GDIWidgets.hpp"
#include "GDIGrid.hpp"
#include "GDIInput.hpp"
#include "GDIControls.hpp"
#include "GDIPopup.hpp"
#include <windowsx.h>
#include <cwchar>
using namespace gdi_engine;

namespace {
enum {
    theme_id = 1,
    edit_id = 2,
    spin_id = 3,
    radio_a = 4,
    radio_b = 5,
    progress_id = 6,
    tabs_id = 7,
    table_id = 8,
    multi_id = 9,
    expand_id = 10,
    menu_id = 11,
    combo_id = 12,
    toggle_id = 13,
    slider_id = 14,
    grid_id = 15,
    multi_dropdown_id = 16,
    ring_id = 17,
    loading_id = 18,
    loading_mode_id = 19,
    painted_label_id = 20
};

struct State {
    bool dark = false;
    bool ascending = true;
    bool grid_ascending = true;
    int progress_mode = 0;
    GdiOwner<HFONT> font;
    Theme theme = window_theme(false);
    ToggleStyle toggle_style{&theme, nullptr};
};

unsigned dpi(HWND h) {
    auto d = GetDpiForWindow(h);
    return d ? d : 96;
}

HWND item(HWND h, int id) {
    return GetDlgItem(h, id);
}

void icon(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    const int n = std::min<int>(r.right - r.left, r.bottom - r.top);
    detail::cached_geometry(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, n,
                            {detail::IconFamily::UiDetail, 2}, ink, paper, [](GlyphCanvas &c) {
                                c.circle(10, 10, 6);
                                c.line(14, 14, 20, 20);
                            });
}

void layout(HWND h) {
    auto d = dpi(h);
    auto p = [d](int n) { return scale(n, d); };
    RECT r{};
    GetClientRect(h, &r);
    const int width = std::max(1, static_cast<int>(r.right) - p(24)), half = std::max(1, (width - p(12)) / 2),
              right = p(24) + half;
    auto at = [&](int id, int x, int y, int w, int ht) { place(item(h, id), x, p(y), w, p(ht)); };
    at(theme_id, p(12), 12, half, 30);
    at(menu_id, right, 12, half, 30);
    place_numeric_stepper(item(h, edit_id), {p(12), p(54), p(12) + half, p(86)});
    at(combo_id, right, 54, half, 32);
    at(radio_a, p(12), 96, half, 30);
    at(radio_b, right, 96, half, 30);
    at(toggle_id, p(12), 132, half, 30);
    at(slider_id, right, 132, half, 30);
    at(progress_id, p(12), 170, width, 20);
    at(tabs_id, p(12), 194, width, 40);
    at(table_id, p(12), 246, half, 130);
    at(grid_id, right, 246, half, 130);
    at(expand_id, p(12), 386, width, 30);
    at(multi_dropdown_id, p(12), 426, width, 32);
    at(multi_id, p(12), 466, width, 60);
    at(ring_id, p(12), 538, p(70), 70);
    at(loading_id, p(94), 542, std::max(1, width - p(82)), 20);
    at(loading_mode_id, p(94), 570, std::max(1, width - p(82)), 30);
    at(painted_label_id, p(12), 610, width, 26);
}

BOOL CALLBACK font_child(HWND h, LPARAM l) {
    SendMessageW(h, WM_SETFONT, static_cast<WPARAM>(l), FALSE);
    return TRUE;
}

void fonts(HWND h, State &s) {
    GdiOwner<HFONT> f(create_font(dpi(h), standard_visual_metrics.text_size, default_font_face));
    if (!f)
        return;
    EnumChildWindows(h, font_child, reinterpret_cast<LPARAM>(f.get()));
    s.font = std::move(f);
}

HWND button(HWND h, int id, const wchar_t *label) {
    return create_action_button(h, id, label);
}

void small_text(void *ctx, int row, int col, wchar_t *buffer, int capacity) noexcept {
    auto s = static_cast<State *>(ctx);
    int i = s->ascending ? row : 1 - row;
    const wchar_t *labels[] = {L"1. Progreso", L"2. Decimal"};
    const wchar_t *statuses[] = {L"GDI + Win32", L"GDI + EDIT"};
    swprintf_s(buffer, capacity, L"%ls", col ? statuses[i] : labels[i]);
}

void multi_text(void *, int row, int, wchar_t *buffer, int capacity) noexcept {
    swprintf_s(buffer, capacity, L"Opción %lc", static_cast<wchar_t>(L'A' + row));
}

void grid_text(void *ctx, int row, int col, wchar_t *buffer, int capacity) noexcept {
    auto s = static_cast<State *>(ctx);
    int key = s->grid_ascending ? row + 1 : 100000 - row;
    if (col == 0)
        swprintf_s(buffer, capacity, L"Registro %d", key);
    else
        swprintf_s(buffer, capacity, L"%d", key % 100);
}

void actions(HWND h, POINT *point = nullptr) {
    const PopupItem children[] = {{11, L"Primera opción"}, {12, L"Segunda opción"}};
    const PopupItem menu[] = {
        {0, L"Submenú", true, false, nullptr, children, 2}, {0, nullptr}, {13, L"Acción disponible"}};
    auto result =
        point ? popup_context_cascade(h, *point, menu, 3) : popup_cascade(item(h, menu_id), menu, 3);
    if (result) {
        wchar_t text[32]{};
        swprintf_s(text, 32, L"Acción %u", result);
        SetWindowTextW(item(h, menu_id), text);
    }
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
        s->theme = effective_window_theme(s->dark);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    switch (m) {
    case WM_CREATE: {
        s->dark = inherited_dark(h).value_or(false);
        s->theme = effective_window_theme(s->dark);
        if (!set_window_theme(h, inherited_dark(h).value_or(false)))
            return -1;
        const wchar_t *tabs[] = {L"General", L"Avanzado", L"Pruebas"};
        const wchar_t *combos[] = {L"Equilibrado", L"Silencioso", L"Rendimiento"};
        const GridColumn cols[] = {{L"Control", 110}, {L"Estado", 120}}, multi_cols[] = {{L"Opciones", 230}};
        const GridColumn grid_cols[] = {{L"100 000 filas", 130}, {L"Valor", 70}};
        auto edit = create_input(h, edit_id, L"25.50", false);
        if (!button(h, theme_id, L"Tema claro / oscuro") || !button(h, menu_id, L"Menú de acciones") ||
            !edit || !attach_decimal_stepper(edit, spin_id, 2, -10000, 10000, 25) ||
            !set_input_icon(edit, icon) || !create_radio(h, radio_a, L"Opción A", true, true) ||
            !create_radio(h, radio_b, L"Opción B") ||
            !create_progress(h, progress_id, 0, 100, 25,
                             {ProgressShape::Bar, ProgressMode::Determinate, ProgressStatus::Normal, true}) ||
            !create_progress(
                h, ring_id, 0, 100, 25,
                {ProgressShape::Ring, ProgressMode::Determinate, ProgressStatus::Normal, true}) ||
            !create_progress(h, loading_id, 0, 100, 50) ||
            !button(h, loading_mode_id, L"Estado de carga: normal") || !create_tabs(h, tabs_id, tabs, 3) ||
            !create_grid(h, table_id, cols, 2, 2, small_text, s) ||
            !create_grid(h, grid_id, grid_cols, 2, 100000, grid_text, s) ||
            !create_grid(h, multi_id, multi_cols, 1, 3, multi_text, nullptr) ||
            !create_multi_dropdown(h, multi_dropdown_id, combos, 3) ||
            !create_expandable(h, expand_id, L"Mostrar / ocultar opciones", true) ||
            !create_dropdown(h, combo_id, combos, 3, 0) ||
            !create_toggle(h, toggle_id, L"Habilitado", true) || !create_slider(h, slider_id, 0, 100, 25))
            return -1;
        auto label = create_native_control(0, NativeHostKind::Label, L"Etiqueta con icono GDIEngine",
                                           WS_CHILD | WS_VISIBLE, 0, 0, 1, 1, h,
                                           reinterpret_cast<HMENU>(static_cast<INT_PTR>(painted_label_id)),
                                           GetModuleHandleW(nullptr), nullptr, s->theme);
        if (!label || !attach_painted_label(label, {true, host_glyph_icon<Glyph::Activity>}))
            return -1;
        // End the native radio group before other controls in dialog traversal.
        auto progress = item(h, progress_id);
        SetWindowLongPtrW(progress, GWL_STYLE, GetWindowLongPtrW(progress, GWL_STYLE) | WS_GROUP);
        grid_set_multiple(item(h, multi_id), true);
        grid_set_sort(item(h, table_id), 0, true);
        grid_set_multiple(item(h, grid_id), true);
        multi_dropdown_set(item(h, multi_dropdown_id), 0, true);
        style_toggle(item(h, toggle_id), s->toggle_style);
        set_gdi_engine_tooltip(edit, L"Valor de -100 a 100, paso de 0.25");
        set_gdi_engine_tooltip(item(h, menu_id), L"Submenú y acciones");
        fonts(h, *s);
        layout(h);
        return 0;
    }
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED) {
            if (LOWORD(w) == theme_id) {
                s->dark = !s->dark;
                s->theme = effective_window_theme(s->dark);
                InvalidateRect(item(h, toggle_id), nullptr, FALSE);
                InvalidateRect(item(h, slider_id), nullptr, FALSE);
                set_window_theme(h, s->dark);
                InvalidateRect(h, nullptr, FALSE);
            } else if (LOWORD(w) == loading_mode_id) {
                s->progress_mode = (s->progress_mode + 1) % 5;
                ProgressOptions o{};
                const wchar_t *labels[] = {L"Estado de carga: normal", L"Estado de carga: indeterminado",
                                           L"Estado de carga: pausa", L"Estado de carga: éxito",
                                           L"Estado de carga: error"};
                o.mode = s->progress_mode == 1 || s->progress_mode == 2 ? ProgressMode::Indeterminate
                                                                        : ProgressMode::Determinate;
                o.status = s->progress_mode == 2   ? ProgressStatus::Paused
                           : s->progress_mode == 3 ? ProgressStatus::Success
                           : s->progress_mode == 4 ? ProgressStatus::Error
                                                   : ProgressStatus::Normal;
                o.percentage = true;
                set_progress_options(item(h, loading_id), o);
                SendMessageW(item(h, loading_id), PBM_SETPOS, s->progress_mode == 3 ? 100 : 50, 0);
                o.shape = ProgressShape::Ring;
                set_progress_options(item(h, ring_id), o);
                SendMessageW(item(h, ring_id), PBM_SETPOS,
                             s->progress_mode == 3 ? 100 : slider_value(item(h, slider_id)), 0);
                SetWindowTextW(item(h, loading_mode_id), labels[s->progress_mode]);
            } else if (LOWORD(w) == menu_id)
                actions(h);
            else if (LOWORD(w) == expand_id)
                sync_expandable(item(h, expand_id), item(h, multi_id));
        }
        return 0;
    case WM_HSCROLL:
        if (reinterpret_cast<HWND>(l) == item(h, slider_id)) {
            const int value = slider_value(item(h, slider_id));
            SendMessageW(item(h, progress_id), PBM_SETPOS, value, 0);
            if (s->progress_mode != 3)
                SendMessageW(item(h, ring_id), PBM_SETPOS, value, 0);
        }
        return 0;
    case WM_NOTIFY:
        if (l) {
            auto n = reinterpret_cast<NMHDR *>(l);
            if (n->idFrom == grid_id && n->code == GDI_ENGINE_GRID_SORT) {
                auto g = reinterpret_cast<GridNotification *>(l);
                if (g->column == 0) {
                    s->grid_ascending = g->ascending;
                    grid_set_sort(item(h, grid_id), g->column, g->ascending);
                }
                return 0;
            }
            if (n->hwndFrom == item(h, slider_id) && n->code == NM_CUSTOMDRAW)
                return paint_slider(*reinterpret_cast<NMCUSTOMDRAW *>(l), s->theme);
            if (n->idFrom == table_id && n->code == GDI_ENGINE_GRID_SORT) {
                auto g = reinterpret_cast<GridNotification *>(l);
                if (g->column == 0) {
                    s->ascending = g->ascending;
                    grid_set_sort(item(h, table_id), 0, s->ascending);
                    InvalidateRect(item(h, table_id), nullptr, FALSE);
                }
            }
        }
        return 0;
    case WM_CONTEXTMENU: {
        POINT pt{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        if (pt.x == -1 && pt.y == -1) {
            pt = {12, 42};
            ClientToScreen(h, &pt);
        }
        actions(h, &pt);
        return 0;
    }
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
        mm->ptMinTrackSize.x = scale(440, dpi(h));
        mm->ptMinTrackSize.y = scale(675, dpi(h));
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        if (p.dc())
            fill(p.dc(), p.dirty(), effective_window_theme(s->dark).background);
        return 0;
    }
    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}

studio::PagePtr studio::controls(HWND parent) {
    return make_page<State>(parent, L"GDIEngine.ControlCatalog", proc, L"Demostración");
}
