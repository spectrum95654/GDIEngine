#pragma once
#include "GDIUI.hpp"
#include "GDISmoothControls.hpp"
#include "GDIActionGeometry.hpp"

namespace gdi_engine::detail {
inline void paint_check(HDC dc, int x, int y, int size, COLORREF ink, COLORREF paper) noexcept {
    cached_geometry(dc, x, y, size, {IconFamily::UiDetail, 9}, ink, paper, [](GlyphCanvas &c) {
        action_geometry::action_glyph<action_geometry::ActionIcon::Check>(c);
    });
}

inline void paint_selection_box(HDC dc, int x, int y, int size, int state, const Theme &t, COLORREF bg,
                                bool enabled = true, bool circular = false, bool focused = false) noexcept {
    if (size <= 0)
        return;
    const bool on = state != 0;
    auto face = on ? (enabled ? t.accent : t.muted) : t.surface;
    auto border = focused ? (on ? t.text : t.accent) : (on ? face : t.border);
    auto mark = t.selected_text == CLR_INVALID ? RGB(255, 255, 255) : t.selected_text;
    if (smooth_controls::checkbox_state(dc, x, y, size, state, bg, face, border, mark, circular,
                                        focused ? 2 : 1))
        return;
    rounded(dc, {x, y, x + size, y + size}, std::max(2, size / 2), face, border);
    if (state == 1)
        paint_check(dc, x + size / 2, y + size / 2, std::max(1, size - 4), mark, face);
    else if (state == 2)
        fill(dc, {x + size / 4, y + size / 2 - 1, x + size - size / 4, y + size / 2 + 1}, mark);
}
}
