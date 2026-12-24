#include "studio.hpp"
#include "GDIChart.hpp"
#include "GDIWidgets.hpp"
#include "GDIComposite.hpp"
#include "GDIDiagnostics.hpp"
#include "GDIAccessibility.hpp"
#include "GDIList.hpp"
#include <windowsx.h>
#include <array>
#include <objbase.h>
using namespace gdi_engine;

namespace studio {
namespace {
constexpr int sw_id = 10, seg_id = 11, nav_id = 12, compact_id = 13, tag_id = 14, multi_id = 15, pass_id = 16,
              eye_id = 17, shortcut_id = 18, command_id = 19, theme_id = 20, reset_id = 21,
              diagnostic_id = 22, system_id = 23, zoom_in_id = 24, zoom_out_id = 25, pan_left_id = 26,
              pan_right_id = 27;

struct Demo {
    HWND toggle{}, segment{}, nav{}, compact{}, tags{}, multi{}, shortcut{}, command{}, theme{}, reset{},
        diagnostic{}, system{}, zoom_in{}, zoom_out{}, pan_left{}, pan_right{};
    PasswordField password;
    GdiOwner<HFONT> font;
    ChartViewport viewport{48};
    std::array<int, 48> samples{};
    std::array<unsigned char, 48> missing{};
    std::array<double, 64> heat{};
    std::size_t cursor = 48;
    int notifications = 3, breadcrumb = 2;
    std::array<NotificationItem, 3> notices{{{L"Guardado", L"Cambios aplicados.", NoticeKind::Success},
                                             {L"Información", L"Actualización disponible.", NoticeKind::Info},
                                             {L"Atención", L"Comprobación pendiente.", NoticeKind::Warning}}};
    ResourceSnapshot resources{};
    DirtyRegionSnapshot dirty{};
    double ms = 0;
    bool diagnostics = false, com = false;
    std::wstring message = L"Selecciona, arrastra o pulsa un control.";

    Demo() {
        for (int i = 0; i < 48; ++i)
            samples[i] = int(50 + 19 * std::sin(i * .27) + 8 * std::cos(i * .91));
        missing[17] = 1;
        for (int i = 0; i < 64; ++i)
            heat[i] = (std::sin(i * .29) + std::cos(i * .41) + 2) * 25;
    }

