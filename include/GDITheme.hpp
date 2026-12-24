#pragma once
#include "GDIUI.hpp"
#include <optional>

namespace gdi_engine {
// UI thread only. One mode per independent top-level owner tree; no global registry.
// Without a scope, explicitly supplied control palettes remain unchanged.
std::optional<bool> inherited_dark(HWND window) noexcept;
UINT gdi_engine_theme_changed() noexcept;
bool set_window_theme(HWND window, bool dark) noexcept;

constexpr Theme window_theme(bool dark) noexcept {
    return dark ? Theme{RGB(25, 25, 25),    RGB(37, 37, 37),   RGB(75, 75, 75), RGB(238, 238, 238),
                        RGB(170, 170, 170), RGB(81, 168, 237), RGB(36, 51, 68), RGB(42, 42, 42)}
                : Theme{RGB(245, 245, 245), RGB(255, 255, 255), RGB(204, 204, 204), RGB(37, 37, 37),
                        RGB(105, 105, 105), RGB(0, 120, 215),   RGB(225, 239, 252), RGB(245, 245, 245)};
}

Theme effective_window_theme(bool dark) noexcept;
Theme theme_for_window(HWND h) noexcept;
// Scoped palette overrides are copied into the root HWND properties. No allocation,
// registry watcher or global theme. Explicit palettes still take precedence.
bool set_window_palette(HWND, const Theme &) noexcept;
bool clear_window_palette(HWND) noexcept;
bool has_window_palette(HWND) noexcept;

// Reusable palette and dimensions for application layouts. Existing defaults
// remain unchanged; hosts apply these metrics to their own optional layouts.
struct ThemeTokens {
    Theme palette = light_theme();
    VisualMetrics metrics = standard_visual_metrics;
};

inline ThemeTokens theme_tokens_for_window(HWND h) noexcept {
    return {theme_for_window(h), standard_visual_metrics};
}

// Call on WM_SETTINGCHANGE/WM_THEMECHANGED or initialisation, not on a timer.
bool system_prefers_dark() noexcept;
bool sync_system_theme(HWND) noexcept;
// Solid background of a container, independent from child control faces.
// Pass CLR_INVALID to remove the override. UI thread only. Nested containers
// inherit the nearest explicit background. Host must paint this same color.
bool set_container_background(HWND container, COLORREF color) noexcept;
COLORREF control_background(HWND control, COLORREF fallback) noexcept;

inline Theme control_theme_for_window(HWND h) noexcept {
    auto t = theme_for_window(h);
    t.background = control_background(h, t.background);
    return t;
}

// Host paints its own application content in response to gdi_engine_theme_changed().
}
