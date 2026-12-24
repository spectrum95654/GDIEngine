#include "studio.hpp"
#include "GDIWidgets.hpp"
#include "GDIGrid.hpp"
#include "GDICurve.hpp"
#include "GDIChart.hpp"
#include "GDIPopup.hpp"
#include <string>
#include "GDIControls.hpp"
#include "GDIPredator.hpp"
#include "GDIDialog.hpp"
#include "GDIToast.hpp"
#include "GDIAction.hpp"
#include "GDIFormLayout.hpp"
#include "GDIInput.hpp"
#include <windowsx.h>
#include <cwchar>
#include <cstdlib>
using namespace gdi_engine;

namespace {
enum {
    tabs = 100,
    curve,
    matrix,
    tree,
    properties,
    expand = 106,
    panel,
    splitter,
    left_panel,
    right_panel,
    dialog,
    osd,
    frame_button,
    edit_curve = 180,
    auto_cpu,
    auto_gpu,
    channel_cpu,
    channel_gpu,
    range_button,
    view_curve,
    view_history,
    gear,
    profile_label,
    reset_form = 190,
    apply_form,
    form_first = 200,
    spin_first = 240,
    option_first = 280
};

struct State {
    GdiOwner<HFONT> font;
    ThermalCurve first, second;
    int values[4][4] = {{5, 5, 5, 5}, {100, 100, 80, 80}, {25, 25, 80, 80}, {1, 1, 0, 0}};
    bool open = true, editing = true, gpu = false, history_view = false, options = false;
    TemperatureHistory history;
    int selected = 2;
    TextToast toast;
    studio::PagePtr frame;
};

unsigned dpi(HWND h) {
    auto d = GetDpiForWindow(h);
    return d ? d : 96;
}

void clock_glyph(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    const int n = static_cast<int>(std::min(r.right - r.left, r.bottom - r.top)), cx = (r.left + r.right) / 2,
              cy = (r.top + r.bottom) / 2;
    draw_predator(dc, cx - n / 5, cy, n * 3 / 4, PredatorGlyph::ExtraClock, ink, paper);
    draw_predator(dc, cx + n / 3, cy, n / 2, PredatorGlyph::ExtraChevronDown, ink, paper);
}

void gear_glyph(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    draw_predator(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                  std::min(r.right - r.left, r.bottom - r.top), PredatorGlyph::ActionGear, ink, paper);
}

constexpr const wchar_t *range_labels[] = {L"30 segundos", L"1 min",  L"2 min",  L"5 min",
                                           L"10 min",      L"15 min", L"30 min", L"1 hora"};

ActionPresentation toolbar_style(Glyph glyph, bool selected = false) {
    ActionPresentation a;
    a.show_icon = glyph != Glyph::Count;
    a.show_text = !a.show_icon;
    a.custom_glyph = glyph;
    a.role = selected ? ActionRole::Primary : ActionRole::Secondary;
    a.selected = selected;
    a.layout.padding = 2;
    a.layout.icon_size = 18;
    return a;
}

ActionPresentation gear_style(bool selected = false) {
    auto a = toolbar_style(Glyph::System, selected);
    a.painter = gear_glyph;
    return a;
}

void history_preview(HDC dc, RECT r, unsigned dpi, HFONT font, const Theme &theme, void *context) noexcept {
    temperature_chart(dc, r, dpi, font, theme, static_cast<State *>(context)->history, 3600000);
}

void sync_toolbar(HWND h, State &s) {
    set_action_presentation(GetDlgItem(h, channel_cpu), toolbar_style(Glyph::Count, !s.gpu));
    set_action_presentation(GetDlgItem(h, channel_gpu), toolbar_style(Glyph::Count, s.gpu));
    set_action_presentation(GetDlgItem(h, view_curve), toolbar_style(Glyph::CurveEditor, !s.history_view));
    set_action_presentation(GetDlgItem(h, view_history), toolbar_style(Glyph::HistoryChart, s.history_view));
    set_action_presentation(GetDlgItem(h, gear), gear_style(s.options));
    for (int id : {channel_cpu, channel_gpu})
        ShowWindow(GetDlgItem(h, id), s.history_view ? SW_HIDE : SW_SHOWNA);
    ShowWindow(GetDlgItem(h, edit_curve), s.options && !s.history_view ? SW_SHOWNA : SW_HIDE);
    set_curve_editor_alternate(GetDlgItem(h, curve), s.history_view ? history_preview : nullptr, &s);
    InvalidateRect(h, nullptr, FALSE);
}

void update_curve(HWND h, State &s) {
    get_curve_editor(GetDlgItem(h, curve), s.first, s.second);
    set_curve_editor(GetDlgItem(h, curve), s.first, s.second, s.gpu,
                     (toggle_value(GetDlgItem(h, auto_cpu)) ? 0 : 1) |
                         (toggle_value(GetDlgItem(h, auto_gpu)) ? 0 : 2));
}

RECT graph_bounds(HWND h, const State &s) {
    auto d = dpi(h);
    return {scale(12, d), scale(s.options ? 156 : 48, d), scale(598, d), scale(434, d)};
}

void matrix_text(void *c, int row, int col, wchar_t *b, int n) noexcept {
    auto &s = *static_cast<State *>(c);
    const wchar_t *labels[] = {L"Mínimo", L"Máximo", L"EPP", L"Impulso"};
    if (!col)
        swprintf_s(b, n, L"%ls", labels[row]);
    else
        swprintf_s(b, n, L"%d", s.values[row][col - 1]);
}

bool matrix_edit(void *c, int row, int col, const wchar_t *text) noexcept {
    if (row < 0 || row >= 4 || col < 1 || col > 4 || !text || !*text)
        return false;
    wchar_t *end = nullptr;
    long v = wcstol(text, &end, 10);
    if (*end || v < 0 || v > (row == 3 ? 1 : 100))
        return false;
    static_cast<State *>(c)->values[row][col - 1] = static_cast<int>(v);
    return true;
}

bool matrix_paste(void *c, int row, int col, int rows, int cols, const wchar_t *const *values) noexcept {
    if (row < 0 || col < 1 || rows < 1 || cols < 1 || rows > 4 - row || cols > 5 - col)
        return false;
    int next[4][4]{};
    auto &state = *static_cast<State *>(c);
    for (int r = 0; r < rows; ++r)
        for (int j = 0; j < cols; ++j) {
            auto text = values[r * cols + j];
            if (!text || !*text)
                return false;
            wchar_t *end = nullptr;
            long v = wcstol(text, &end, 10);
            if (end == text || *end || v < 0 || v > (row + r == 3 ? 1 : 100))
                return false;
            next[r][j] = static_cast<int>(v);
        }
    for (int r = 0; r < rows; ++r)
        for (int j = 0; j < cols; ++j)
            state.values[row + r][col + j - 1] = next[r][j];
    return true;
}

void tree_text(void *c, int row, int, wchar_t *b, int n) noexcept {
    const wchar_t *labels[] = {L"Configuración", L"General", L"Avanzado", L"Sistema"};
    auto &s = *static_cast<State *>(c);
    swprintf_s(b, n, L"%ls", labels[s.open ? row : (row ? 3 : 0)]);
}

GridTreeNode tree_info(void *c, int row) noexcept {
    auto &s = *static_cast<State *>(c);
    return {s.open && (row == 1 || row == 2) ? 1 : 0, row == 0, row == 0 && s.open};
}

int tree_toggle(void *c, int row) noexcept {
    if (row)
        return -1;
    auto &s = *static_cast<State *>(c);
    s.open = !s.open;
    return s.open ? 4 : 2;
}

void prop_text(void *c, int row, int col, wchar_t *b, int n) noexcept {
    matrix_text(c, row, col, b, n);
}

bool prop_edit(void *c, int row, int col, const wchar_t *v) noexcept {
    return matrix_edit(c, row, col, v);
}

HWND child(HWND h, int id, const wchar_t *cls, const wchar_t *text, DWORD style) {
    return CreateWindowW(cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 1, 1, h,
                         reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr),
                         nullptr);
}

