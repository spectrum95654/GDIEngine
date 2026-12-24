#pragma once
#include "GDILayout.hpp"
#include <array>

namespace gdi_engine {
// Original 586 x 96 logical composition. Scale to the supplied rectangle;
// caller chooses fonts for DPI. Narrow rectangles truncate text, never overlap slots.
inline constexpr int active_card_width = 586, active_card_height = 96;
enum class ActiveCardSlot : unsigned { Primary, Source, Level, Metric0, Metric1, Metric2 };

struct ActiveCardLayout {
    Box primary_icon, primary_text, secondary_text, source_icon, source_text, level_icon, level_text, divider;
    std::array<Box, 3> metric_icons{}, metric_labels{}, metric_values{};
};

constexpr ActiveCardLayout active_card_layout(int width, int height, unsigned dpi) noexcept {
    ActiveCardLayout out{};
    if (width <= 0 || height <= 0)
        return out;
    auto x = [width](int n) { return static_cast<int>((static_cast<std::int64_t>(width) * n + 293) / 586); };
    auto y = [height](int n) { return static_cast<int>((static_cast<std::int64_t>(height) * n + 48) / 96); };
    auto box = [&](int l, int t, int r, int b) { return Box{x(l), y(t), x(r) - x(l), y(b) - y(t)}; };
    auto icon = [&](int l, int t, int r, int b, int logical) {
        auto a = box(l, t, r, b);
        int n = std::min({scale(logical, dpi), a.width, a.height});
        return Box{a.x + (a.width - n) / 2, a.y + (a.height - n) / 2, n, n};
    };
    out.primary_icon = icon(8, 5, 44, 41, 36);
    out.primary_text = box(51, 5, 215, 23);
    out.secondary_text = box(51, 23, 215, 41);
    out.source_icon = icon(358, 13, 378, 33, 20);
    out.source_text = box(383, 7, 488, 39);
    out.level_icon = icon(491, 13, 511, 33, 20);
    out.level_text = box(517, 6, 581, 39);
    out.divider = box(8, 44, 578, 45);
    for (int i = 0; i < 3; ++i) {
        int l = 8 + 195 * i;
        out.metric_icons[i] = icon(l + 1, 54, l + 33, 86, 32);
        out.metric_labels[i] = box(l + 39, 48, l + 185, 65);
        out.metric_values[i] = box(l + 39, 65, l + 185, 94);
    }
    return out;
}

// Generic two-line parameter card; host supplies ordinary engine controls.
// Geometry is independent of data, devices and HWND creation.
struct ParameterCardOptions {
    bool icon = true, slider = true, number = true, unit = true, automatic = true;
    int icon_size = 20;
};

struct ParameterCardLayout {
    Box icon, title, value, slider, number, unit, automatic;
};

inline ParameterCardLayout parameter_card_layout(int width, int height, unsigned dpi,
                                                 ParameterCardOptions options = {}) noexcept {
    ParameterCardLayout out{};
    if (width <= 0 || height <= 0)
        return out;
    int pad = std::min(scale(10, dpi), width / 2), top = std::min(scale(6, dpi), height / 2),
        inner = width - 2 * pad;
    const bool controls = options.slider || options.number || options.unit || options.automatic;
    int row = controls ? std::min(scale(30, dpi), std::max(0, (height - 2 * top) / 2)) : 0;
    int head =
        height - 2 * top - row - (row ? std::min(scale(6, dpi), std::max(0, height - 2 * top - row)) : 0);
    int n = options.icon
                ? std::max(0, std::min({scale(std::clamp(options.icon_size, 8, 48), dpi), head, inner / 3}))
                : 0;
    out.icon = {pad, top + (head - n) / 2, n, n};
    int title_x = pad + n + (n ? std::min(scale(7, dpi), std::max(0, inner - n)) : 0);
    int right = width - pad, value_width = std::min(scale(140, dpi), std::max(0, (right - title_x) / 2));
    out.title = {title_x, top, std::max(0, right - value_width - title_x), head};
    out.value = {right - value_width, top, value_width, head};
    if (row) {
        LayoutItem items[4]{};
        Box slots[4]{};
        Box *target[4]{};
        std::size_t count = 0;
        auto add = [&](bool visible, LayoutItem item, Box &box) {
            if (visible) {
                items[count] = item;
                target[count++] = &box;
            }
        };
        add(options.slider, {0, 1}, out.slider);
        add(options.number, {44, 0}, out.number);
        add(options.unit, {12, 0}, out.unit);
        add(options.automatic, {104, 0}, out.automatic);
        if (stack_layout({pad, height - top - row, inner, row}, Axis::Horizontal, dpi, 4, items, slots,
                         count))
            for (std::size_t i = 0; i < count; ++i)
                *target[i] = slots[i];
    }
    return out;
}

}
