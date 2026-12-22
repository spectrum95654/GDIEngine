#include "GDIWidgets.hpp"
#include "GDIPopup.hpp"
#include "GDICaptionGlyph.hpp"
#include "GDIPredator.hpp"
#include "GDIOsd.hpp"
#include "PredatorGeometry.hpp"
#include "GDIHistory.hpp"
#include "GDIColorPaletteModel.hpp"
#include <commctrl.h>

namespace gdi_engine {
namespace ps = predator_style;

void draw_history_menu_button(const DRAWITEMSTRUCT &d) {
    auto r = d.rcItem;
    const auto dpi = window_dpi(d.hwndItem);
    auto t = control_theme_for_window(d.hwndItem);
    auto focused = keyboard_focus_visible(d);
    auto colors = control_colors(t, {(d.itemState & ODS_DISABLED) != 0, (d.itemState & ODS_HOTLIGHT) != 0,
                                     (d.itemState & ODS_SELECTED) != 0, focused, false});
    paint_focus_frame(d.hDC, r, dpi, scale(7, dpi), t, colors.paper, colors.border, focused);
    const int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
    draw_predator(d.hDC, cx - scale(5, dpi), cy, scale(18, dpi), PredatorGlyph::ExtraClock, colors.ink,
                  colors.paper);
    draw_predator(d.hDC, cx + scale(10, dpi), cy, scale(10, dpi), PredatorGlyph::ExtraChevronDown, colors.ink,
                  colors.paper);
}

int history_menu(HWND button, unsigned range, bool close_on_blur) {
    if (!button)
        return 0;
    const wchar_t *labels[] = {L"30 segundos", L"1 min",  L"2 min",  L"5 min",
                               L"10 min",      L"15 min", L"30 min", L"1 hora"};
    PopupItem rows[10]{};
    for (unsigned i = 0; i < 8; ++i)
        rows[i] = {i + 1, labels[i], true, range == history_ranges[i]};
    rows[9] = {100, L"Cerrar al perder el foco", true, close_on_blur};
    auto cmd = popup_menu(button, rows, 10, true);
    return cmd == 100 ? -1 : cmd >= 1 && cmd <= 8 ? static_cast<int>(history_ranges[cmd - 1]) : 0;
}

void draw_close_button(const DRAWITEMSTRUCT &d, bool hovered) {
    auto r = d.rcItem;
    const bool pressed = (d.itemState & ODS_SELECTED) != 0;
    const bool hot = pressed || hovered;
    const auto paper = pressed ? RGB(249, 201, 205) : hot ? RGB(253, 232, 234) : RGB(255, 255, 255);
    const auto ink = hot ? RGB(209, 52, 56) : ps::fg;
    ps::fill(d.hDC, r, ps::bg);
    InflateRect(&r, -ps::scale(d.hwndItem, 5), -ps::scale(d.hwndItem, 1));
    ps::rounded(d.hDC, r, ps::scale(d.hwndItem, 16), paper, hot ? ink : RGB(204, 204, 204));
    {
        detail::cached_geometry(d.hDC, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                                ps::scale(d.hwndItem, 24), {detail::IconFamily::Caption, 10, 48, 3}, ink,
                                paper, [](GlyphCanvas &c) { caption_close_glyph(c, 12, 48); });
    }
    if (keyboard_focus_visible(d))
        paint_focus_outline(d.hDC, r, window_dpi(d.hwndItem), ps::outline);
}

void draw_color_swatch(const DRAWITEMSTRUCT &d, COLORREF color, bool selected, const wchar_t *label) {
    const auto dpi = window_dpi(d.hwndItem);
    auto t = control_theme_for_window(d.hwndItem);
    ActionLayout layout;
    layout.radius = 6;
    auto font = reinterpret_cast<HFONT>(SendMessageW(d.hwndItem, WM_GETFONT, 0, 0));
    paint_colored_button(d.hDC, d.rcItem, dpi, t, font, label, layout, color, ColorButtonStyle::Full,
                         {(d.itemState & ODS_DISABLED) != 0, (d.itemState & ODS_HOTLIGHT) != 0,
                          (d.itemState & ODS_SELECTED) != 0, keyboard_focus_visible(d), selected});
}

void draw_rgb_preview(HDC dc, RECT rc, const std::array<COLORREF, 4> &colors, int selected) {
    if (!dc || rc.right <= rc.left || rc.bottom <= rc.top)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    ps::rounded(dc, rc, 6, RGB(34, 34, 34), RGB(85, 85, 85));
    const int width = (std::min)(static_cast<int>(rc.right - rc.left),
                                 MulDiv(static_cast<int>(rc.bottom - rc.top), 586, 116));
    const int height = MulDiv(width, 116, 586);
    if (width <= 0 || height <= 0)
        return;
    SetMapMode(dc, MM_ANISOTROPIC);
    SetWindowExtEx(dc, 586, 116, nullptr);
    SetViewportExtEx(dc, width, height, nullptr);
    POINT origin{};
    GetViewportOrgEx(dc, &origin);
    SetViewportOrgEx(dc, origin.x + (rc.left + rc.right - width) / 2,
                     origin.y + (rc.top + rc.bottom - height) / 2, nullptr);
    for (int i = 0; i < 4; ++i) {
        RECT z{7 + i * 143, 7, 147 + i * 143, 109};
        ps::rounded(dc, z, 3, colors[i], i == selected ? RGB(87, 170, 255) : RGB(85, 85, 85));
    }
    SelectObject(dc, GetStockObject(DC_PEN));
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    SetDCPenColor(dc, RGB(105, 105, 105));
    for (int row = 0; row < 5; ++row) {
        int y = 12 + 19 * row;
        int start = 12 + (row == 1 ? 4 : row == 2 ? 7 : row == 3 ? 11 : 0);
        int n = row == 4 ? 4 : 14;
        for (int k = 0; k < n; ++k) {
            int x = start + k * 29;
            RoundRect(dc, x, y, x + 25, y + 15, 3, 3);
        }
        if (row == 4) {
            RoundRect(dc, 132, y, 307, y + 15, 3, 3);
            for (int x : {313, 342, 371, 400})
                RoundRect(dc, x, y, x + 25, y + 15, 3, 3);
        }
        for (int k = 0; k < 4; ++k) {
            int x = 444 + k * 31;
            RoundRect(dc, x, y, x + 26, y + 15, 3, 3);
        }
    }
}

HBITMAP create_menu_bitmap(PredatorGlyph glyph, int size, COLORREF ink, COLORREF paper) {
    if (size <= 0 || size > 256)
        return nullptr;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = size;
    bi.bmiHeader.biHeight = -size;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = nullptr;
    auto dc = CreateCompatibleDC(nullptr);
    if (!dc)
        return nullptr;
    GdiOwner<HBITMAP> bitmap(CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0));
    if (!bitmap || !bits) {
        DeleteDC(dc);
        return nullptr;
    }
    auto old = SelectObject(dc, bitmap.get());
    if (!old || old == HGDI_ERROR) {
        DeleteDC(dc);
        return nullptr;
    }
    fill(dc, {0, 0, size, size}, paper);
    draw_predator(dc, size / 2, size / 2, size, glyph, ink, paper);
    GdiFlush();
    SelectObject(dc, old);
    DeleteDC(dc);
    return bitmap.release();
}

