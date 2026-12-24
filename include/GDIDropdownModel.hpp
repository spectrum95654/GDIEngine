#pragma once
#include "GDILayout.hpp"
#include "GDIVisualMetrics.hpp"

namespace gdi_engine {
struct DropdownExtent {
    int rows = 0, height = 0;
    bool above = false;
};

// Distances to monitor work-area edges; two physical-pixel borders.
constexpr DropdownExtent dropdown_extent(int count, int row, int below, int above,
                                         int max_rows = 8) noexcept {
    if (count <= 0 || row <= 0 || max_rows <= 0)
        return {};
    int desired = std::min(count, max_rows);
    int b = (below > 2 ? below - 2 : 0) / row, a = (above > 2 ? above - 2 : 0) / row;
    bool up = b < desired && a > b;
    int n = std::min(desired, up ? a : b);
    return {n, n ? n * row + 2 : 0, up};
}

constexpr int popup_content_inset(unsigned dpi) noexcept {
    return std::max(1, scale(popup_border, dpi)) + scale(popup_padding, dpi);
}

constexpr DropdownExtent padded_dropdown_extent(int count, int row, int below, int above, int inset,
                                                int max_rows = 8) noexcept {
    const int extra = 2 * std::max(0, inset - 1);
    auto e = dropdown_extent(count, row, std::max(0, below - extra), std::max(0, above - extra), max_rows);
    if (e.rows)
        e.height += extra;
    return e;
}

constexpr int dropdown_reveal(int first, int selected, int count, int rows) noexcept {
    int limit = std::max(0, std::max(0, count) - std::max(0, rows));
    first = std::clamp(first, 0, limit);
    if (selected < 0 || selected >= count || rows <= 0)
        return first;
    if (selected < first)
        return selected;
    if (selected - first >= rows)
        return std::min(limit, selected - rows + 1);
    return first;
}

// Placement in screen pixels; supports negative monitor coordinates and both edges.
struct AnchoredPopupPlacement {
    Box bounds{};
    int arrow_x = 0;
    bool above = false;
};

constexpr AnchoredPopupPlacement anchored_popup(Box work, Box anchor, int width, int height,
                                                int arrow_margin) noexcept {
    if (work.width <= 0 || work.height <= 0 || width <= 0 || height <= 0)
        return {};
    width = std::min(width, work.width);
    height = std::min(height, work.height);
    const int center = anchor.x + anchor.width / 2, bottom = anchor.y + anchor.height;
    const int below = work.y + work.height - bottom, above = anchor.y - work.y;
    const bool up = below < height && above > below;
    const int x = std::clamp(center - width / 2, work.x, work.x + work.width - width),
              y = std::clamp(up ? anchor.y - height : bottom, work.y, work.y + work.height - height);
    const int margin = std::clamp(arrow_margin, 0, width / 2);
    return {{x, y, width, height}, std::clamp(center - x, margin, width - margin), up};
}
}

