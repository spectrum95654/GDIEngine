#pragma once
#include "GDILayout.hpp"
#include <array>

namespace gdi_engine {
// No allocation and no dependency on Win32. Row scrolling is in rows, not pixels;
// millions of rows do not require an INT_MAX-sized content height.
struct GridViewport {
    int width = 0, height = 0, header = 0, row = 1, rows = 0, body = 0;
    bool vertical = false, horizontal = false;
};

constexpr GridViewport grid_viewport(int width, int height, int content_width, int count, int header, int row,
                                     int bar) noexcept {
    width = std::max(0, width);
    height = std::max(0, height);
    header = std::clamp(header, 0, height);
    row = std::max(1, row);
    bar = std::max(0, bar);
    bool v = false, h = false;
    for (int i = 0; i < 3; ++i) {
        int w = std::max(0, width - (v ? bar : 0)), b = std::max(0, height - header - (h ? bar : 0));
        h = h || (content_width > w && w > 0 && b > 0);
        v = v || (count > b / row && b > 0 && w > 0);
    }
    int w = std::max(0, width - (v ? bar : 0)), b = std::max(0, height - header - (h ? bar : 0));
    return {w, height, header, row, b / row, b, v, h};
}

constexpr int grid_row_at(const GridViewport &g, int y, int first, int count) noexcept {
    if (y < g.header || y >= g.header + g.body || first < 0 || count <= 0)
        return -1;
    const auto i = static_cast<std::int64_t>(first) + (y - g.header) / g.row;
    return i < count ? static_cast<int>(i) : -1;
}

constexpr int grid_visible_first(int first, int selected, int count, int rows) noexcept {
    if (count <= 0)
        return 0;
    rows = std::max(1, rows);
    first = std::clamp(first, 0, std::max(0, count - rows));
    if (selected < 0 || selected >= count)
        return first;
    if (selected < first)
        return selected;
    if (selected - first >= rows)
        return selected - rows + 1;
    return first;
}

// Visible half-open row interval, including a partial last row.
constexpr int grid_visible_end(int first, int count, int body, int row) noexcept {
    if (first < 0 || first >= count || body <= 0 || row <= 0)
        return first;
    return static_cast<int>(std::min<std::int64_t>(
        count, static_cast<std::int64_t>(first) + (static_cast<std::int64_t>(body) + row - 1) / row));
}

constexpr int grid_column_at(const int *widths, int count, int x, int offset) noexcept {
    if (!widths || count <= 0 || x < 0 || offset < 0)
        return -1;
    auto at = static_cast<std::int64_t>(x) + offset;
    for (int i = 0; i < count; ++i) {
        if (widths[i] <= 0)
            return -1;
        if (at < widths[i])
            return i;
        at -= widths[i];
    }
    return -1;
}

// Frozen leading columns keep their physical position while the remainder scrolls.
// If the viewport becomes too narrow, temporarily reduce the effective count.
constexpr int grid_frozen_count(const int *widths, int count, int requested, int viewport,
                                int reserve = 24) noexcept {
    if (!widths || count < 1 || viewport <= 0)
        return 0;
    int n = 0;
    std::int64_t total = 0;
    requested = std::clamp(requested, 0, count - 1);
    for (; n < requested; ++n) {
        if (widths[n] <= 0 || total + widths[n] > std::max(0, viewport - reserve))
            break;
        total += widths[n];
    }
    return n;
}

constexpr int grid_column_left(const int *widths, int count, int col, int offset, int frozen) noexcept {
    if (!widths || col < 0 || col > count)
        return 0;
    std::int64_t x = col < frozen ? 0 : -std::max(0, offset);
    for (int i = 0; i < col; ++i)
        x += widths[i];
    return static_cast<int>(std::clamp<std::int64_t>(x, INT32_MIN, INT32_MAX));
}

constexpr int grid_frozen_width(const int *widths, int frozen) noexcept {
    return grid_column_left(widths, frozen, frozen, 0, 0);
}

constexpr int grid_frozen_column_at(const int *widths, int count, int x, int offset, int frozen) noexcept {
    if (!widths || count <= 0 || x < 0)
        return -1;
    frozen = std::clamp(frozen, 0, count);
    int split = grid_frozen_width(widths, frozen);
    return grid_column_at(widths, count, x, x < split ? 0 : offset);
}

constexpr int grid_frozen_reveal(const int *widths, int count, int col, int offset, int viewport,
                                 int frozen) noexcept;

// Rectangular selection: inclusive endpoints, constant storage regardless of row count.
struct GridCellRange {
    int top = -1, left = -1, bottom = -1, right = -1;

    constexpr bool valid() const noexcept {
        return top >= 0 && left >= 0 && bottom >= top && right >= left;
    }

    constexpr bool contains(int row, int col) const noexcept {
        return valid() && row >= top && row <= bottom && col >= left && col <= right;
    }
};

constexpr GridCellRange grid_cell_range(int ar, int ac, int row, int col, int rows, int cols) noexcept {
    if (ar < 0 || ac < 0 || row < 0 || col < 0 || ar >= rows || row >= rows || ac >= cols || col >= cols)
        return {};
    return {std::min(ar, row), std::min(ac, col), std::max(ar, row), std::max(ac, col)};
}

constexpr int grid_column_offset(const int *widths, int count, int col, int offset, int viewport) noexcept {
    if (!widths || col < 0 || col >= count || viewport <= 0)
        return offset;
    std::int64_t left = 0, total = 0;
    for (int i = 0; i < count; ++i) {
        if (widths[i] <= 0)
            return offset;
        if (i < col)
            left += widths[i];
        total += widths[i];
    }
    auto right = left + widths[col];
    auto maxoff = std::min<std::int64_t>(INT32_MAX, std::max<std::int64_t>(0, total - viewport));
    auto next = static_cast<std::int64_t>(offset);
    if (left < next || widths[col] > viewport)
        next = left;
    else if (right > next + viewport)
        next = right - viewport;
    return static_cast<int>(std::clamp<std::int64_t>(next, 0, maxoff));
}

constexpr int grid_frozen_reveal(const int *widths, int count, int col, int offset, int viewport,
                                 int frozen) noexcept {
    if (!widths || frozen < 0 || frozen >= count || col < frozen || col >= count)
        return offset;
    return grid_column_offset(widths + frozen, count - frozen, col - frozen, offset,
                              viewport - grid_frozen_width(widths, frozen));
}

constexpr int split_extent(int extent, int divider, int minimum_a, int minimum_b, int per_mille) noexcept {
    const int available = std::max(0, std::max(0, extent) - std::max(0, divider));
    const int lo = std::clamp(minimum_a, 0, available), hi = available - std::clamp(minimum_b, 0, available);
    const int ideal =
        static_cast<int>(static_cast<std::int64_t>(available) * std::clamp(per_mille, 0, 1000) / 1000);
    return lo <= hi ? std::clamp(ideal, lo, hi) : std::clamp(ideal, 0, available);
}
}