BOOL CALLBACK setfont(HWND h, LPARAM p) {
    SendMessageW(h, WM_SETFONT, static_cast<WPARAM>(p), TRUE);
    return TRUE;
}

void fonts(HWND h, State &s) {
    GdiOwner<HFONT> f(create_font(dpi(h), standard_visual_metrics.text_size, default_font_face));
    if (f) {
        EnumChildWindows(h, setfont, reinterpret_cast<LPARAM>(f.get()));
        s.font = std::move(f);
    }
}

constexpr const wchar_t *form_labels[] = {L"Estado Min [%]",  L"Estado Max [%]",  L"EPP [%]",
                                          L"Núcleos Min [%]", L"Núcleos Max [%]", L"Turbo Boost",
                                          L"Tareas cortas",   L"Tareas largas"};
constexpr int defaults[5][4] = {
    {5, 5, 5, 5}, {100, 100, 80, 80}, {25, 25, 80, 80}, {50, 0, 10, 0}, {100, 100, 100, 100}};
constexpr const wchar_t *boost[] = {L"Deshabilitado", L"Habilitado", L"Agresivo"};
constexpr const wchar_t *tasks[] = {L"Automático", L"Preferir E-Core", L"Preferir P-Core"};

bool make_form(HWND h) {
    for (int r = 0; r < 5; ++r)
        for (int c = 0; c < 4; ++c) {
            int k = r * 4 + c;
            auto e = create_input(h, form_first + k, L"", true, InputAlignment::Center);
            if (!e || !attach_numeric_stepper(e, spin_first + k, 0, 100, 1))
                return false;
            set_numeric_input(e, defaults[r][c]);
        }
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 2; ++c)
            if (!create_dropdown(h, option_first + r * 2 + c, r == 0 ? boost : tasks, 3, r == 0 ? 2 : 0))
                return false;
    return create_action_button(h, reset_form, L"Restablecer",
                                {Action::Restore, ActionRole::Secondary, true, true}) &&
           create_action_button(h, apply_form, L"Aplicar cambios",
                                {Action::Apply, ActionRole::Primary, true, true});
}

