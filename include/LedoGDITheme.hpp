#pragma once
#include "LedoGDIUI.hpp"
#include <optional>
namespace ledo_gdi {
// UI thread only. One mode per independent top-level owner tree; no global registry.
// Without a scope, explicitly supplied control palettes remain unchanged.
std::optional<bool> inherited_dark(HWND window) noexcept;
UINT ledo_gdi_theme_changed() noexcept;
bool set_window_theme(HWND window,bool dark) noexcept;
constexpr Theme window_theme(bool dark) noexcept {
 return dark?Theme{RGB(25,25,25),RGB(37,37,37),RGB(75,75,75),RGB(238,238,238),RGB(170,170,170),RGB(81,168,237),RGB(36,51,68),RGB(42,42,42)}:
 Theme{RGB(245,245,245),RGB(255,255,255),RGB(204,204,204),RGB(37,37,37),RGB(105,105,105),RGB(0,120,215),RGB(225,239,252),RGB(245,245,245)};
}
Theme effective_window_theme(bool dark) noexcept;
// Host paints its own application content in response to ledo_gdi_theme_changed().
}
namespace ledo_gdi {
// Compatibility wrapper, requires optional action_buttons module.
void paint_dialog_button(const DRAWITEMSTRUCT& item,const Theme& theme,HFONT font,bool primary) noexcept;
}
