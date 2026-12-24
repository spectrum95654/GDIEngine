#pragma once
#include "GDILayout.hpp"
#include "GDIVisualMetrics.hpp"

namespace gdi_engine {
// Compact form layout, independent of HWND and application data. Logical dimensions at 96 DPI.
struct FormMatrixLayout {
    Box bounds{};
    unsigned dpi = 96;
    int label_width = 150, row_height = standard_visual_metrics.control_height,
        gap = standard_visual_metrics.gap, columns = 4;

    Box cell(int row, int first, int span = 1) const noexcept {
        if (row < 0 || columns <= 0 || first < 0 || first >= columns || span < 1 || span > columns - first)
            return {};
        const int label = std::min(std::max(0, bounds.width), scale(label_width, dpi));
        const int g = std::max(0, scale(gap, dpi)), rh = std::max(0, scale(row_height, dpi));
        const int room = std::max(0, bounds.width - label - g * columns);
        const int x = bounds.x + label + g * (first + 1) + room * first / columns;
        const int right = bounds.x + label + g * (first + span) + room * (first + span) / columns;
        return {x, bounds.y + row * rh, std::max(0, right - x), std::max(0, rh - g)};
    }

    Box label(int row) const noexcept {
        return row < 0 ? Box{}
                       : Box{bounds.x, bounds.y + row * scale(row_height, dpi),
                             std::min(bounds.width, scale(label_width, dpi)),
                             std::max(0, scale(row_height - gap, dpi))};
    }
};

}