void layout(HWND h, State &s) {
    auto d = dpi(h);
    auto p = [d](int x) { return scale(x, d); };
    RECT r{};
    GetClientRect(h, &r);
    int width = std::max(1, static_cast<int>(r.right) - p(24)), half = (width - p(12)) / 2;
    auto at = [&](int id, int x, int y, int w, int ht) { place(GetDlgItem(h, id), x, p(y), w, p(ht)); };
    at(auto_cpu, p(190), 12, p(42), 30);
    at(auto_gpu, p(295), 12, p(42), 30);
    at(channel_cpu, p(377), 12, p(38), 30);
    at(channel_gpu, p(417), 12, p(38), 30);
    at(range_button, p(457), 12, p(38), 30);
    at(view_curve, p(498), 12, p(30), 30);
    at(view_history, p(532), 12, p(30), 30);
    at(gear, p(566), 12, p(32), 30);
    at(edit_curve, p(12), 54, p(150), 28);
    auto gr = graph_bounds(h, s);
    place(GetDlgItem(h, curve), gr.left, gr.top, gr.right - gr.left, gr.bottom - gr.top);
    at(matrix, p(12), 491, width, 178);
    grid_fit_columns(GetDlgItem(h, matrix));
    at(tree, p(12), 681, half, 120);
    at(properties, p(24) + half, 681, half, 120);
    at(expand, p(12), 815, width, 32);
    at(panel, p(12), 852, width, 28);
    at(dialog, p(12), 969, p(170), 34);
    at(osd, p(190), 969, p(150), 34);
    at(frame_button, p(348), 969, p(250), 34);
    layout_splitter(GetDlgItem(h, splitter), {p(12), p(1015), r.right - p(12), p(1085)});
    FormMatrixLayout f{{p(12), p(1283), width, p(264)}, d};
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 4; ++j) {
            auto b = f.cell(i, j);
            place_numeric_stepper(GetDlgItem(h, form_first + i * 4 + j),
                                  {b.x, b.y, b.x + b.width, b.y + b.height});
        }
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 2; ++j) {
            auto b = f.cell(i + 5, j * 2, 2);
            place(GetDlgItem(h, option_first + i * 2 + j), b.x, b.y, b.width, b.height);
        }
    at(reset_form, p(12), 1545, p(175), 34);
    at(apply_form, p(200), 1545, p(175), 34);
}