void draw_osd_surface(HDC dc, RECT r, unsigned dpi, int state) {
    // Legacy painter callback has no owner/theme parameter. Preserve its dark default.
    if (state >= 0 && state < 13)
        paint_osd(dc, r, dpi, static_cast<OsdState>(state), 0, true);
}

namespace {
struct TileIcon {
    int index;
    bool profile;
};

void tile_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, const void *context) noexcept {
    const auto &data = *static_cast<const TileIcon *>(context);
    int n = r.right - r.left;
    int x = r.left + n / 2, y = r.top + n / 2;
    if (data.profile)
        ps::profile_icon(dc, x, y, n, data.index, ink, paper);
    else if (data.index == 5)
        draw_predator(dc, x, y, n, PredatorGlyph::CoolingThermal, ink, paper);
    else
        ps::module_icon(dc, x, y, n, data.index, ink, paper);
}

void tile(const DRAWITEMSTRUCT &d, int index, bool active, bool profile) {
    auto dpi = window_dpi(d.hwndItem);
    auto dark = inherited_dark(d.hwndItem).value_or(false);
    auto t = effective_window_theme(dark);
    if (t.selected_text == CLR_INVALID) {
        t.surface = dark ? RGB(32, 32, 32) : RGB(255, 255, 255);
        t.border = dark ? RGB(65, 65, 65) : RGB(213, 213, 213);
        t.text = dark ? RGB(229, 229, 229) : RGB(32, 32, 32);
        t.accent = dark ? RGB(96, 184, 244) : RGB(0, 120, 212);
        t.selected = dark ? RGB(23, 59, 84) : RGB(225, 240, 252);
        t.disabled = dark ? RGB(41, 41, 41) : RGB(244, 244, 244);
        t.muted = dark ? RGB(102, 102, 102) : RGB(170, 170, 170);
    }
    wchar_t text[128]{};
    GetWindowTextW(d.hwndItem, text, 128);
    TileIcon icon{index, profile};
    CardData card;
    card.title = text;
    card.context = &icon;
    card.contextual_icon = tile_icon;
    card.original_tile = true;
    card.icon_size = profile ? 34 : 40;
    card.state.disabled = (d.itemState & ODS_DISABLED) != 0;
    card.state.focused = keyboard_focus_visible(d);
    card.state.selected = active;
    card.state.hot = (d.itemState & ODS_HOTLIGHT) != 0;
    card.state.pressed = (d.itemState & ODS_SELECTED) != 0;
    paint_card(d.hDC, d.rcItem, dpi, t, reinterpret_cast<HFONT>(SendMessageW(d.hwndItem, WM_GETFONT, 0, 0)),
               nullptr, card);
}
}

