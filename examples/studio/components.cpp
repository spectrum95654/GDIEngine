#include "GDIActiveCardLayout.hpp"
// Development-only coverage pages. All data is synthetic; no hardware operations.
#include "studio.hpp"
#include "GDIAction.hpp"
#include "GDIControls.hpp"
#include "GDIInput.hpp"
#include "GDIWidgets.hpp"
#include "GDIPredatorActiveCard.hpp"
#include "GDIColorPicker.hpp"
#include "GDIColorPalette.hpp"
#include "GDIList.hpp"
#include "GDIChart.hpp"
#include "GDICurve.hpp"
#include "GDIDialog.hpp"
#include "GDIToast.hpp"
#include "GDIOsd.hpp"
#include "GDITray.hpp"
#include "GDIDesktop.hpp"
#include "../catalogs/icon_catalog_names.hpp"
#include <array>
#include <string>
#include <utility>
#include <cwchar>
#include <cstdlib>
#include <windowsx.h>
using namespace gdi_engine;

namespace {
// Studio alone selects every family. Consumers still link only their chosen modules.
constexpr unsigned basic_count = static_cast<unsigned>(Glyph::Count),
                   predator_count = static_cast<unsigned>(PredatorGlyph::Count),
                   list_count = static_cast<unsigned>(ListGlyph::Count),
                   catalog_count = basic_count + predator_count + list_count + 13;

template <unsigned I> void catalog_button_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    const int n = static_cast<int>(r.right - r.left), x = static_cast<int>(r.left) + n / 2,
              y = static_cast<int>(r.top) + n / 2;
    if constexpr (I < basic_count)
        draw_ui_glyph(dc, x, y, n, static_cast<Glyph>(I), ink, paper);
    else if constexpr (I < basic_count + predator_count)
        draw_predator(dc, x, y, n, static_cast<PredatorGlyph>(I - basic_count), ink, paper, 75);
    else if constexpr (I < basic_count + predator_count + list_count)
        draw_list_glyph(dc, static_cast<ListGlyph>(I - basic_count - predator_count), r, ink, paper);
    else {
        const auto icon =
            static_cast<action_geometry::ActionIcon>(I - basic_count - predator_count - list_count + 1);
        detail::cached_geometry(dc, x, y, n, {detail::IconFamily::Action, static_cast<unsigned>(icon)}, ink,
                                paper, [&](GlyphCanvas &c) { action_geometry::action_glyph(c, icon); });
    }
}

template <std::size_t... I> constexpr auto catalog_painters(std::index_sequence<I...>) {
    return std::array<ActionIconPainter, sizeof...(I)>{&catalog_button_icon<static_cast<unsigned>(I)>...};
}

constexpr auto painters = catalog_painters(std::make_index_sequence<catalog_count>{});
constexpr const wchar_t *action_icon_names[] = {L"Save",   L"Reset",   L"Check",  L"Battery", L"Stop",
                                                L"Cancel", L"Export",  L"Import", L"Repeat",  L"Gear",
                                                L"Info",   L"Refresh", L"Trash"};

const auto &catalog_labels() {
    struct Labels {
        std::array<std::wstring, catalog_count> storage;
        std::array<const wchar_t *, catalog_count> pointers{};

        Labels() {
            unsigned n = 0;
            auto add = [&](const wchar_t *family, const wchar_t *label) {
                storage[n] = family;
                storage[n] += label;
                pointers[n] = storage[n].c_str();
                ++n;
            };
            for (auto name : studio::icon_catalog::basic_names)
                add(L"Básico · ", name);
            for (auto name : studio::icon_catalog::predator_names)
                add(L"Predator · ", name);
            for (auto name : studio::icon_catalog::list_names)
                add(L"Lista · ", name);
            for (auto name : action_icon_names)
                add(L"Acción · ", name);
        }
    };

    static const Labels labels;
    return labels.pointers;
}

const wchar_t *catalog_label(unsigned i) {
    if (i < basic_count)
        return studio::icon_catalog::basic_names[i];
    i -= basic_count;
    if (i < predator_count)
        return studio::icon_catalog::predator_names[i];
    i -= predator_count;
    if (i < list_count)
        return studio::icon_catalog::list_names[i];
    return action_icon_names[i - list_count];
}

constexpr const wchar_t *profiles[] = {L"Eco", L"Silencioso", L"Equilibrado", L"Rendimiento", L"Turbo"};
constexpr const wchar_t *modules[] = {L"Perfiles",    L"Refrigeración", L"Térmico",
                                      L"Iluminación", L"Energía CPU",   L"Sistema"};
constexpr const wchar_t *sources[] = {L"Desconocida", L"Cargador CA", L"Batería", L"USB-C PD"};
constexpr const wchar_t *zones[] = {L"Zona 1", L"Zona 2",         L"Zona 3",
                                    L"Zona 4", L"Botón de modos", L"Logotipo"};
constexpr const wchar_t *osds[] = {L"Turbo",
                                   L"Rendimiento",
                                   L"Equilibrado",
                                   L"Silencioso",
                                   L"Eco",
                                   L"Mayús. activado",
                                   L"Mayús. desactivado",
                                   L"Num. activado",
                                   L"Num. desactivado",
                                   L"Micrófono silenciado",
                                   L"Micrófono activo",
                                   L"Touchpad desactivado",
                                   L"Touchpad activo",
                                   L"Batería · 85 %",
                                   L"Batería · cargando",
                                   L"ALS activado",
                                   L"ALS desactivado",
                                   L"Bloq Despl activado",
                                   L"Bloq Despl desactivado"};