RECT card_bounds(HWND h, int i) {
    auto d = dpi(h);
    int x = scale(12 + 118 * i, d), w = scale(114, d);
    return {x, scale(890, d), x + w, scale(950, d)};
}

void card_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, const void *c) noexcept {
    int i = *static_cast<const int *>(c);
    draw_predator(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                  std::min(r.right - r.left, r.bottom - r.top),
                  static_cast<PredatorGlyph>(static_cast<int>(PredatorGlyph::ProfileEco) + i), ink, paper);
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
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    switch (m) {
    case WM_CREATE: {
        s->first.add(55, 55);
        s->second.add(65, 35);
        const GridColumn cols[] = {
            {L"Parámetro", 128}, {L"E-Core", 105}, {L"P-Core", 105}, {L"E-Core", 105}, {L"P-Core", 105}};
        const GridHeaderGroup groups[] = {{L"CA", 1, 2}, {L"Batería", 3, 2}};
        const GridColumn tcol[] = {{L"Árbol virtualizado", 240}};
        auto g = create_grid(h, tree, tcol, 1, 4, tree_text, s);
        if (!g || !create_curve_editor(h, curve, s->first, s->second) ||
            !create_matrix_grid(h, matrix, cols, 5, 4, matrix_text, matrix_edit, s, groups, 2) ||
            !grid_set_paste(GetDlgItem(h, matrix), matrix_paste) ||
            !grid_set_tree(g, tree_info, tree_toggle) ||
            !create_property_grid(h, properties, 4, prop_text, prop_edit, s) ||
            !create_expandable(h, expand, L"Panel expandible", true) ||
            !child(h, panel, L"STATIC", L"Contenido de ejemplo", SS_CENTER) ||
            !create_action_button(h, dialog, L"Diálogo") || !create_action_button(h, osd, L"OSD temporal") ||
            !create_action_button(h, frame_button, L"Probar ventana y encabezado"))
            return -1;
        auto clock = toolbar_style(Glyph::System);
        clock.painter = clock_glyph;
        clock.layout.icon_size = 28;
        if (!create_action_button(h, channel_cpu, L"CPU", toolbar_style(Glyph::Count, true)) ||
            !create_action_button(h, channel_gpu, L"GPU", toolbar_style(Glyph::Count)) ||
            !create_action_button(h, range_button, L"Intervalo del historial", clock) ||
            !create_action_button(h, view_curve, L"Curvas", toolbar_style(Glyph::CurveEditor, true)) ||
            !create_action_button(h, view_history, L"Historial", toolbar_style(Glyph::HistoryChart)) ||
            !create_action_button(h, gear, L"Ajustes térmicos", gear_style()))
            return -1;

        for (unsigned i = 0; i <= 3600; ++i) {
            s->history.add(0, i * 1000ull, 42 + (i % 97) / 3);
            s->history.add(1, i * 1000ull, 35 + (i % 61) / 4);
            s->history.add(2, i * 1000ull, 27 + (i % 43) / 5);
        }
        if (!create_toggle(h, edit_curve, L"Editar curvas", true) ||
            !create_toggle(h, auto_cpu, L"CPU AUTO", false) ||
            !create_toggle(h, auto_gpu, L"GPU AUTO", false) || !make_form(h))
            return -1;
        auto a = child(h, left_panel, L"STATIC", L"Panel izquierdo", SS_CENTER | WS_BORDER),
             b = child(h, right_panel, L"STATIC", L"Panel derecho", SS_CENTER | WS_BORDER);
        if (!a || !b || !create_splitter(h, splitter, a, b, true))
            return -1;
        fonts(h, *s);
        layout(h, *s);
        sync_toolbar(h, *s);
        set_curve_editor_markers(GetDlgItem(h, curve),
                                 {{{L"CPU", 48, 127, 127, thermal_curve_palette.cpu, 0},
                                   {L"Sistema", 40, 127, 127, thermal_curve_palette.system},
                                   {L"GPU", 0, 127, 127, thermal_curve_palette.gpu, 1}}});
        return 0;
    }
    case WM_SIZE:
        layout(h, *s);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
        fonts(h, *s);
        layout(h, *s);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_COMMAND:
        if (LOWORD(w) == curve && HIWORD(w) == GDI_ENGINE_CURVE_CHANGED) {
            get_curve_editor(GetDlgItem(h, curve), s->first, s->second);
            set_curve_editor_markers(GetDlgItem(h, curve),
                                     {{{L"CPU", 48, 127, 127, thermal_curve_palette.cpu, 0},
                                       {L"Sistema", 40, 127, 127, thermal_curve_palette.system},
                                       {L"GPU", 0, 127, 127, thermal_curve_palette.gpu, 1}}});
            return 0;
        }
        if (HIWORD(w) == BN_CLICKED) {
            switch (LOWORD(w)) {
            case edit_curve:
                s->editing = toggle_value(GetDlgItem(h, edit_curve));
                set_curve_editor_editable(GetDlgItem(h, curve), s->editing);
                break;
            case auto_cpu:
            case auto_gpu:
                update_curve(h, *s);
                break;
            case channel_cpu:
            case channel_gpu:
                s->gpu = LOWORD(w) == channel_gpu;
                update_curve(h, *s);
                sync_toolbar(h, *s);
                break;
            case view_curve:
            case view_history:
                s->history_view = LOWORD(w) == view_history;
                sync_toolbar(h, *s);
                break;
            case gear:
                s->options = !s->options;
                layout(h, *s);
                sync_toolbar(h, *s);
                break;
            case range_button: {
                int selected = 0;
                for (int i = 0; i < 8; ++i)
                    if (history_ranges[i] == s->history.range)
                        selected = i;
                auto i = popup_dropdown(GetDlgItem(h, range_button), range_labels, 8, selected);
                if (i >= 1 && i <= 8) {
                    s->history.range = history_ranges[i - 1];
                    InvalidateRect(GetDlgItem(h, curve), nullptr, FALSE);
                    InvalidateRect(h, nullptr, FALSE);
                }
                break;
            }
            case reset_form:
                for (int i = 0; i < 5; ++i)
                    for (int j = 0; j < 4; ++j) {
                        auto e = GetDlgItem(h, form_first + i * 4 + j);
                        set_numeric_input(e, defaults[i][j]);
                        set_input_validation(e, InputValidation::None);
                    }
                for (int i = 0; i < 6; ++i)
                    set_dropdown(GetDlgItem(h, option_first + i), i < 2 ? 2 : 0);
                break;
            case apply_form: {
                bool ok = true;
                for (int i = 0; i < 5; ++i)
                    for (int j = 0; j < 4; ++j) {
                        auto e = GetDlgItem(h, form_first + i * 4 + j);
                        int value = 0;
                        bool valid = read_numeric_input(e, 0, 100, value);
                        set_input_validation(e, valid ? InputValidation::None : InputValidation::Error);
                        ok = ok && valid;
                    }
                s->toast.show(h, ok ? L"Valores simulados válidos" : L"Revise los valores", 1500);
                break;
            }
            case expand:
                sync_expandable(GetDlgItem(h, expand), GetDlgItem(h, panel));
                break;
            case dialog:
                show_dialog(GetAncestor(h, GA_ROOT),
                            {L"Confirmación", L"GDIStudio", L"Demostración del diálogo nativo",
                             DialogKind::Confirmation});
                break;
            case osd:
                s->toast.show(h, L"Demostración OSD", 1500);
                break;
            case frame_button:
                if (!s->frame || !IsWindow(s->frame->hwnd))
                    s->frame = studio::frame(GetAncestor(h, GA_ROOT));
                if (s->frame)
                    ShowWindow(s->frame->hwnd, SW_SHOWNORMAL);
                break;
            }
        }
        return 0;
    case WM_LBUTTONUP: {
        POINT pt{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        for (int i = 0; i < 5; ++i) {
            auto r = card_bounds(h, i);
            if (PtInRect(&r, pt)) {
                s->selected = i;
                InvalidateRect(h, nullptr, FALSE);
                break;
            }
        }
        return 0;
    }
    case WM_PAINT: {
        PaintScope p(h);
        if (!p.dc())
            return 0;
        paint_frame(h, p.dc(), [&](HDC dc) {
            auto d = dpi(h);
            auto theme = effective_window_theme(inherited_dark(h).value_or(false));
            fill(dc, p.dirty(), theme.background);
            DrawContext caption(dc, d, theme);
            caption.text({scale(12, d), scale(12, d), scale(122, d), scale(42, d)}, L"Silencioso",
                         s->font.get(), theme.text);
            caption.text({scale(128, d), scale(12, d), scale(190, d), scale(42, d)}, L"CPU AUTO",
                         s->font.get(), theme.text);
            caption.text({scale(233, d), scale(12, d), scale(295, d), scale(42, d)}, L"GPU AUTO",
                         s->font.get(), theme.text);
            if (!s->history_view)
                caption.text({scale(337, d), scale(12, d), scale(377, d), scale(42, d)}, L"Editar",
                             s->font.get(), theme.text);
            std::wstring history_hint = L"Historial de temperaturas";
            for (int i = 0; i < 8; ++i)
                if (history_ranges[i] == s->history.range) {
                    history_hint += L" · ";
                    history_hint += range_labels[i];
                    break;
                }
            caption.text({scale(12, d), scale(438, d), scale(598, d), scale(458, d)},
                         s->history_view ? history_hint.c_str()
                                         : L"Doble clic: añadir · Clic derecho: eliminar · Arrastrar: mover",
                         s->font.get(), theme.muted);
            const wchar_t *names[] = {L"Eco", L"Silencioso", L"Equilibrado", L"Rendimiento", L"Turbo"};
            for (int i = 0; i < 5; ++i) {
                CardData card;
                card.title = names[i];
                card.vertical = true;
                card.state.selected = i == s->selected;
                card.contextual_icon = card_icon;
                card.context = &i;
                card.icon_size = 34;
                card.original_tile = true;
                paint_card(dc, card_bounds(h, i), d, theme, s->font.get(), s->font.get(), card);
            }
            auto px = [d](int x) { return scale(x, d); };
            RECT r{};
            GetClientRect(h, &r);
            int half = (r.right - px(36)) / 2;
            const TechnicalRow rows[] = {{L"Capacidad de diseño", L"90 000 mWh"},
                                         {L"Capacidad actual", L"87 500 mWh"},
                                         {L"Voltaje", L"15,4 V"},
                                         {L"Estado", L"Datos simulados"}};
            paint_technical_panel(dc, {px(12), px(1097), px(12) + half, px(1215)}, d, theme, s->font.get(),
                                  rows, 4);
            const std::array<COLORREF, 4> colors{RGB(70, 100, 255), RGB(0, 200, 130), RGB(220, 70, 100),
                                                 RGB(255, 190, 40)};
            draw_rgb_preview(dc, {px(24) + half, px(1097), r.right - px(12), px(1215)}, colors, 0);
            DrawContext ctx(dc, d, theme);
            ctx.text({px(12), px(1220), r.right - px(12), px(1245)},
                     L"Matriz de configuración interactiva (simulada)", s->font.get(), theme.text);
            FormMatrixLayout f{{px(12), px(1283), static_cast<int>(r.right) - px(24), px(264)}, d};
            for (int i = 0; i < 8; ++i) {
                auto b = f.label(i);
                ctx.text({b.x, b.y, b.x + b.width, b.y + b.height}, form_labels[i], s->font.get(),
                         theme.text);
            }
            for (int i = 0; i < 4; ++i) {
                auto b = f.cell(0, i);
                ctx.text({b.x, px(1261), b.x + b.width, px(1283)}, i % 2 ? L"P-Core" : L"E-Core",
                         s->font.get(), theme.text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            for (int i = 0; i < 2; ++i) {
                auto b = f.cell(0, i * 2, 2);
                ctx.text({b.x, px(1245), b.x + b.width, px(1261)}, i ? L"Batería" : L"CA", s->font.get(),
                         theme.text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
        });
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcW(h, m, w, l);
}
}

studio::PagePtr studio::advanced(HWND parent) {
    return make_page<State>(parent, L"GDI.Studio.Advanced", proc, L"Componentes avanzados");
}
