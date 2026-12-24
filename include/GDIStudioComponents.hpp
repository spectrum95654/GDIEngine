#pragma once
// Designer/export adapter. Link the full GDIEngine module set when using it.
// Paint-only widgets own sample data; application code can replace these examples
// with its own callbacks and data without changing the engine painters.
#include "GDIStudioModel.hpp"
#include "GDIComposite.hpp"
#include "GDIControls.hpp"
#include "GDIInput.hpp"
#include "GDIAction.hpp"
#include "GDIRoundedCheckbox.hpp"
#include "GDIStudioContainers.hpp"
#include "GDICalendar.hpp"
#include "GDIWidgets.hpp"
#include "GDIChart.hpp"
#include "GDIColorPalette.hpp"
#include "GDIGrid.hpp"
#include "GDICurve.hpp"
#include "GDILoading.hpp"
#include "GDIList.hpp"
#include "GDIRotary.hpp"
#include "GDIDateTime.hpp"
#include <new>
#include <cwchar>

namespace gdi_engine {
namespace design_components {
struct State {
    int kind, value;
    std::wstring text;
    HFONT font{};
    PasswordField password{};
    HWND toggle{}, panel{}, grid{};
    bool expanded = true;
    std::array<bool, 3> checks{true, false, true};
};

inline void sample_grid(void *, int row, int col, wchar_t *buffer, int capacity) noexcept {
    if (capacity > 0)
        swprintf_s(buffer, capacity, L"%d", (row + 1) * (col + 1) * 10);
}

inline void tree_text(void *p, int row, int col, wchar_t *buffer, int capacity) noexcept {
    if (capacity < 1)
        return;
    auto s = static_cast<State *>(p);
    const wchar_t *text = row == 0 ? s->text.c_str() : row == 1 ? L"CPU" : L"GPU";
    if (col != 0)
        text = row == 0 ? L"Sistema" : L"Activo";
    wcsncpy_s(buffer, capacity, text, _TRUNCATE);
}

inline GridTreeNode tree_info(void *p, int row) noexcept {
    auto s = static_cast<State *>(p);
    return {row == 0 ? 0 : 1, row == 0, row == 0 && s->expanded,
            row >= 0 && row < 3 ? int(s->checks[row]) : -1};
}

inline bool tree_check(void *p, int row, bool checked) noexcept {
    if (row < 0 || row >= 3)
        return false;
    static_cast<State *>(p)->checks[row] = checked;
    return true;
}

inline void tree_folder(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    draw_ui_glyph(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, r.right - r.left, Glyph::Folder, ink,
                  paper);
}

inline void tree_cpu(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    draw_ui_glyph(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, r.right - r.left, Glyph::System, ink,
                  paper);
}

inline void tree_gpu(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    draw_ui_glyph(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, r.right - r.left, Glyph::Graphics, ink,
                  paper);
}

inline GridCellVisual tree_visual(void *, int row, int col) noexcept {
    GridCellVisual v;
    if (col == 0)
        v.painter = row == 0 ? tree_folder : row == 1 ? tree_cpu : tree_gpu;
    return v;
}

inline int tree_toggle(void *p, int row) noexcept {
    auto s = static_cast<State *>(p);
    if (row != 0)
        return -1;
    s->expanded = !s->expanded;
    return s->expanded ? 3 : 1;
}

inline void prop_text(void *p, int row, int col, wchar_t *buffer, int capacity) noexcept {
    if (capacity < 1)
        return;
    auto s = static_cast<State *>(p);
    if (!col) {
        wcsncpy_s(buffer, capacity, row == 0 ? L"Texto" : L"Valor", _TRUNCATE);
        return;
    }
    if (!row)
        wcsncpy_s(buffer, capacity, s->text.c_str(), _TRUNCATE);
    else
        swprintf_s(buffer, capacity, L"%d", s->value);
}

inline bool prop_edit(void *p, int row, int col, const wchar_t *text) noexcept {
    if (col != 1 || !text)
        return false;
    auto s = static_cast<State *>(p);
    try {
        if (!row) {
            if (wcslen(text) > 512)
                return false;
            s->text = text;
            return true;
        }
        wchar_t *end = nullptr;
        long v = wcstol(text, &end, 10);
        if (end == text || *end || v < 0 || v > 100)
            return false;
        s->value = int(v);
        return true;
    } catch (...) {
        return false;
    }
}

inline void paint(HDC dc, RECT b, unsigned dpi, const Theme &t, HFONT f, const State &s) noexcept {
    const auto text = s.text.c_str();
    int samples[] = {18, 32, 25, 64, s.value, 42, 78, 55};
    double values[] = {18, 32, 25, 64, double(s.value), 42, 78, 55};
    ChartSeriesView series{samples, nullptr, 8, t.accent};
    ChartSlice slices[] = {{double(s.value), t.accent}, {100. - s.value, t.border}};
    double rad[] = {.35, .8, s.value / 100., .65, .5, .9};
    COLORREF colors[] = {t.accent, t.muted};
    ChartBar bars[] = {{L"A", 18, t.accent}, {L"B", s.value, t.accent}, {L"C", 78, t.muted}};
    wchar_t number[16]{};
    swprintf_s(number, 16, L"%d", s.value);
    switch (s.kind) {
    case 28:
        area_chart(dc, b, dpi, t, series, 0, 100);
        break;
    case 29:
    case 30:
        circular_chart(dc, b, dpi, t, slices, 2, s.kind == 29);
        break;
    case 31:
    case 32:
        gauge_chart(dc, b, dpi, t, f, s.value, 0, 100, t.accent, s.kind == 32);
        break;
    case 33:
        radar_chart(dc, b, dpi, t, rad, 6);
        break;
    case 34:
        heatmap_chart(dc, b, dpi, t, values, 2, 4, 0, 100, t.border, t.accent);
        break;
    case 35:
        stacked_chart(dc, b, dpi, t, values, 4, 2, colors, 160);
        break;
    case 36:
        histogram_chart(dc, b, dpi, t, values, 8, 100);
        break;
    case 37:
        sparkline(dc, b, dpi, series, 0, 100);
        break;
    case 38:
    case 39:
        bar_chart(dc, b, dpi, t, f, bars, 3, 0, 100, s.kind == 39);
        break;
    case 40:
        series_chart(dc, b, dpi, t, &series, 1, 0, 100);
        break;
    case 41:
        paint_loading_indicator(dc, b, dpi, t.accent, t.background, t.border, {}, unsigned(s.value) * 10);
        break;
    case 42:
        paint_status_badge(dc, b, dpi, t, f, NoticeKind::Success, text, Glyph::Success);
        break;
    case 43: {
        CapacitySegment caps[] = {{double(s.value), t.accent}, {100. - s.value, t.border}};
        paint_segmented_capacity(dc, b, dpi, t, caps, 2, 100);
        break;
    }
    case 44:
        paint_empty_state(dc, b, dpi, t, f, Glyph::Folder, text, L"Sin datos");
        break;
    case 45: {
        BreadcrumbItem items[] = {{L"Inicio"}, {L"Sistema"}, {text}};
        paint_breadcrumb(dc, b, dpi, t, f, items, 3);
        break;
    }
    case 46: {
        TimelineItem items[] = {{L"18:40", text}, {L"18:35", L"Cambio aplicado"}};
        paint_timeline(dc, b, dpi, t, f, items, 2);
        break;
    }
    case 47: {
        NotificationItem items[] = {{text, L"Cambios aplicados", NoticeKind::Success},
                                    {L"Información", L"Datos de ejemplo", NoticeKind::Info}};
        paint_notification_center(dc, b, dpi, t, f, items, 2);
        break;
    }
    case 48:
        paint_comparison_bar(dc, b, dpi, t, f, L"Antes", 75, text, s.value, 100);
        break;
    case 49:
        paint_info_card(dc, b, dpi, t, f, f, text, number, L"Ejemplo");
        break;
    case 50: {
        CardData card{};
        card.title = text;
        card.value = number;
        card.description = L"Ejemplo";
        paint_card(dc, b, dpi, t, f, f, card);
        break;
    }
    case 51: {
        TechnicalRow rows[] = {{text, number}, {L"Estado", L"Activo"}};
        paint_technical_panel(dc, b, dpi, t, f, rows, 2);
        break;
    }
    case 52:
        paint_state_indicator(dc, b, dpi, t, f, NoticeKind::Success, text);
        break;
    case 53:
        paint_notice(dc, b, dpi, t, f, NoticeKind::Info, text, L"Información", false);
        break;
    case 54: {
        ListRowView row{};
        row.title = text;
        row.subtitle = L"Ejemplo";
        row.checked = s.value >= 50;
        paint_list_row(dc, b, dpi, f, t, row);
        break;
    }
    case 59: {
        TechnicalPoint points[] = {{10, 15}, {25, 50}, {45, 33}, {60, double(s.value)}, {75, 82}, {90, 72}},
                       other[] = {{10, 2}, {30, 4}, {60, 3}, {90, 8}};
        if (b.right - b.left < scale(160, dpi)) {
            scatter_chart(dc, b, dpi, t, points, 6, {0, 100}, {0, 100});
            break;
        }
        const ScientificAxis axes[] = {{{0, 100}, L"°C", t.accent}, {{0, 10}, L"V", t.muted}};
        const ScientificSeries data[] = {{points, 6, 0, t.accent, true}, {other, 4, 1, t.muted, false}};
        const ScientificArrow arrow{{{25, 15}, {45, 35}}, 0, t.accent};
        const ScientificBand band{40, 60, 0, t.accent};
        scientific_chart(dc, b, dpi, t, f, {{0, 100}, L"Tiempo"}, axes, 2, data, 2, &arrow, 1, &band, 1);
        break;
    }
    case 60: {
        TechnicalPoint points[] = {{0, 35},
                                   {technical_pi / 3, 80},
                                   {technical_pi * 2 / 3, 55},
                                   {technical_pi, double(s.value)},
                                   {technical_pi * 4 / 3, 40},
                                   {technical_pi * 5 / 3, 70},
                                   {2 * technical_pi, 35}};
        polar_chart(dc, b, dpi, t, points, 7, {0, 100});
        break;
    }
    case 55:
        draw_list_glyph(dc, static_cast<ListGlyph>(s.value * (static_cast<int>(ListGlyph::Count) - 1) / 100),
                        b, t.accent, t.background);
        break;
    }
}

inline LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto *s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        try {
            s = new State(*static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams));
        } catch (...) {
            return FALSE;
        }
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE:
        if (s->kind == 56) {
            const GridColumn cols[] = {{L"Nodo", 170}, {L"Estado", 80}};
            s->grid = create_grid(h, 1, cols, 2, 3, tree_text, s);
            if (!s->grid || !grid_set_tree(s->grid, tree_info, tree_toggle) ||
                !grid_set_tree_check(s->grid, tree_check) || !grid_set_visual(s->grid, tree_visual))
                return -1;
        } else if (s->kind == 57) {
            s->grid = create_property_grid(h, 1, 2, prop_text, prop_edit, s);
            if (!s->grid)
                return -1;
        } else if (s->kind == 14) {
            s->password = create_password_field(h, 1, 2, s->text.c_str());
            if (!s->password.edit || !s->password.button)
                return -1;
        } else if (s->kind == 20) {
            s->toggle = create_expandable(h, 1, s->text.c_str(), s->value >= 50);
            s->panel =
                CreateWindowW(L"STATIC", L"Contenido", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, 0, 0, 1, 1, h,
                              reinterpret_cast<HMENU>(INT_PTR(2)), GetModuleHandleW(nullptr), nullptr);
            if (!s->toggle || !s->panel)
                return -1;
            sync_expandable(s->toggle, s->panel);
        }
        return 0;
    case WM_SIZE: {
        RECT b{};
        GetClientRect(h, &b);
        if (s->grid)
            place(s->grid, 0, 0, b.right, b.bottom);
        else if (s->kind == 14)
            place_password_field(s->password, b);
        else if (s->kind == 20)
            layout_expandable(s->toggle, s->panel, b, window_dpi(h), 30,
                              std::max(16, MulDiv(b.bottom, 96, window_dpi(h)) - 34));
        return 0;
    }
    case WM_COMMAND:
        if (s->kind == 14 && LOWORD(w) == 2 && HIWORD(w) == BN_CLICKED)
            toggle_password_field(s->password);
        if (s->kind == 20 && LOWORD(w) == 1 && HIWORD(w) == BN_CLICKED) {
            sync_expandable(s->toggle, s->panel);
            SendMessageW(h, WM_SIZE, 0, 0);
        }
        return 0;
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        for (auto child : {s->password.edit, s->password.button, s->toggle, s->panel, s->grid})
            if (child)
                SendMessageW(child, m, w, l);
        if (l)
            InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT b{};
            GetClientRect(h, &b);
            auto t = theme_for_window(h);
            fill(dc, b, t.background);
            GdiOwner<HFONT> fallback(s->font ? nullptr : create_font(window_dpi(h)));
            paint(dc, b, window_dpi(h), t, s->font ? s->font : fallback.get(), *s);
        });
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        auto dc = reinterpret_cast<HDC>(w);
        auto t = theme_for_window(h);
        SetTextColor(dc, t.text);
        SetBkColor(dc, t.background);
        SetDCBrushColor(dc, t.background);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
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