static_assert(sizeof(osds) / sizeof(osds[0]) == osd_state_count);
constexpr int first = 100, second = 110, source = 120, battery = 121, fan1 = 122, fan2 = 123, fanmode = 124,
              expand = 125, panel = 126, zone = 130, picker = 131, swatch = 140, osd = 160, show_osd = 161,
              text_osd = 162, tray_add = 163, tray_notice = 164, tray_remove = 165, frame_id = 166,
              report = 167, action_first = 180, disable = 192, all = 200, check1 = 201, check2 = 202,
              expand1 = 203, expand2 = 204, telemetry = 210, rgb_enable = 220, rgb_effect = 221,
              rgb_brightness = 222, rgb_zone_first = 230, rgb_hex_first = 240, rgb_lateral = 250,
              custom_notice = 251, notice_kind = 252, notice_progress = 253, notice_second = 254,
              fan_auto1 = 255, fan_auto2 = 256, fan_value1 = 257, fan_value2 = 258, fan_icons = 259;
constexpr int rgb_style = 260;
constexpr const wchar_t *rgb_styles[] = {L"Fondo completo", L"Muestra ampliada", L"Franja inferior",
                                         L"Franja lateral"};
constexpr int universal_preview = 600, universal_pos = 601, universal_size = 602, universal_color = 603,
              universal_glyph = 604, universal_mode = 605;
constexpr UINT tray_callback = WM_APP + 70;
enum class Kind { Cards, Rgb, Lists, Desktop, Actions, Telemetry };

struct State {
    GdiOwner<HFONT> font, value;
    ColorPickerPanel color_panel;
    HWND rgb_host{};
    int pending_zone = 0;
    TextToast toast;
    FloatingNotice notice, second_notice;
    TrayIcon tray;
    studio::PagePtr frame;
    int profile = 2, module = 0;
    std::array<COLORREF, 6> colors{RGB(70, 100, 255), RGB(0, 200, 130), RGB(220, 70, 100),
                                   RGB(255, 190, 40), RGB(0, 120, 215), RGB(0, 120, 215)};
    ListSelection selection;
    bool disabled = false;
    bool action_selected = false;
    bool tray_active = false;
    bool markers = true;
    RECT list_rows[2]{}, list_head{};
    ThermalCurve cpu, gpu;
};

unsigned dpi(HWND h) {
    auto d = GetDpiForWindow(h);
    return d ? d : 96;
}

RECT rect(HWND h, int x, int y, int w, int ht) {
    auto d = dpi(h);
    return {scale(x, d), scale(y, d), scale(x + w, d), scale(y + ht, d)};
}

void at(HWND h, int id, int x, int y, int w, int ht) {
    auto r = rect(h, x, y, w, ht);
    place(GetDlgItem(h, id), r.left, r.top, r.right - r.left, r.bottom - r.top);
}

HWND button(HWND h, int id, const wchar_t *label, bool owner = false) {
    auto b = owner ? CreateWindowW(L"BUTTON", label, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0, 0,
                                   1, 1, h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                   GetModuleHandleW(nullptr), nullptr)
                   : create_action_button(h, id, label);
    return b;
}

BOOL CALLBACK setfont(HWND h, LPARAM p) {
    SendMessageW(h, WM_SETFONT, static_cast<WPARAM>(p), FALSE);
    return TRUE;
}

void fonts(HWND h, State &s) {
    GdiOwner<HFONT> f(create_font(dpi(h), standard_visual_metrics.text_size, default_font_face)),
        v(create_font(dpi(h), font_value));
    if (f) {
        EnumChildWindows(h, setfont, reinterpret_cast<LPARAM>(f.get()));
        s.font = std::move(f);
    }
    if (v)
        s.value = std::move(v);
}

void say(HWND h, const wchar_t *msg) {
    SetWindowTextW(GetDlgItem(h, report), msg);
}

int chosen(HWND h, int id) {
    return dropdown_value(GetDlgItem(h, id));
}