    ~Demo() {
        if (com)
            CoUninitialize();
    }
};

void icon_home(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    draw_ui_glyph(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                  std::min(r.right - r.left, r.bottom - r.top), Glyph::Home, ink, paper);
}

void icon_chart(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    draw_ui_glyph(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                  std::min(r.right - r.left, r.bottom - r.top), Glyph::BarChart, ink, paper);
}

void icon_settings(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    draw_ui_glyph(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                  std::min(r.right - r.left, r.bottom - r.top), Glyph::Wrench, ink, paper);
}

void icon_gauge(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    draw_ui_glyph(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                  std::min(r.right - r.left, r.bottom - r.top), Glyph::Gauge, ink, paper);
}

RECT logical(HWND h, int x, int y, int w, int ht) {
    auto d = window_dpi(h);
    return {scale(x, d), scale(y, d), scale(x + w, d), scale(y + ht, d)};
}

RECT area(HWND h) {
    RECT client{};
    GetClientRect(h, &client);
    auto r = logical(h, 20, 695, 760, 172);
    r.right = std::min<LONG>(r.right, client.right - scale(10, window_dpi(h)));
    return r;
}

void invalidate_box(HWND h, int x, int y, int w, int ht) {
    auto r = logical(h, x, y, w, ht);
    InvalidateRect(h, &r, FALSE);
}

void invalidate_chart(HWND h) {
    auto r = area(h);
    InvalidateRect(h, &r, FALSE);
}

void invalidate_viewport(HWND h) {
    invalidate_chart(h);
    invalidate_box(h, 445, 652, 330, 25);
}

void invalidate_cursor(HWND h, const Demo &s, std::size_t i) {
    auto b = area(h);
    const auto &v = s.viewport;
    if (b.right <= b.left || i >= s.samples.size() || i < v.first || i - v.first >= v.count || !v.count)
        return;
    auto d = window_dpi(h);
    LONG x = b.left + static_cast<LONG>(
                          v.count > 1 ? double(i - v.first) * (b.right - b.left - 1) / (v.count - 1) : 0);
    RECT line{x, b.top, x + 1, b.bottom};
    InvalidateRect(h, &line, FALSE);
    LONG w = std::min<LONG>(b.right - b.left, scale(100, d)),
         left = std::clamp<LONG>(x + scale(4, d), b.left, b.right - w);
    RECT label{left, b.top, left + w, std::min<LONG>(b.bottom, b.top + scale(24, d))};
    InvalidateRect(h, &label, FALSE);
}

void set_cursor(HWND h, Demo &s, std::size_t i) {
    if (i == s.cursor)
        return;
    invalidate_cursor(h, s, s.cursor);
    s.cursor = i;
    invalidate_cursor(h, s, i);
}

template <class Change> void change_viewport(HWND h, Demo &s, Change change) {
    const auto old = s.viewport;
    change(s.viewport);
    if (old.first != s.viewport.first || old.count != s.viewport.count || old.total != s.viewport.total) {
        s.cursor = s.samples.size();
        invalidate_viewport(h);
    } else
        set_cursor(h, s, s.samples.size());
}

void font(Demo &s, HWND h) {
    GdiOwner<HFONT> f(create_font(window_dpi(h)));
    if (!f)
        return;
    for (auto c : {s.toggle, s.segment, s.nav, s.compact, s.tags, s.multi, s.password.edit, s.password.button,
                   s.shortcut, s.command, s.theme, s.reset, s.diagnostic, s.system, s.zoom_in, s.zoom_out,
                   s.pan_left, s.pan_right})
        if (c)
            SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(f.get()), FALSE);
    s.font = std::move(f);
}

void layout(HWND h, Demo &s) {
    LiveLayoutScope live(true);
    ChildLayoutBatch batch(h);
    auto p = [&](HWND c, int x, int y, int w, int ht) {
        auto r = logical(h, x, y, w, ht);
        if (c)
            batch.set(c, r.left, r.top, r.right - r.left, r.bottom - r.top);
    };
    p(s.toggle, 20, 36, 230, 32);
    p(s.segment, 270, 36, 500, 32);
    p(s.nav, 20, 115, toggle_value(s.compact) ? 48 : 190, 105);
    p(s.compact, 20, 225, 180, 28);
    p(s.tags, 270, 115, 240, 64);
    p(s.multi, 530, 115, 240, 30);
    place_password_field(s.password, logical(h, 270, 210, 240, 30));
    p(s.shortcut, 530, 210, 240, 30);
    p(s.command, 20, 265, 185, 30);
    p(s.theme, 220, 265, 145, 30);
    p(s.reset, 370, 265, 125, 30);
    p(s.system, 510, 265, 130, 30);
    p(s.diagnostic, 645, 265, 125, 30);
    p(s.zoom_in, 20, 652, 80, 30);
    p(s.zoom_out, 110, 652, 80, 30);
    p(s.pan_left, 200, 652, 105, 30);
    p(s.pan_right, 315, 652, 105, 30);
    batch.commit();
    InvalidateRect(h, nullptr, FALSE);
}

void paint(HWND h, Demo &s, HDC dc) {
    if (!dc)
        return;
    auto d = window_dpi(h);
    auto t = theme_for_window(h);
    RECT client{};
    GetClientRect(h, &client);
    DrawContext c(dc, d, t);
    c.background(client);
    auto r = [&](int x, int y, int w, int ht) { return logical(h, x, y, w, ht); };
    auto text = [&](int x, int y, int w, const wchar_t *v, COLORREF ink = CLR_INVALID) {
        c.text(r(x, y, w, 25), v, s.font.get(), ink == CLR_INVALID ? t.text : ink);
    };
    auto title = [&](int y, const wchar_t *v) { text(20, y, 760, v, t.accent); };
    title(6, L"Componentes visuales · entradas y navegación");
    text(20, 78, 240, L"NavigationView");
    text(270, 78, 240, L"TagInput");
    text(530, 78, 240, L"MultiSelectDropdown (existente)");
    text(270, 181, 240, L"PasswordInput");
    text(530, 181, 240, L"ShortcutInput");
    text(20, 300, 760, s.message.c_str(), t.muted);
    title(335, L"Widgets de dibujo · estado, capacidad, navegación e historial");
    paint_status_badge(dc, r(20, 365, 140, 27), d, t, s.font.get(), NoticeKind::Success, L"Activo",
                       Glyph::Success);
    paint_status_badge(dc, r(170, 365, 140, 27), d, t, s.font.get(), NoticeKind::Warning, L"Advertencia",
                       Glyph::Warning);
    paint_status_badge(dc, r(320, 365, 140, 27), d, t, s.font.get(), NoticeKind::Error, L"Error",
                       Glyph::Error);
    CapacitySegment capacity[] = {{42, t.accent, L"Sistema"},
                                  {18, RGB(64, 160, 140), L"Aplicaciones"},
                                  {12, RGB(196, 145, 54), L"Archivos"}};
    paint_segmented_capacity(dc, r(20, 405, 440, 12), d, t, capacity, 3, 100);
    text(20, 420, 440, L"Sistema 42% · Aplicaciones 18% · Archivos 12% · Libre 28%", t.muted);
    BreadcrumbItem bc[] = {{L"Inicio"}, {L"Sistema"}, {L"GPU"}};
    paint_breadcrumb(dc, r(20, 449, 440, 28), d, t, s.font.get(), bc, s.breadcrumb + 1);
    TimelineItem timeline[] = {{L"18:40", L"Configuración aplicada", NoticeKind::Success},
                               {L"18:35", L"Perfil cambiado", NoticeKind::Info},
                               {L"18:30", L"Dispositivo conectado", NoticeKind::Success}};
    paint_timeline(dc, r(20, 482, 220, 120), d, t, s.font.get(), timeline, 3);
    paint_comparison_bar(dc, r(250, 486, 210, 100), d, t, s.font.get(), L"Antes", 78, L"Después", 43, 100);
    paint_rounded_frame(dc, r(480, 365, 290, 115), scale(6, d), t.background, t.background, t.border);
    paint_empty_state(dc, r(480, 365, 290, 115), d, t, s.font.get(), Glyph::FolderOpen, L"Sin resultados",
                      L"No hay datos para mostrar.");
    paint_notification_center(dc, r(480, 486, 290, 174), d, t, s.font.get(), s.notices.data(),
                              s.notifications);
    title(610, L"Gráficos avanzados · rueda para zoom, cursor para inspección");
    ChartSeriesView series{s.samples.data(), s.missing.data(), s.samples.size(), t.accent};
    auto ar = area(h);
    area_chart(dc, ar, d, t, series, 0, 100, &s.viewport);
    chart_reference(dc, ar, d, t, 85, 0, 100, RGB(196, 145, 54));
    if (s.cursor < s.samples.size())
        chart_inspection(dc, ar, d, t, s.font.get(), series, 0, 100, s.viewport, s.cursor);
    wchar_t v[120]{};
    swprintf_s(v, 120, L"Muestras: %zu–%zu de %zu", s.viewport.first + 1, s.viewport.first + s.viewport.count,
               s.viewport.total);
    text(445, 652, 330, v, t.muted);
    text(20, 870, 220, L"Circular / anillo");
    text(280, 870, 220, L"Medidor");
    text(540, 870, 230, L"Radar");
    ChartSlice slices[] = {{42, t.accent}, {18, RGB(64, 160, 140)}, {12, RGB(196, 145, 54)}, {28, t.border}};
    circular_chart(dc, r(20, 898, 240, 135), d, t, slices, 4, true);
    gauge_chart(dc, r(280, 898, 240, 135), d, t, s.font.get(), 68, 0, 100);
    double radar[] = {.82, .65, .88, .54, .75, .58};
    radar_chart(dc, r(540, 898, 230, 135), d, t, radar, 6);
    text(20, 1035, 220, L"Heatmap");
    text(280, 1035, 220, L"Barras apiladas");
    text(540, 1035, 220, L"Histograma");
    heatmap_chart(dc, r(20, 1064, 240, 130), d, t, s.heat.data(), 8, 8, 0, 100, RGB(55, 118, 175),
                  RGB(205, 85, 65));
    double bars[] = {25, 30, 20, 35, 20, 25, 40, 25, 20, 30, 40, 15, 45, 25, 25, 38, 35, 20};
    COLORREF colors[] = {t.accent, RGB(64, 160, 140), RGB(196, 145, 54)};
    stacked_chart(dc, r(280, 1064, 240, 130), d, t, bars, 6, 3, colors, 100);
    double bins[] = {8, 18, 35, 61, 92, 105, 80, 51, 26, 13, 5};
    histogram_chart(dc, r(540, 1064, 230, 130), d, t, bins, 11, 110);
    title(1210, L"Diagnóstico bajo demanda y accesibilidad");
    if (s.diagnostics) {
        swprintf_s(v, 120, L"GDI %lu · USER %lu · caché %zu bytes · tiempo de dibujo %.3f ms",
                   s.resources.gdi, s.resources.user, s.resources.icons.coverage_bytes, s.ms);
        text(20, 1242, 760, v);
        swprintf_s(v, 120, L"Región invalidada: %llu / %llu píxeles · %lu rectángulos",
                   static_cast<unsigned long long>(s.dirty.pixels),
                   static_cast<unsigned long long>(s.dirty.client_pixels), s.dirty.rectangles);
        text(20, 1270, 760, v, t.muted);
    } else
        text(20, 1242, 760, L"Pulsa Diagnóstico para consultar recursos. Sin temporizador.", t.muted);
    text(20, 1300, 760,
         L"Controles nativos: Tab, flechas y nombres accesibles. El diseñador está en otra página.", t.muted);
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<Demo *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<Demo *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE: {
        auto hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        s->com = SUCCEEDED(hr);
        const wchar_t *labels[] = {L"Inicio", L"Gráficos", L"Configuración"};
        const wchar_t *profiles[] = {L"Silencioso", L"Equilibrado", L"Turbo"};
        const wchar_t *devices[] = {L"CPU", L"GPU", L"RAM", L"SSD"};
        s->toggle = create_toggle(h, sw_id, L"Modo automático", true);
        s->segment = create_segmented(h, seg_id, profiles, 3, 1);
        s->nav = create_navigation(h, nav_id, labels, 3, 0);
        s->compact = create_toggle(h, compact_id, L"Compacto", false);
        s->tags = create_tag_input(h, tag_id);
        s->multi = create_multi_dropdown(h, multi_id, devices, 4);
        s->password = create_password_field(h, pass_id, eye_id, L"GDIEngine");
        s->shortcut = create_shortcut_input(h, shortcut_id, {'P', MOD_CONTROL | MOD_SHIFT});
        s->command = create_action_button(h, command_id, L"Paleta de comandos");
        s->theme = create_action_button(h, theme_id, L"Tema personalizado");
        s->reset = create_action_button(h, reset_id, L"Restablecer tema");
        s->system = create_action_button(h, system_id, L"Tema del sistema");
        s->diagnostic = create_action_button(h, diagnostic_id, L"Diagnóstico");
        s->zoom_in = create_action_button(h, zoom_in_id, L"Zoom +");
        s->zoom_out = create_action_button(h, zoom_out_id, L"Zoom -");
        s->pan_left = create_action_button(h, pan_left_id, L"← Desplazar");
        s->pan_right = create_action_button(h, pan_right_id, L"Desplazar →");
        for (auto c : {s->toggle, s->segment, s->nav, s->compact, s->tags, s->multi, s->password.edit,
                       s->password.button, s->shortcut, s->command, s->theme, s->reset, s->diagnostic,
                       s->system, s->zoom_in, s->zoom_out, s->pan_left, s->pan_right})
            if (!c)
                return -1;
        set_toggle_icons(s->toggle, Glyph::Success, Glyph::Pause);
        set_segment_icon(s->segment, 0, icon_home);
        set_segment_icon(s->segment, 1, icon_gauge);
        set_segment_icon(s->segment, 2, icon_chart);
        set_segment_icon(s->nav, 0, icon_home);
        set_segment_icon(s->nav, 1, icon_chart);
        set_segment_icon(s->nav, 2, icon_settings);
        tag_input_add(s->tags, L"CPU");
        tag_input_add(s->tags, L"GPU");
        multi_dropdown_set(s->multi, 0, true);
        multi_dropdown_set(s->multi, 1, true);
        set_accessible_metadata(s->shortcut, L"Atajo de teclado",
                                L"Pulsa una combinación local; Supr para borrar.");
        set_accessible_metadata(s->segment, L"Perfil de rendimiento", L"Usa las flechas para seleccionar.");
        attach_accessible_choice(s->segment, {L"Perfil de rendimiento", profiles, 3, segmented_selection,
                                              set_segmented_selection, GDI_ENGINE_SEGMENT_CHANGED});
        attach_accessible_choice(s->nav, {L"Navegación", labels, 3, segmented_selection,
                                          set_segmented_selection, GDI_ENGINE_SEGMENT_CHANGED});
        set_accessible_metadata(s->password.edit, L"Contraseña de ejemplo", L"Campo de demostración");
        font(*s, h);
        layout(h, *s);
        return 0;
    }
    case WM_SIZE:
        layout(h, *s);
        return 0;
    case WM_DPICHANGED_AFTERPARENT:
        font(*s, h);
        layout(h, *s);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        if (s->diagnostics)
            s->dirty = inspect_dirty_region(h);
        PaintScope p(h);
        PaintMeasurement timer;
        paint_frame(h, p.dc(), [&](HDC dc) { paint(h, *s, dc); });
        if (s->diagnostics)
            s->ms = timer.elapsed_ms();
        return 0;
    }
    case WM_MOUSEMOVE: {
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        auto b = area(h);
        auto i = PtInRect(&b, p) ? s->viewport.sample(p.x - b.left, b.right - b.left) : s->samples.size();
        if (i != s->cursor) {
            set_cursor(h, *s, i);
            TRACKMOUSEEVENT tr{sizeof(tr), TME_LEAVE, h, 0};
            TrackMouseEvent(&tr);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        set_cursor(h, *s, s->samples.size());
        return 0;
    case WM_LBUTTONDOWN: {
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        auto b = area(h);
        if (PtInRect(&b, p))
            SetFocus(h);
        auto n = notification_hit(logical(h, 480, 486, 290, 174), window_dpi(h), s->notifications, p);
        if (n >= 0 && s->notifications) {
            for (int i = n; i + 1 < s->notifications; ++i)
                s->notices[i] = s->notices[i + 1];
            --s->notifications;
            invalidate_box(h, 480, 486, 290, 174);
        }
        if (p.y >= scale(449, window_dpi(h)) && p.y < scale(477, window_dpi(h))) {
            auto dc = GetDC(h);
            BreadcrumbItem bc[] = {{L"Inicio"}, {L"Sistema"}, {L"GPU"}};
            int i = breadcrumb_hit(dc, logical(h, 20, 449, 440, 28), window_dpi(h), s->font.get(), bc,
                                   s->breadcrumb + 1, p);
            if (dc)
                ReleaseDC(h, dc);
            if (i >= 0) {
                s->breadcrumb = i;
                invalidate_box(h, 20, 449, 440, 28);
            }
        }
        return 0;
    }
    case WM_MOUSEWHEEL: {
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ScreenToClient(h, &p);
        auto b = area(h);
        if (PtInRect(&b, p)) {
            change_viewport(h, *s, [&](ChartViewport &v) {
                v.zoom(GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1.25 : .8, v.sample(p.x - b.left, b.right - b.left));
            });
            return 0;
        }
        break;
    }
    case WM_COMMAND: {
        int id = LOWORD(w), code = HIWORD(w);
        if (id == seg_id && code == GDI_ENGINE_SEGMENT_CHANGED) {
            s->message = L"Perfil seleccionado: " + std::to_wstring(segmented_selection(s->segment) + 1);
            accessible_value_changed(s->segment);
        } else if (id == nav_id && code == GDI_ENGINE_SEGMENT_CHANGED) {
            s->message = L"Página de navegación: " + std::to_wstring(segmented_selection(s->nav) + 1);
            accessible_value_changed(s->nav);
        } else if (id == tag_id && code == GDI_ENGINE_TAGS_CHANGED) {
            std::vector<std::wstring> tags;
            if (tag_input_values(s->tags, tags))
                s->message = std::to_wstring(tags.size()) + L" etiquetas";
        } else if (id == shortcut_id && code == GDI_ENGINE_SHORTCUT_CHANGED)
            s->message = L"Atajo actualizado.";
        else if (code == BN_CLICKED) {
            if (id == compact_id) {
                set_navigation_compact(s->nav, toggle_value(s->compact));
                layout(h, *s);
            } else if (id == eye_id)
                toggle_password_field(s->password);
            else if (id == theme_id) {
                auto t = window_theme(inherited_dark(h).value_or(false));
                t.accent = RGB(45, 151, 111);
                t.selected = mix_color(t.surface, t.accent, 22);
                set_window_palette(h, t);
            } else if (id == reset_id)
                clear_window_palette(h);
            else if (id == system_id) {
                clear_window_palette(h);
                sync_system_theme(h);
            } else if (id == diagnostic_id) {
                s->diagnostics = true;
                s->resources = resource_snapshot();
                s->message = L"Diagnóstico actualizado bajo demanda.";
            } else if (id == command_id) {
                CommandEntry commands[] = {{1, L"Restablecer tema"},
                                           {2, L"Tema personalizado"},
                                           {3, L"Reiniciar zoom"},
                                           {4, L"Mostrar diagnóstico"}};
                auto result = show_command_palette(s->command, commands, 4);
                if (result == 1)
                    clear_window_palette(h);
                if (result == 2)
                    SendMessageW(h, WM_COMMAND, MAKEWPARAM(theme_id, BN_CLICKED), 0);
                if (result == 3) {
                    change_viewport(h, *s, [&](ChartViewport &v) { v.reset(s->samples.size()); });
                }
                if (result == 4)
                    SendMessageW(h, WM_COMMAND, MAKEWPARAM(diagnostic_id, BN_CLICKED), 0);
            } else if (id == zoom_in_id || id == zoom_out_id) {
                change_viewport(h, *s, [&](ChartViewport &v) {
                    v.zoom(id == zoom_in_id ? 1.25 : .8, v.first + v.count / 2);
                });
            } else if (id == pan_left_id || id == pan_right_id) {
                change_viewport(h, *s, [&](ChartViewport &v) { v.pan(id == pan_left_id ? -3 : 3); });
            }
        }
        if (id == seg_id || id == nav_id || id == tag_id || id == shortcut_id || id == diagnostic_id)
            invalidate_box(h, 20, 300, 760, 25);
        if (id == diagnostic_id)
            invalidate_box(h, 20, 1242, 760, 53);
        return 0;
    }
    default:
        if (m == gdi_engine_theme_changed()) {
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

PagePtr next_generation(HWND parent) {
    return make_page<Demo>(parent, L"GDI.Studio.NextGeneration", proc, L"Componentes v0.9");
}
}