namespace gdi_engine {
// Placement for a rectangular interactive panel. Dimensions and work area
// are physical pixels; prefer one side without overlapping the anchor.
constexpr Box popup_panel_bounds(Box work, Box anchor, int width, int height, int gap,
                                 bool right_align = true, bool prefer_above = false) noexcept {
    if (!valid_layout_box(work) || !valid_layout_box(anchor) || work.width <= 0 || work.height <= 0 ||
        width <= 0 || height <= 0)
        return {};
    width = std::min(width, work.width);
    height = std::min(height, work.height);
    gap = std::max(0, gap);
    const auto top = static_cast<std::int64_t>(work.y), bottom = top + work.height;
    const auto above = static_cast<std::int64_t>(anchor.y) - gap - top;
    const auto below = bottom - (static_cast<std::int64_t>(anchor.y) + anchor.height + gap);
    const bool up = prefer_above ? (above >= height || above >= below) : (below < height && above > below);
    const auto x = right_align ? static_cast<std::int64_t>(anchor.x) + anchor.width - width : anchor.x;
    const auto y = up ? static_cast<std::int64_t>(anchor.y) - gap - height
                      : static_cast<std::int64_t>(anchor.y) + anchor.height + gap;
    return {static_cast<int>(std::clamp(x, static_cast<std::int64_t>(work.x),
                                        static_cast<std::int64_t>(work.x) + work.width - width)),
            static_cast<int>(std::clamp(y, top, bottom - height)), width, height};
}

// Action-menu rows: a single set of physical metrics, shared by paint, hit-test
// and cascading placement. The dropdown combo keeps its own existing geometry.
struct PopupRowMetrics {
    int row, inset, padding, glyph, gap, arrow_lane, scrollbar;
};

constexpr PopupRowMetrics popup_row_metrics(unsigned dpi) noexcept {
    return {std::max(1, scale(popup_menu_row_height, dpi)),
            popup_content_inset(dpi),
            scale(10, dpi),
            scale(16, dpi),
            scale(8, dpi),
            scale(18, dpi),
            scale(14, dpi)};
}

constexpr DropdownExtent popup_menu_extent(int count, PopupRowMetrics m, int below, int above,
                                           int max_rows = 16) noexcept {
    return padded_dropdown_extent(count, m.row, below, above, m.inset, max_rows);
}

constexpr Box popup_row_box(int width, int row, PopupRowMetrics m, bool scroll) noexcept {
    return {m.inset, m.inset + row * m.row, std::max(0, width - 2 * m.inset - (scroll ? m.scrollbar : 0)),
            m.row};
}

constexpr int popup_hit_row(int x, int y, int width, int rows, PopupRowMetrics m, bool scroll) noexcept {
    const auto b = popup_row_box(width, 0, m, scroll);
    if (x < b.x || x >= b.x + b.width || y < b.y || rows <= 0)
        return -1;
    const int row = (y - b.y) / m.row;
    return row < rows ? row : -1;
}

struct PopupRowContent {
    Box text{}, check{}, icon{}, arrow{};
};

constexpr PopupRowContent popup_row_content(Box b, PopupRowMetrics m, bool checks, bool icons,
                                            bool arrows) noexcept {
    PopupRowContent c;
    int x = b.x + std::min(m.padding, b.width), right = std::max(x, b.x + b.width - m.padding);
    const int top = b.y + b.height / 2 - m.glyph / 2;
    auto lane = [&](Box &out) {
        if (right - x >= m.glyph) {
            out = {x, top, m.glyph, m.glyph};
            x = std::min(right, x + m.glyph + m.gap);
        } else
            x = right;
    };
    if (checks)
        lane(c.check);
    if (icons)
        lane(c.icon);
    if (arrows) {
        int w = std::min(m.arrow_lane, right - x);
        c.arrow = {right - w, b.y, w, b.height};
        right = std::max(x, right - w - m.gap);
    }
    c.text = {x, b.y, std::max(0, right - x), b.height};
    return c;
}

constexpr int popup_content_overhead(PopupRowMetrics m, bool checks, bool icons, bool arrows) noexcept {
    return 2 * (m.inset + m.padding) + (checks ? m.glyph + m.gap : 0) + (icons ? m.glyph + m.gap : 0) +
           (arrows ? m.arrow_lane + m.gap : 0);
}

// Align the first child row with the active parent row, not the outer frame.
constexpr Box popup_cascade_bounds(Box work, Box parent, Box active, int width, int height,
                                   PopupRowMetrics child) noexcept {
    if (work.width <= 0 || work.height <= 0 || width <= 0 || height <= 0)
        return {};
    width = std::min(width, work.width);
    height = std::min(height, work.height);
    int x =
        parent.x + parent.width + width <= work.x + work.width ? parent.x + parent.width : parent.x - width;
    return {std::clamp(x, work.x, work.x + work.width - width),
            std::clamp(active.y - child.inset, work.y, work.y + work.height - height), width, height};
}
}
