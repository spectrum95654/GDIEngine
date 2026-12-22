#pragma once
#include "GDIUI.hpp"
#include "GDIColorPaletteModel.hpp"

namespace gdi_engine {
// One child HWND for all swatches. Colors are copied, maximum 4096 entries.
// BN_CLICKED on the parent indicates a committed color; programmatic changes are silent.
HWND create_color_palette(HWND parent, int id, const COLORREF *colors, int count,
                          ColorPaletteStyle style = {}) noexcept;
bool set_palette_color(HWND palette, COLORREF color) noexcept;
COLORREF palette_color(HWND palette) noexcept;
}