inline HWND painted(HWND parent, int id, int kind, const wchar_t *text, int value) noexcept {
    try {
        State state{kind, value, text ? text : L""};
        WNDCLASSW wc{};
        wc.lpfnWndProc = proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"GDI.Design.Component";
        if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return nullptr;
        return CreateWindowExW(WS_EX_CONTROLPARENT, wc.lpszClassName, text,
                               WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_TABSTOP, 0, 0, 1, 1, parent,
                               reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, &state);
    } catch (...) {
        return nullptr;
    }
}
}

inline HWND create_design_component(HWND parent, int id, int kind, const wchar_t *text, int value) noexcept {
    value = std::clamp(value, 0, 100);
    if (!text)
        text = L"";
    const wchar_t *labels[] = {text, L"B", L"C"};
    switch (kind) {
    case 0:
        return create_action_button(parent, id, text);
    case 1:
        return create_toggle(parent, id, text, value >= 50);
    case 2:
        return create_slider(parent, id, 0, 100, value);
    case 3:
        return create_input(parent, id, text);
    case 4:
        return create_progress(parent, id, 0, 100, value);
    case 5:
        return CreateWindowW(L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_NOTIFY | SS_CENTERIMAGE, 0, 0, 1, 1,
                             parent, reinterpret_cast<HMENU>(INT_PTR(id)), GetModuleHandleW(nullptr),
                             nullptr);
    case 6:
        return create_segmented(parent, id, labels, 3, 0);
    case 7:
        return create_radio(parent, id, text, true, value >= 50);
    case 8:
        return create_dropdown(parent, id, labels, 3, 0);
    case 9:
        return create_range_slider(parent, id, {0, 100, value, 100, 1});
    case 10:
        return create_navigation(parent, id, labels, 3, 0);
    case 11:
        return create_multi_dropdown(parent, id, labels, 3);
    case 12:
        return create_shortcut_input(parent, id);
    case 13:
        return create_search_input(parent, id, text);
    case 14:
    case 20:
        return design_components::painted(parent, id, kind, text, value);
    case 15: {
        auto h = create_tag_input(parent, id);
        if (h && text && *text)
            tag_input_add(h, text);
        return h;
    }
    case 16:
        return create_tabs(parent, id, labels, 3);
    case 17: {
        static const PopupItem items[] = {{2, L"Opción A"}, {3, L"Opción B"}};
        return create_split_button(parent, id, text, 1, items, 2);
    }
    case 18: {
        const ToolbarItem items[] = {{1, text, nullptr, nullptr, true}, {2, L"B", nullptr, nullptr, true}};
        return create_toolbar(parent, id, items, 2);
    }
    case 19: {
        wchar_t number[16]{};
        swprintf_s(number, 16, L"%d", value);
        return create_input(parent, id, number, true);
    }
    case 21:
    case 22:
    case 23:
    case 24: {
        ProgressOptions options{};
        options.shape = kind == 21   ? ProgressShape::Ring
                        : kind == 22 ? ProgressShape::Semicircle
                        : kind == 23 ? ProgressShape::Vertical
                                     : ProgressShape::Bar;
        options.segments = kind == 24 ? 8 : 1;
        options.percentage = true;
        return create_progress(parent, id, 0, 100, value, options);
    }
    case 25: {
        const COLORREF colors[] = {RGB(0, 120, 215), RGB(36, 138, 78), RGB(178, 118, 20), RGB(205, 55, 62),
                                   RGB(100, 108, 118)};
        return create_color_palette(parent, id, colors, 5);
    }
    case 26: {
        const GridColumn columns[] = {{text, 90}, {L"Valor", 70}};
        return create_grid(parent, id, columns, 2, 4, design_components::sample_grid, nullptr);
    }
    case 58:
        return create_rotary(parent, id, value);
    case 61:
        return create_date_picker(parent, id, {2026, 12, std::clamp(value, 1, 31)});
    case 62:
        return create_time_picker(parent, id, {value % 24, value % 60});
    case 63: {
        auto h =
            CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 0, 1, 1,
                          parent, reinterpret_cast<HMENU>(INT_PTR(id)), GetModuleHandleW(nullptr), nullptr);
        if (h && !rounded_checkbox::attach(h)) {
            DestroyWindow(h);
            return nullptr;
        }
        if (h)
            SendMessageW(h, BM_SETCHECK, value >= 50 ? BST_CHECKED : BST_UNCHECKED, 0);
        return h;
    }
    case 64:
    case 65:
    case 66:
    case 67: {
        auto type = static_cast<StudioContainer>(kind - 64);
        auto h = create_studio_container(parent, id, type, text);
        if (!h)
            return nullptr;
        for (int i = 0; i < 2; ++i) {
            auto panel = studio_container_content(h, i);
            if (!panel)
                continue;
            int rows = kind == 66 ? 9 : 1;
            for (int row = 0; row < rows; ++row) {
                auto label = CreateWindowW(L"STATIC",
                                           kind == 66 ? L"Contenido desplazable"
                                           : i        ? L"Panel B"
                                                      : L"Panel A",
                                           WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, 0, 0, 1, 1, panel,
                                           reinterpret_cast<HMENU>(INT_PTR(20 + row)),
                                           GetModuleHandleW(nullptr), nullptr);
                if (!label) {
                    DestroyWindow(h);
                    return nullptr;
                }
                auto d = window_dpi(h);
                place(label, scale(5, d), scale(4 + row * 26, d), scale(142, d), scale(24, d));
            }
        }
        return h;
    }
    case 68:
        return create_calendar(parent, id, {2026, 12, std::clamp(value, 1, 31)});
    case 69:
        return create_date_range(parent, id, {2026, 12, 1}, {2026, 12, std::clamp(value, 1, 31)});
    case 27:
        return create_curve_editor(parent, id, ThermalCurve{}, ThermalCurve{});
    default:
        return kind >= 28 && kind < design_kind_count
                   ? design_components::painted(parent, id, kind, text, value)
                   : nullptr;
    }
}

// Live sample values only. Never reconstruct controls during slider movement.
inline bool set_design_demo_value(HWND h, int kind, int value) noexcept {
    if (!h || kind < 0 || kind >= design_kind_count)
        return false;
    value = std::clamp(value, 0, 100);
    if (kind == 2) {
        set_slider(h, value);
        return true;
    }
    if (kind == 1) {
        set_toggle(h, value >= 50);
        return true;
    }
    if (kind == 4 || (kind >= 21 && kind <= 24)) {
        SendMessageW(h, PBM_SETPOS, value, 0);
        return true;
    }
    if (kind == 58)
        return set_rotary(h, value);
    if ((kind >= 28 && kind <= 55) || kind == 59 || kind == 60) {
        wchar_t cls[64]{};
        if (!GetClassNameW(h, cls, 64) || wcscmp(cls, L"GDI.Design.Component") != 0)
            return false;
        auto s = reinterpret_cast<design_components::State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (!s || s->kind != kind)
            return false;
        if (s->value != value) {
            s->value = value;
            InvalidateRect(h, nullptr, FALSE);
        }
        return true;
    }
    return false;
}

}