void draw_profile_tile(const DRAWITEMSTRUCT &d, int profile, bool active) {
    if (profile >= 0 && profile < 5)
        tile(d, profile, active, true);
}

void draw_module_tile(const DRAWITEMSTRUCT &d, int module, bool active) {
    if (module >= 0 && module < 6) {
        tile(d, module, active, false);
        return;
    }
    if (module != 6)
        return;
    wchar_t text[128]{};
    GetWindowTextW(d.hwndItem, text, 128);
    CardData card;
    card.title = text;
    card.original_tile = true;
    card.icon_size = 40;
    card.state.selected = active;
    card.state.focused = keyboard_focus_visible(d);
    card.state.disabled = (d.itemState & ODS_DISABLED) != 0;
    card.state.hot = (d.itemState & ODS_HOTLIGHT) != 0;
    card.state.pressed = (d.itemState & ODS_SELECTED) != 0;
    card.contextual_icon = [](HDC dc, RECT r, COLORREF ink, COLORREF paper, const void *) noexcept {
        draw(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
             (std::min)(r.right - r.left, r.bottom - r.top), Glyph::Activity, ink, paper);
    };
    paint_card(d.hDC, d.rcItem, window_dpi(d.hwndItem), control_theme_for_window(d.hwndItem),
               reinterpret_cast<HFONT>(SendMessageW(d.hwndItem, WM_GETFONT, 0, 0)), nullptr, card);
}

