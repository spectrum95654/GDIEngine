#pragma once

namespace gdi_engine {
struct VisualMetrics {
    int control_height = 32, button_radius = 8, icon_size = 16, text_size = 12, small_text_size = 12, gap = 6;
};

inline constexpr VisualMetrics standard_visual_metrics{};
inline constexpr int icon_sizes[] = {12, 16, 20, 24, 32, 40, 48};
inline constexpr int font_secondary = standard_visual_metrics.text_size, font_title = 14, font_value = 22,
                     font_credit = 11, font_battery_value = 20;
inline constexpr int font_regular_weight = 400;
inline constexpr int popup_radius = standard_visual_metrics.button_radius, popup_border = 1,
                     popup_padding = 4;
inline constexpr unsigned popup_border_contrast = 28; // blend toward theme text, except in high contrast
inline constexpr int switch_width = 40, switch_height = 20;
inline constexpr int menu_row_height = 20;
inline constexpr int dropdown_row_height = menu_row_height, dropdown_anchor_height = 27,
                     popup_menu_row_height = menu_row_height;
inline constexpr wchar_t default_font_face[] = L"Segoe UI";

constexpr int centered_inset(int outer, int inner) noexcept {
    return outer > inner ? (outer - inner) / 2 : 0;
}

struct SliderStyle {
    bool filled = true;
    bool on_surface = false;
};

}
