#pragma once
#include "GDITheme.hpp"
#include "GDIOsdModel.hpp"
#include "GDIProfileGeometry.hpp"
#include "detail/GDITechnicalGeometry.hpp"
#include <cwchar>

namespace gdi_engine {
// Single OSD painter, also used by the legacy Predator adapter and Studio.
// Header-only so consumers of either optional module do not acquire a new
// module dependency. All original paths remain in their own geometry catalogue.
inline void paint_osd(HDC dc, RECT r, unsigned dpi, OsdState state, int percent, bool dark,
                      const wchar_t *subtitle_override = nullptr) noexcept {
    if (!dc || !valid_osd_value(state, percent) || r.right <= r.left || r.bottom <= r.top ||
        !RectVisible(dc, &r))
        return;
    const auto t = effective_window_theme(dark);
    // At normal size one unit is one DIP. Also support smaller, clipped thumbnails.
    const int extent = std::min(int(r.right - r.left), int(r.bottom - r.top));
    const int size = std::min(extent, scale(osd_width, dpi));
    if (size <= 0)
        return;
    auto p = [&](int n) { return MulDiv(n, size, osd_width); };
    const int cx = (r.left + r.right) / 2, top = (r.top + r.bottom - size) / 2;
    paint_rounded_frame(dc, r, std::max(1, p(osd_radius)), t.background, t.surface, t.border);
    const int cy = top + p(osd_icon_center_y);
    if (osd_uses_predator_geometry(state)) {
        const int n = p(osd_original_icon_size);
        if (n > 0)
            detail::cached_geometry(dc, cx, cy, n,
                                    {detail::IconFamily::Osd, static_cast<unsigned>(state),
                                     predator_geometry::grid, predator_geometry::stroke},
                                    t.text, t.surface, [&](GlyphCanvas &c) {
                                        if (state == OsdState::ScrollOn || state == OsdState::ScrollOff)
                                            predator_geometry::scroll_lock_osd(c,
                                                                               state == OsdState::ScrollOn);
                                        else
                                            predator_geometry::osd(c, static_cast<int>(state));
                                    });
    } else {
        const int n = p(osd_device_icon_size);
        if (n > 0) {
            GlyphCanvas c(dc, cx, cy, n, t.text, t.surface);
            if (state == OsdState::BatteryCharging)
                technical_geometry::battery_charge(c);
            else if (state == OsdState::Battery)
                technical_geometry::battery_level(c, static_cast<unsigned>(percent));
            else {
                technical_geometry::sun(c);
                if (state == OsdState::AlsOff)
                    c.line(2, 2, 22, 22);
            }
        }
    }
    const auto data = osd_presentation(state);
    wchar_t number[16]{};
    if (data.numeric)
        swprintf_s(number, 16, L"%d%%", percent);
    const auto text_dpi = static_cast<unsigned>(std::max(1, MulDiv(size, 96, osd_width)));
    // The same regular font is used for both rows, including percentages.
    GdiOwner<HFONT> font(create_font(text_dpi, osd_text_size));
    const UINT flags = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS;
    const int inset = std::max(1, p(5));
    DrawContext c(dc, text_dpi, t);
    const wchar_t *subtitle = subtitle_override ? subtitle_override : data.subtitle;
    const bool has_subtitle = *subtitle != L'\0';
    const RECT main_rect{r.left + inset, top + p(has_subtitle ? osd_main_top : osd_single_top),
                         r.right - inset, top + p(has_subtitle ? osd_main_bottom : osd_single_bottom)};
    c.text(main_rect, data.numeric ? number : data.name, font.get(), t.text, flags);
    if (has_subtitle)
        c.text({r.left + inset, top + p(osd_secondary_top), r.right - inset, top + p(osd_secondary_bottom)},
               subtitle, font.get(), t.text, flags);
}
}