void paint_hardware_summary(HDC dc, RECT bounds, unsigned dpi, const Theme &t, HFONT font,
                            const HardwareSummaryData &a) noexcept {
    if (!dc || bounds.right <= bounds.left || bounds.bottom <= bounds.top)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, bounds.left, bounds.top, bounds.right, bounds.bottom);
    auto px = [dpi](int n) { return scale(n, dpi); };
    auto x = [&](int n) { return bounds.left + px(n); };
    auto y = [&](int n) { return bounds.top + px(n); };
    paint_rounded_frame(dc, bounds, px(4), t.background, t.surface, t.border);
    DrawContext c(dc, dpi, t);
    auto tx = [&](int l, int top, int w, int ht, const wchar_t *text, COLORREF color, UINT flags = DT_LEFT) {
        c.text({x(l), y(top), x(l + w), y(top + ht)}, text ? text : L"—", font, color,
               flags | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    };
    auto glyph = [&](int l, int top, Glyph g) { draw(dc, x(l), y(top), px(16), g, t.text, t.surface); };
    glyph(16, 15, Glyph::System);
    tx(28, 0, 520, 30, a.model, t.text);
    draw_predator(dc, x(570), y(15), px(16),
                  a.expanded ? PredatorGlyph::ExtraChevronUp : PredatorGlyph::ExtraChevronDown, t.text,
                  t.surface);
    if (!a.expanded)
        return;
    draw_predator(dc, x(25), y(55), px(34), PredatorGlyph::PowerCpu, t.text, t.surface);
    tx(50, 30, 426, 20, a.cpu, t.text);
    tx(50, 50, 520, 20, a.topology, t.muted);
    tx(50, 70, 290, 20, a.cache, t.text);
    tx(345, 70, 226, 20, a.frequency, t.text, DT_RIGHT);
    if (a.performance_cores && a.efficiency_cores && a.cores && a.cores <= 64) {
        for (unsigned i = 0; i < a.cores; ++i) {
            int left = 50 + static_cast<int>(i * 520 / a.cores),
                right = 50 + static_cast<int>((i + 1) * 520 / a.cores) - 3;
            fill(dc, {x(left), y(94), x(right), y(104)},
                 i < a.performance_cores ? t.accent : thermal_curve_palette.system);
        }
    }
    for (unsigned i = 0; i < a.cells.size(); ++i) {
        const int l = i % 2 ? 299 : 8, top = 112 + 36 * static_cast<int>(i / 2);
        const auto &z = a.cells[i];
        if (!z.title)
            continue;
        glyph(l + 8, top + 17, z.glyph);
        tx(l + 22, top, 258, 16, z.title, t.muted);
        tx(l + 22, top + 16, 258, 16, z.value, t.text);
    }
}

void draw_rgb_aux_preview(HDC dc, RECT rc, unsigned dpi, int device, COLORREF color) {
    if (!dc || device < 1 || device > 2)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    ps::rounded(dc, rc, scale(6, dpi), RGB(34, 34, 34), RGB(85, 85, 85));
    int width = std::min(static_cast<int>(rc.right - rc.left), MulDiv(rc.bottom - rc.top, 586, 116));
    int height = MulDiv(width, 116, 586);
    if (width <= 0 || height <= 0)
        return;
    int cx = (rc.left + rc.right) / 2, cy = (rc.top + rc.bottom) / 2;
    auto point = [&](int x, int y) {
        return POINT{cx - width / 2 + MulDiv(x, width, 586), cy - height / 2 + MulDiv(y, height, 116)};
    };
    auto a = point(device == 1 ? 245 : 185, device == 1 ? 10 : 7),
         b = point(device == 1 ? 341 : 401, device == 1 ? 106 : 109);
    ps::rounded(dc, {a.x, a.y, b.x, b.y}, scale(12, dpi), RGB(24, 24, 24), RGB(85, 85, 85));
    int n = std::min(scale(76, dpi), static_cast<int>(rc.bottom - rc.top) * 2 / 3);
    if (device == 2)
        ps::emblem(dc, cx, cy, n, color, RGB(24, 24, 24));
    else
        ps::rgb_device_icon(dc, cx, cy, n, device, color, RGB(24, 24, 24));
}
}