void refresh(HWND h) {
    RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

COLORREF swatch_color(int i) {
    auto c = color_model::unpack(color_model::palette[static_cast<std::size_t>(i)]);
    return RGB(c.r, c.g, c.b);
}

constexpr const wchar_t *effects[] = {L"Directo",        L"Estático", L"Respiración", L"Neón",     L"Onda",
                                      L"Desplazamiento", L"Zoom",     L"Meteoro",     L"Destellos"};

int color_index(HWND h) {
    return std::clamp(chosen(h, zone), 0, 5);
}

COLORREF preview_color(COLORREF c, int brightness) {
    return RGB(GetRValue(c) * brightness / 100, GetGValue(c) * brightness / 100,
               GetBValue(c) * brightness / 100);
}

void rgb_buttons(HWND h, const State &s) {
    const auto style = static_cast<ColorButtonStyle>(std::clamp(chosen(h, rgb_style), 0, 3));
    for (int i = 0; i < 4; ++i) {
        ActionPresentation p;
        p.show_icon = false;
        p.sample_color = s.colors[i];
        p.color_style = style;
        p.selected = color_index(h) == i;
        p.layout.radius = 6;
        set_action_presentation(GetDlgItem(h, rgb_zone_first + i), p);
    }
}

void rgb_fields(HWND h, State &s) {
    for (int i = 0; i < 4; ++i) {
        wchar_t hex[8]{};
        auto c = s.colors[i];
        swprintf_s(hex, 8, L"%02X%02X%02X", unsigned(GetRValue(c)), unsigned(GetGValue(c)),
                   unsigned(GetBValue(c)));
        auto e = GetDlgItem(h, rgb_hex_first + i);
        if (e) {
            wchar_t current[8]{};
            GetWindowTextW(e, current, 8);
            if (wcscmp(current, hex))
                SetWindowTextW(e, hex);
        }
    }
    rgb_buttons(h, s);
}

void retarget_rgb(HWND h, State &s) {
    if (!s.color_panel.hwnd())
        return;
    const int i = color_index(h);
    if (i == s.pending_zone)
        return;
    const auto c = s.colors[i];
    if (s.color_panel.update_color({GetRValue(c), GetGValue(c), GetBValue(c)}))
        s.pending_zone = i;
}

void accept_rgb(void *context, color_model::LedColor color) {
    auto &s = *static_cast<State *>(context);
    s.colors[s.pending_zone] = RGB(color.r, color.g, color.b);
    if (IsWindow(s.rgb_host)) {
        rgb_fields(s.rgb_host, s);
        set_palette_color(GetDlgItem(s.rgb_host, swatch), s.colors[color_index(s.rgb_host)]);
        refresh(s.rgb_host);
    }
}

void draw_cpu(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    draw_predator(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                  static_cast<int>(std::min(r.right - r.left, r.bottom - r.top)), PredatorGlyph::PowerCpu,
                  ink, paper);
}

void draw_gpu(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    draw_predator(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                  static_cast<int>(std::min(r.right - r.left, r.bottom - r.top)), PredatorGlyph::PowerGpu,
                  ink, paper);
}

void capacity_content(HDC dc, RECT r, COLORREF ink, COLORREF paper, const void *context) noexcept {
    Theme t;
    t.background = paper;
    t.surface = paper;
    t.text = ink;
    paint_capacity(dc, r, *static_cast<const unsigned *>(context), t, nullptr, L"Capacidad", L"80 %", 80, 0,
                   100, 70, 90, false);
}

void spark_content(HDC dc, RECT r, COLORREF ink, COLORREF /*paper*/, const void *context) noexcept {
    const int values[] = {20, 40, 25, 60, 35, 75, 55, 70};
    ChartSeriesView data{values, nullptr, 8, ink};
    sparkline(dc, r, *static_cast<const unsigned *>(context), data, 0, 100);
}

template <Kind K> bool create(HWND h, State &s) {
    if constexpr (K == Kind::Cards) {
        for (int i = 0; i < 5; ++i)
            if (!button(h, first + i, profiles[i], true))
                return false;
        for (int i = 0; i < 6; ++i)
            if (!button(h, second + i, modules[i], true))
                return false;
        const wchar_t *modes[] = {L"Automático", L"Máximo", L"Personalizado", L"Térmico"};
        if (!create_dropdown(h, source, sources, 4, 1) || !create_slider(h, battery, 0, 100, 80) ||
            !create_segmented(h, fanmode, modes, 4, 2) || !create_slider(h, fan1, 0, 100, 50) ||
            !create_slider(h, fan2, 0, 100, 65) || !create_toggle(h, fan_auto1, L"AUTO", false) ||
            !create_toggle(h, fan_auto2, L"AUTO", false) || !create_input(h, fan_value1, L"50", true) ||
            !create_input(h, fan_value2, L"65", true) ||
            !create_toggle(h, fan_icons, L"Mostrar iconos", true) ||
            !create_expandable(h, expand, L"Tarjeta expandible", true) ||
            !create_toggle(h, panel, L"Control integrado", true))
            return false;
        for (int id : {fan1, fan2})
            set_slider_style(GetDlgItem(h, id), {true, true});
        for (int id : {fan_value1, fan_value2})
            SendMessageW(GetDlgItem(h, id), EM_SETLIMITTEXT, 3, 0);
    } else if constexpr (K == Kind::Rgb) {
        s.rgb_host = h;
        if (!create_dropdown(h, zone, zones, 6, 0) || !button(h, picker, L"Color modal") ||
            !button(h, rgb_lateral, L"Color lateral") ||
            !create_toggle(h, rgb_enable, L"Iluminación general", true) ||
            !create_dropdown(h, rgb_effect, effects, 9, 0) || !create_slider(h, rgb_brightness, 0, 100, 75) ||
            !create_dropdown(h, rgb_style, rgb_styles, 4, 0))
            return false;
        for (int i = 0; i < 4; ++i) {
            if (!button(h, rgb_zone_first + i, zones[i]) || !create_input(h, rgb_hex_first + i, L"", false))
                return false;
            SendMessageW(GetDlgItem(h, rgb_hex_first + i), EM_SETLIMITTEXT, 6, 0);
        }
        rgb_fields(h, s);
        std::array<COLORREF, 20> palette{};
        for (int i = 0; i < 20; ++i)
            palette[i] = swatch_color(i);
        if (!create_color_palette(h, swatch, palette.data(), static_cast<int>(palette.size())))
            return false;
        set_palette_color(GetDlgItem(h, swatch), s.colors[color_index(h)]);
    } else if constexpr (K == Kind::Lists) {
        s.selection.reset(2);
        if (!button(h, all, L"Seleccionar / deseleccionar todo") ||
            !button(h, check1, L"Seleccionar fila 1") || !button(h, check2, L"Seleccionar fila 2") ||
            !button(h, expand1, L"Detalles fila 1") || !button(h, expand2, L"Detalles fila 2"))
            return false;
    } else if constexpr (K == Kind::Desktop) {
        if (!create_dropdown(h, osd, osds, static_cast<int>(osd_state_count), 2) ||
            !button(h, show_osd, L"Mostrar OSD") || !button(h, text_osd, L"Mostrar OSD de texto") ||
            !button(h, tray_add, L"Añadir icono") || !button(h, tray_notice, L"Notificar") ||
            !button(h, tray_remove, L"Retirar icono") || !button(h, frame_id, L"Abrir ventana de prueba") ||
            !button(h, custom_notice, L"Notificación GDI") ||
            !button(h, notice_second, L"Apilar notificación") ||
            !create_slider(h, notice_progress, 0, 100, 45) ||
            !create_input(h, report, L"Sin operaciones", false))
            return false;
        SendMessageW(GetDlgItem(h, report), EM_SETREADONLY, TRUE, 0);
    } else if constexpr (K == Kind::Actions) {
        const wchar_t *positions[] = {L"Izquierda", L"Derecha", L"Arriba", L"Abajo"};
        const wchar_t *sizes[] = {L"16 px", L"20 px", L"24 px", L"32 px", L"40 px"};
        const wchar_t *colors[] = {L"Automático", L"Azul", L"Verde", L"Rojo"};
        const auto &glyphs = catalog_labels();
        const wchar_t *modes[] = {L"Icono y texto", L"Solo icono", L"Solo texto", L"Icono + texto + cheurón"};
        ActionPresentation preview;
        preview.custom_glyph = Glyph::Save;
        preview.layout.icon_size = 20;
        if (!create_action_button(h, universal_preview, L"Guardar", preview) ||
            !create_dropdown(h, universal_pos, positions, 4, 0) ||
            !create_dropdown(h, universal_size, sizes, 5, 1) ||
            !create_dropdown(h, universal_color, colors, 4, 0) ||
            !create_dropdown(h, universal_glyph, glyphs.data(), static_cast<int>(catalog_count),
                             static_cast<int>(Glyph::Save)) ||
            !create_dropdown(h, universal_mode, modes, 4, 0))
            return false;
        for (int i = 0; i < 12; ++i) {
            auto b = button(h, action_first + i, action_spec(static_cast<Action>(i)).label, true);
            if (!b || !track_action_hover(b))
                return false;
        }
        if (!create_toggle(h, disable, L"Deshabilitar acciones", false) ||
            !create_input(h, report, L"Seleccione una acción", false))
            return false;
        SendMessageW(GetDlgItem(h, report), EM_SETREADONLY, TRUE, 0);
    } else if constexpr (K == Kind::Telemetry) {
        s.cpu.add(55, 55);
        s.gpu.add(65, 35);
        if (!create_toggle(h, telemetry, L"Mostrar marcadores de telemetría simulados", true) ||
            !create_slider(h, fan1, 30, 100, 62) || !create_slider(h, fan2, 30, 100, 73))
            return false;
    }
    fonts(h, s);
    return true;
}

template <Kind K> void layout(HWND h) {
    if constexpr (K == Kind::Cards) {
        for (int i = 0; i < 5; ++i)
            at(h, first + i, 12 + i * 118, 38, 114, 60);
        for (int i = 0; i < 6; ++i)
            at(h, second + i, 12 + i * 98, 148, 96, 66);
        at(h, source, 12, 252, 280, 32);
        at(h, battery, 310, 252, 390, 32);
        at(h, fanmode, 12, 420, 690, 32);
        for (int i = 0; i < 2; ++i) {
            auto d = GetDpiForWindow(h);
            auto x = scale(12 + i * 348, d), y = scale(456, d);
            auto l = parameter_card_layout(scale(340, d), scale(84, d), d);
            auto slot = [&](int id, Box b) { place(GetDlgItem(h, id), x + b.x, y + b.y, b.width, b.height); };
            slot(i ? fan2 : fan1, l.slider);
            slot(i ? fan_value2 : fan_value1, l.number);
            slot(i ? fan_auto2 : fan_auto1, l.automatic);
        }
        at(h, fan_icons, 12, 542, 340, 28);
        at(h, expand, 12, 572, 690, 32);
        at(h, panel, 24, 610, 660, 32);
    } else if constexpr (K == Kind::Rgb) {
        at(h, rgb_enable, 12, 8, 340, 28);
        at(h, zone, 12, 48, 320, 32);
        at(h, picker, 344, 48, 170, 32);
        at(h, rgb_lateral, 526, 48, 168, 32);
        at(h, rgb_effect, 12, 92, 320, 32);
        at(h, rgb_brightness, 344, 92, 290, 32);
        for (int i = 0; i < 4; ++i) {
            at(h, rgb_zone_first + i, 12 + i * 173, 292, 166, 30);
            at(h, rgb_hex_first + i, 12 + i * 173, 327, 166, 30);
        }
        at(h, swatch, 12, 515, 690, 52);
        at(h, rgb_style, 462, 570, 240, 30);
    } else if constexpr (K == Kind::Lists) {
        at(h, all, 12, 36, 690, 32);
        at(h, check1, 12, 74, 165, 32);
        at(h, expand1, 183, 74, 165, 32);
        at(h, check2, 354, 74, 165, 32);
        at(h, expand2, 525, 74, 177, 32);
    } else if constexpr (K == Kind::Desktop) {
        at(h, osd, 12, 36, 340, 32);
        at(h, show_osd, 360, 36, 340, 32);
        at(h, text_osd, 12, 78, 690, 32);
        at(h, tray_add, 12, 970, 224, 32);
        at(h, tray_notice, 244, 970, 224, 32);
        at(h, tray_remove, 476, 970, 224, 32);
        at(h, frame_id, 12, 1010, 690, 32);
        at(h, report, 12, 1050, 690, 32);
        at(h, custom_notice, 12, 1090, 340, 32);
        at(h, notice_second, 360, 1090, 340, 32);
        at(h, notice_progress, 12, 1130, 690, 30);
    } else if constexpr (K == Kind::Actions) {
        for (int i = 0; i < 12; ++i)
            at(h, action_first + i, 12 + (i % 3) * 230, 40 + (i / 3) * 48, 220, 34);
        at(h, disable, 12, 245, 690, 32);
        at(h, report, 12, 288, 690, 32);
        at(h, universal_preview, 12, 395, 240, 96);
        at(h, universal_pos, 272, 395, 210, 30);
        at(h, universal_size, 492, 395, 208, 30);
        at(h, universal_color, 272, 435, 210, 30);
        at(h, universal_glyph, 492, 435, 208, 30);
        at(h, universal_mode, 272, 475, 428, 30);
    } else if constexpr (K == Kind::Telemetry) {
        at(h, telemetry, 12, 36, 690, 32);
        at(h, fan1, 12, 96, 330, 32);
        at(h, fan2, 370, 96, 330, 32);
    }
}

template <Kind K> void paint(HWND h, State &s) {
    PaintScope p(h);
    if (!p.dc())
        return;
    auto render = [&](HDC dc) {
        DcState clip(dc);
        if (!clip)
            return;
        const auto area = p.dirty();
        IntersectClipRect(dc, area.left, area.top, area.right, area.bottom);
        auto d = dpi(h);
        auto t = effective_window_theme(inherited_dark(h).value_or(false));
        DrawContext c(dc, d, t);
        c.background(p.dirty());
        auto box = [&](int x, int y, int w, int ht) { return rect(h, x, y, w, ht); };
        auto label = [&](int x, int y, int w, const wchar_t *text) {
            c.text(box(x, y, w, 24), text, s.font.get(), t.text);
        };
        if constexpr (K == Kind::Cards) {
            label(12, 8, 690, L"Tarjetas originales de selección de perfiles");
            label(12, 118, 690, L"Tarjetas originales de navegación");
            label(12, 226, 690, L"Perfil activo: fuente de alimentación y nivel de batería simulados");
            PredatorActiveCardData a;
            a.profile = s.profile;
            a.source = static_cast<CardPowerSource>(std::clamp(chosen(h, source), 0, 3));
            a.battery_percent = static_cast<unsigned>(slider_value(GetDlgItem(h, battery)));
            a.pl1 = L"65 W";
            a.pl2 = L"115 W";
            a.gpu_reference = L"100 W";
            paint_predator_active_card(dc, box(12, 298, 586, 96), d,
                                       inherited_dark(h).value_or(false) || t.selected_text != CLR_INVALID
                                           ? t
                                           : predator_active_card_light_theme(),
                                       s.font.get(), s.value.get(), s.value.get(), a);
            label(12, 396, 690, L"Tarjetas de refrigeración (datos simulados)");
            auto fan_card = [&](int x, const wchar_t *title, const wchar_t *rpm, WidgetIconPainter icon) {
                auto r = box(x, 456, 340, 84);
                c.panel(r, 16);
                ParameterCardOptions options;
                options.icon = toggle_value(GetDlgItem(h, fan_icons));
                auto l = parameter_card_layout(r.right - r.left, r.bottom - r.top, d, options);
                auto rect = [&](Box b) {
                    return RECT{r.left + b.x, r.top + b.y, r.left + b.x + b.width, r.top + b.y + b.height};
                };
                if (l.icon.width)
                    icon(dc, rect(l.icon), t.text, t.surface);
                c.text(rect(l.title), title, s.font.get(), t.text);
                c.text(rect(l.value), rpm, s.value.get(), t.text,
                       DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
                c.text(rect(l.unit), L"%", s.font.get(), t.text);
            };
            fan_card(12, L"CPU", L"2400 RPM", draw_cpu);
            fan_card(360, L"GPU", L"3100 RPM", draw_gpu);

            CardData b;
            b.title = L"Capacidad";
            b.description = L"Composición con pintor compartido";
            b.content = capacity_content;
            b.context = &d;
            b.content_height = 44;
            paint_card(dc, box(12, 655, 340, 124), d, t, s.font.get(), s.value.get(), b);
            b.title = L"Histórico compacto";
            b.content = spark_content;
            paint_card(dc, box(360, 655, 342, 124), d, t, s.font.get(), s.value.get(), b);
            const TechnicalRow rows[] = {{L"Capacidad de diseño", L"90 000 mWh"},
                                         {L"Capacidad actual", L"87 500 mWh"},
                                         {L"Salud", L"97,2 %"},
                                         {L"Voltaje", L"15,4 V"},
                                         {L"Ciclos", L"35"},
                                         {L"Temperatura", L"30 °C"},
                                         {L"Estado", L"Cargando"}};
            label(12, 790, 690, L"Panel técnico · batería ficticia");
            paint_technical_panel(dc, box(12, 820, 690, 180), d, t, s.font.get(), rows, 7, 2);
        } else if constexpr (K == Kind::Rgb) {
            int brightness =
                toggle_value(GetDlgItem(h, rgb_enable)) ? slider_value(GetDlgItem(h, rgb_brightness)) : 0;
            wchar_t pct[16]{};
            swprintf_s(pct, 16, L"%d %%", brightness);
            label(650, 96, 52, pct);
            label(12, 130, 690, L"Teclado RGB · haga clic en una zona");
            std::array<COLORREF, 4> a{};
            for (int i = 0; i < 4; ++i)
                a[i] = preview_color(s.colors[i], brightness);
            draw_rgb_preview(dc, box(12, 154, 690, 132), a, chosen(h, zone) < 4 ? chosen(h, zone) : -1);
            label(12, 370, 340, L"Botón de perfiles");
            label(364, 370, 338, L"Logotipo exterior");
            draw_rgb_aux_preview(dc, box(12, 394, 340, 96), d, 1, preview_color(s.colors[4], brightness));
            draw_rgb_aux_preview(dc, box(364, 394, 338, 96), d, 2, preview_color(s.colors[5], brightness));
            label(12, 576, 440, L"Paleta de colores · seleccione una muestra");
        } else if constexpr (K == Kind::Lists) {
            label(12, 8, 690, L"Pintores de listas originales · sin Windows Update");
            wchar_t count[24]{};
            swprintf_s(count, 24, L"%zu / 2", s.selection.selected());
            paint_list_counter(dc, box(12, 116, 690, 40), d, s.font.get(), t, L"Seleccionados", count, {});
            s.list_head = box(12, 164, 690, 35);
            paint_list_header(dc, s.list_head, d, s.font.get(), t, s.selection.mark(), L"Actualización",
                              L"Tamaño", L"Estado");
            int y = 200;
            for (int i = 0; i < 2; ++i) {
                ListRowView row{i ? L"Controlador de ejemplo" : L"Actualización de ejemplo",
                                L"Datos simulados",
                                L"No realiza cambios en Windows",
                                L"42 MB",
                                L"Disponible",
                                s.selection.checked(i),
                                s.selection.expanded() == static_cast<std::size_t>(i),
                                true};
                int ht = std::max(scale(68, d), measure_list_row(dc, s.font.get(), scale(690, d), d, row));
                auto r = box(12, y, 690, 68);
                r.bottom = r.top + ht;
                s.list_rows[i] = r;
                paint_list_row(dc, r, d, s.font.get(), t, row);
                y += MulDiv(ht, 96, d) + 2;
                if (row.expanded) {
                    const DetailField f[] = {{L"Tipo", L"Demostración"},
                                             {L"Estado", L"Sin cambios"},
                                             {L"Identificador", L"SIM-001"},
                                             {L"Versión", L"1.0.0"}};
                    detail_section(dc, box(12, y, 690, 100), d, s.font.get(), t, L"Detalles", ListGlyph::Info,
                                   f, 4, 4, true);
                    y += 104;
                }
            }
            paint_list_button(dc, box(12, 520, 330, 36), d, s.font.get(), t, ListGlyph::Eye,
                              L"Acción de lista (muestra)", {}, false);
        } else if constexpr (K == Kind::Desktop) {
            label(12, 8, 690, L"OSD · 19 estados · tema actual");
            for (unsigned i = 0; i < osd_state_count; ++i) {
                int x = 12 + int(i % 4) * 172, y = 122 + int(i / 4) * 166;
                paint_osd(dc, box(x, y, osd_width, osd_height), d, static_cast<OsdState>(i), 85,
                          inherited_dark(h).value_or(false));
            }
            label(12, 950, 690, L"Bandeja del sistema: icono temporal, retirado al salir de esta página");
        } else if constexpr (K == Kind::Actions) {
            label(12, 8, 690, L"Botones semánticos · pruebe ratón, Tab, Espacio y estados deshabilitados");
            label(12, 334, 690, L"Diálogos de información, confirmación y error usan el motor");
            label(12, 365, 690, L"Botón universal: posición, tamaño, color, icono y contenido");
        } else if constexpr (K == Kind::Telemetry) {
            label(12, 8, 690, L"Pintor de curvas térmicas con telemetría simulada");
            label(12, 72, 330, L"Temperatura CPU");
            label(370, 72, 330, L"Temperatura GPU");
            std::array<CurveMarker, 3> m{};
            if (toggle_value(GetDlgItem(h, telemetry))) {
                m[0] = {L"CPU", static_cast<unsigned>(slider_value(GetDlgItem(h, fan1))), 50, 55,
                        RGB(0, 120, 215)};
                m[1] = {L"GPU", static_cast<unsigned>(slider_value(GetDlgItem(h, fan2))), 65, 70,
                        RGB(190, 90, 40)};
            }
            draw_thermal_curves(dc, box(12, 145, 586, 386), d, s.font.get(), t, s.cpu, s.gpu, false, 3, m);
            label(12, 545, 690, L"La edición interactiva se prueba en Curvas y matrices.");
        }
    };
    paint_frame(h, p.dc(), render);
}

template <Kind K> LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    s->tray.handle_message(m);
    if (m == gdi_engine_theme_changed() && m) {
        refresh(h);
        return 0;
    }
    switch (m) {
    case WM_CREATE:
        if (!create<K>(h, *s))
            return -1;
        layout<K>(h);
        return 0;
    case WM_SIZE:
        layout<K>(h);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
        fonts(h, *s);
        layout<K>(h);
        refresh(h);
        return 0;
    case WM_PAINT:
        paint<K>(h, *s);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_HSCROLL: {
        auto source_hwnd = reinterpret_cast<HWND>(l);
        if (!source_hwnd || LOWORD(w) == TB_ENDTRACK)
            return 0;
        auto dirty = [&](int x, int y, int width, int height) {
            auto area = rect(h, x, y, width, height);
            InvalidateRect(h, &area, FALSE);
        };
        if constexpr (K == Kind::Cards) {
            if (source_hwnd == GetDlgItem(h, battery))
                dirty(12, 298, 586, 96);
            for (int i = 0; i < 2; ++i) {
                auto slider = GetDlgItem(h, i ? fan2 : fan1);
                if (source_hwnd == slider) {
                    auto field = GetDlgItem(h, i ? fan_value2 : fan_value1);
                    int v = 0;
                    const int next = slider_value(slider);
                    if (!read_numeric_input(field, 0, 100, v) || v != next)
                        set_numeric_input(field, next);
                }
            }
        } else if constexpr (K == Kind::Rgb) {
            if (source_hwnd == GetDlgItem(h, rgb_brightness) && toggle_value(GetDlgItem(h, rgb_enable))) {
                dirty(650, 96, 52, 24);
                dirty(12, 154, 690, 132);
                dirty(12, 394, 340, 96);
                dirty(364, 394, 338, 96);
            }
        } else if constexpr (K == Kind::Telemetry) {
            if (toggle_value(GetDlgItem(h, telemetry)) &&
                (source_hwnd == GetDlgItem(h, fan1) || source_hwnd == GetDlgItem(h, fan2)))
                dirty(12, 145, 586, 386);
        } else if constexpr (K == Kind::Desktop) {
            if (source_hwnd == GetDlgItem(h, notice_progress))
                s->notice.set_progress(slider_value(source_hwnd));
        }
        return 0;
    }
    case WM_NOTIFY:
        if (l) {
            auto n = reinterpret_cast<NMHDR *>(l);
            if (n->code == NM_CUSTOMDRAW && (n->idFrom == battery || n->idFrom == fan1 || n->idFrom == fan2 ||
                                             n->idFrom == rgb_brightness))
                return paint_slider(*reinterpret_cast<NMCUSTOMDRAW *>(l),
                                    effective_window_theme(inherited_dark(h).value_or(false)));
        }
        return 0;
    case WM_DRAWITEM:
        if (l) {
            auto &a = *reinterpret_cast<DRAWITEMSTRUCT *>(l);
            int id = static_cast<int>(a.CtlID);
            if constexpr (K == Kind::Cards) {
                if (id >= first && id < first + 5) {
                    draw_profile_tile(a, id - first, s->profile == id - first);
                    return TRUE;
                }
                if (id >= second && id < second + 6) {
                    constexpr int module_order[] = {3, 1, 5, 0, 4, 2};
                    draw_module_tile(a, module_order[id - second], s->module == id - second);
                    return TRUE;
                }
            }
            if constexpr (K == Kind::Actions) {
                if (id >= action_first && id < action_first + 12) {
                    paint_action_button(a, effective_window_theme(inherited_dark(h).value_or(false)),
                                        s->font.get(), static_cast<Action>(id - action_first));
                    return TRUE;
                }
            }
        }
        break;
    case WM_COMMAND: {
        int id = LOWORD(w), code = HIWORD(w);
        if (code == CBN_SELCHANGE || code == GDI_ENGINE_SEGMENT_CHANGED) {
            if constexpr (K == Kind::Rgb) {
                if (id == zone) {
                    retarget_rgb(h, *s);
                    set_palette_color(GetDlgItem(h, swatch), s->colors[color_index(h)]);
                }
                if (id == zone || id == rgb_style)
                    rgb_buttons(h, *s);
            }
            if constexpr (K == Kind::Actions) {
                if (id >= universal_pos && id <= universal_mode) {
                    ActionPresentation p;
                    p.selected = s->action_selected;
                    const int sizes[] = {16, 20, 24, 32, 40};
                    const COLORREF colors[] = {CLR_INVALID, RGB(0, 120, 215), RGB(25, 135, 84),
                                               RGB(209, 52, 56)};
                    const int i = std::clamp(chosen(h, universal_glyph), 0,
                                             static_cast<int>(catalog_count) - 1),
                              mode = std::clamp(chosen(h, universal_mode), 0, 3);
                    p.painter = painters[static_cast<unsigned>(i)];
                    p.layout.position =
                        static_cast<ActionIconPosition>(std::clamp(chosen(h, universal_pos), 0, 3));
                    p.layout.icon_size = sizes[std::clamp(chosen(h, universal_size), 0, 4)];
                    p.icon_color = colors[std::clamp(chosen(h, universal_color), 0, 3)];
                    p.show_icon = mode != 2;
                    p.show_text = mode != 1;
                    if (mode == 3)
                        p.trailing_painter = s->action_selected
                                                 ? predator_action_icon<PredatorGlyph::ExtraChevronUp>
                                                 : predator_action_icon<PredatorGlyph::ExtraChevronDown>;
                    auto b = GetDlgItem(h, universal_preview);
                    SetWindowTextW(b, catalog_label(static_cast<unsigned>(i)));
                    set_action_presentation(b, p);
                }
            }
            if constexpr (K == Kind::Cards) {
                if (id == fanmode) {
                    bool manual = segmented_selection(GetDlgItem(h, fanmode)) == 2;
                    for (int i = 0; i < 2; ++i) {
                        auto a = GetDlgItem(h, i ? fan_auto2 : fan_auto1);
                        EnableWindow(a, manual);
                        bool enabled = manual && !toggle_value(a);
                        EnableWindow(GetDlgItem(h, i ? fan2 : fan1), enabled);
                        EnableWindow(GetDlgItem(h, i ? fan_value2 : fan_value1), enabled);
                    }
                }
            }
            refresh(h);
            return 0;
        }
        if constexpr (K == Kind::Rgb) {
            if (code == EN_KILLFOCUS && id >= rgb_hex_first && id < rgb_hex_first + 4) {
                wchar_t value[8]{};
                GetWindowTextW(GetDlgItem(h, id), value, 8);
                wchar_t *end = nullptr;
                auto n = wcstoul(value, &end, 16);
                bool valid = wcslen(value) == 6 && end && !*end && n <= 0xffffff;
                if (valid)
                    s->colors[id - rgb_hex_first] = RGB((n >> 16) & 255, (n >> 8) & 255, n & 255);
                set_input_validation(GetDlgItem(h, id),
                                     valid ? InputValidation::None : InputValidation::Error);
                rgb_buttons(h, *s);
                set_palette_color(GetDlgItem(h, swatch), s->colors[color_index(h)]);
                refresh(h);
                return 0;
            }
        }
        if constexpr (K == Kind::Cards) {
            if ((id == fan_value1 || id == fan_value2) && code == EN_CHANGE) {
                auto field = GetDlgItem(h, id);
                int v = 0;
                bool valid = read_numeric_input(field, 0, 100, v);
                set_input_validation(field, valid ? InputValidation::None : InputValidation::Error);
                if (valid)
                    set_slider(GetDlgItem(h, id == fan_value1 ? fan1 : fan2), v);
                return 0;
            }
        }
        if (code != BN_CLICKED)
            return 0;
        if constexpr (K == Kind::Cards) {
            if (id >= first && id < first + 5)
                s->profile = id - first;
            else if (id >= second && id < second + 6)
                s->module = id - second;
            else if (id == fan_auto1 || id == fan_auto2) {
                bool enabled = !toggle_value(GetDlgItem(h, id));
                EnableWindow(GetDlgItem(h, id == fan_auto1 ? fan1 : fan2), enabled);
                EnableWindow(GetDlgItem(h, id == fan_auto1 ? fan_value1 : fan_value2), enabled);
            } else if (id == expand)
                sync_expandable(GetDlgItem(h, expand), GetDlgItem(h, panel));
        } else if constexpr (K == Kind::Rgb) {
            int i = color_index(h);
            if (id == rgb_lateral) {
                if (s->color_panel.hwnd()) {
                    retarget_rgb(h, *s);
                } else {
                    s->pending_zone = i;
                    auto color = s->colors[i];
                    s->color_panel.open(h, {GetRValue(color), GetGValue(color), GetBValue(color)}, accept_rgb,
                                        s, ColorPickerDock::Left, false);
                }
            } else if (id == picker) {
                s->color_panel.close();
                auto color = s->colors[i];
                if (auto a = choose_color(h, {GetRValue(color), GetGValue(color), GetBValue(color)}))
                    s->colors[i] = RGB(a->r, a->g, a->b);
            } else if (id == swatch) {
                auto c = palette_color(GetDlgItem(h, swatch));
                if (c != CLR_INVALID)
                    s->colors[i] = c;
            } else if (id >= rgb_zone_first && id < rgb_zone_first + 4) {
                set_dropdown(GetDlgItem(h, zone), id - rgb_zone_first);
                retarget_rgb(h, *s);
            }
            rgb_fields(h, *s);
            set_palette_color(GetDlgItem(h, swatch), s->colors[color_index(h)]);
            if (id == rgb_enable) {
                bool active = toggle_value(GetDlgItem(h, rgb_enable));
                EnableWindow(GetDlgItem(h, rgb_effect), active);
                EnableWindow(GetDlgItem(h, rgb_brightness), active);
                EnableWindow(GetDlgItem(h, picker), active);
                EnableWindow(GetDlgItem(h, rgb_lateral), active);
                if (!active)
                    s->color_panel.close();
            }
        } else if constexpr (K == Kind::Lists) {
            if (id == all)
                s->selection.toggle_all();
            else if (id == check1 || id == check2)
                s->selection.toggle(id - check1);
            else if (id == expand1 || id == expand2)
                s->selection.toggle_expanded(id - expand1);
        } else if constexpr (K == Kind::Desktop) {
            if (id == show_osd) {
                int i = std::clamp(chosen(h, osd), 0, int(osd_state_count) - 1);
                s->toast.show_osd(h, static_cast<OsdState>(i), 85, 1500);
            } else if (id == text_osd)
                s->toast.show(h, L"GDIEngine · OSD de texto", 1500);
            else if (id == tray_add) {
                s->tray_active = s->tray.add(h, 1, tray_callback,
                                             LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101)),
                                             L"GDIStudio · prueba");
                say(h, s->tray_active ? L"Icono añadido" : L"No se pudo añadir el icono");
            } else if (id == tray_notice)
                say(h, s->tray.notify(L"GDIStudio", L"Notificación de prueba")
                           ? L"Notificación solicitada a Windows"
                           : L"Añada primero el icono");
            else if (id == tray_remove) {
                s->tray.remove();
                s->tray_active = false;
                say(h, L"Icono retirado");
            } else if (id == custom_notice || id == notice_second) {
                FloatingNoticeConfig cfg;
                cfg.title = L"GDIStudio";
                cfg.message = id == custom_notice ? L"Notificación propia con progreso simulado"
                                                  : L"Segunda notificación de ejemplo";
                cfg.kind = id == custom_notice ? NoticeKind::Info : NoticeKind::Success;
                cfg.duration_ms = id == custom_notice ? 0 : 6000;
                cfg.progress = id == custom_notice ? slider_value(GetDlgItem(h, notice_progress)) : -1;
                cfg.slot = id == custom_notice ? 0 : 1;
                (id == custom_notice ? s->notice : s->second_notice).show(h, cfg);
            } else if (id == frame_id) {
                if (!s->frame || !IsWindow(s->frame->hwnd))
                    s->frame = studio::frame(GetAncestor(h, GA_ROOT));
                if (s->frame)
                    ShowWindow(s->frame->hwnd, SW_SHOWNORMAL);
            }
        } else if constexpr (K == Kind::Actions) {
            if (id == universal_preview) {
                s->action_selected = !s->action_selected;
                SendMessageW(h, WM_COMMAND, MAKEWPARAM(universal_mode, CBN_SELCHANGE),
                             reinterpret_cast<LPARAM>(GetDlgItem(h, universal_mode)));
            } else if (id == disable) {
                s->disabled = toggle_value(GetDlgItem(h, disable));
                for (int i = 0; i < 12; ++i)
                    EnableWindow(GetDlgItem(h, action_first + i), !s->disabled);
            } else if (id >= action_first && id < action_first + 12) {
                auto a = static_cast<Action>(id - action_first);
                say(h, action_spec(a).label);
                DialogKind k = a == Action::Delete                   ? DialogKind::Error
                               : a == Action::Yes || a == Action::No ? DialogKind::Confirmation
                                                                     : DialogKind::Information;
                DialogConfig cfg{action_spec(a).label, L"GDIStudio", L"Demostración sin efectos externos", k};
                if (a == Action::Delete)
                    show_standalone_dialog(cfg, inherited_dark(h).value_or(false));
                else
                    show_dialog(GetAncestor(h, GA_ROOT), cfg);
            }
        }
        refresh(h);
        return 0;
    }
    case WM_LBUTTONUP:
        if constexpr (K == Kind::Rgb) {
            POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            auto r = rect(h, 12, 154, 690, 132);
            if (PtInRect(&r, p)) {
                int i =
                    std::clamp(static_cast<int>((p.x - r.left) * 4 / std::max(1L, r.right - r.left)), 0, 3);
                set_dropdown(GetDlgItem(h, zone), i);
                retarget_rgb(h, *s);
                rgb_buttons(h, *s);
                set_palette_color(GetDlgItem(h, swatch), s->colors[i]);
                refresh(h);
            }
        } else if constexpr (K == Kind::Lists) {
            POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            if (PtInRect(&s->list_head, p))
                s->selection.toggle_all();
            else
                for (int i = 0; i < 2; ++i)
                    if (PtInRect(&s->list_rows[i], p)) {
                        if (p.x >= s->list_rows[i].right - scale(40, dpi(h)))
                            s->selection.toggle_expanded(i);
                        else
                            s->selection.toggle(i);
                        break;
                    }
            refresh(h);
        }
        return 0;
    case WM_DESTROY:
        s->color_panel.close();
        s->toast.close();
        s->notice.close();
        s->second_notice.close();
        s->tray.remove();
        s->tray_active = false;
        s->frame.reset();
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}

namespace studio {
PagePtr cards(HWND h) {
    return make_page<State>(h, L"GDI.Studio.Cards", proc<Kind::Cards>, L"Tarjetas");
}

PagePtr rgb(HWND h) {
    return make_page<State>(h, L"GDI.Studio.Rgb", proc<Kind::Rgb>, L"Iluminación RGB");
}

PagePtr lists(HWND h) {
    return make_page<State>(h, L"GDI.Studio.Lists", proc<Kind::Lists>, L"Listas");
}

PagePtr desktop(HWND h) {
    return make_page<State>(h, L"GDI.Studio.Desktop", proc<Kind::Desktop>, L"OSD y bandeja");
}

PagePtr actions(HWND h) {
    return make_page<State>(h, L"GDI.Studio.Actions", proc<Kind::Actions>, L"Acciones y diálogos");
}

PagePtr telemetry(HWND h) {
    return make_page<State>(h, L"GDI.Studio.Telemetry", proc<Kind::Telemetry>, L"Telemetría gráfica");
}
}
