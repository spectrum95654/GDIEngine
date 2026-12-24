#pragma once
// Platform-independent visual models. All layout dimensions are DIP.
#include "GDILayout.hpp"
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <locale>

namespace gdi_engine {
struct ChartViewport {
    std::size_t total = 0, first = 0, count = 0;

    explicit ChartViewport(std::size_t n = 0) : total(n), count(n) {}

    void reset(std::size_t n) noexcept {
        total = n;
        first = 0;
        count = n;
    }

    void zoom(double factor, std::size_t anchor) noexcept {
        if (total < 2 || !std::isfinite(factor) || factor <= 0)
            return;
        count = std::clamp<std::size_t>(count, 2, total);
        first = std::min(first, total - count);
        anchor = std::clamp(anchor, first, first + count - 1);
        double ratio = double(anchor - first) / double(count - 1);
        auto next = static_cast<std::size_t>(std::clamp(double(count) / factor, 2.0, double(total)) + .0);
        auto offset = static_cast<std::size_t>(ratio * double(next - 1) + .5);
        first = std::min(anchor >= offset ? anchor - offset : 0, total - next);
        count = next;
    }

    void pan(int delta) noexcept {
        if (count > total)
            return;
        first = std::min(first, total - count);
        if (delta < 0) {
            auto d = static_cast<std::uint64_t>(-static_cast<std::int64_t>(delta));
            first = d > first ? 0 : first - static_cast<std::size_t>(d);
        } else
            first += std::min<std::size_t>(delta, total - count - first);
    }

    std::size_t sample(int x, int width) const noexcept {
        if (!count || first >= total)
            return total;
        if (count == 1 || width <= 1)
            return first;
        return first + static_cast<std::size_t>(double(std::clamp(x, 0, width - 1)) *
                                                    (std::min(count, total - first) - 1) / (width - 1) +
                                                .5);
    }
};

inline double unit_ratio(double v, double low, double high) noexcept {
    if (!std::isfinite(v) || !std::isfinite(low) || !std::isfinite(high) || high <= low)
        return 0.;
    if (v <= low)
        return 0.;
    if (v >= high)
        return 1.;
    auto span = high - low;
    return std::isfinite(span) ? (v - low) / span : (v * .5 - low * .5) / (high * .5 - low * .5);
}

inline std::vector<double> histogram(const double *values, std::size_t n, double lo, double hi,
                                     std::size_t bins) {
    if (!values || !bins || bins > 4096 || !std::isfinite(lo) || !std::isfinite(hi) || hi <= lo)
        return {};
    std::vector<double> r(bins);
    for (std::size_t i = 0; i < n; ++i)
        if (std::isfinite(values[i]) && values[i] >= lo && values[i] <= hi) {
            auto j = static_cast<std::size_t>(unit_ratio(values[i], lo, hi) * bins);
            ++r[std::min(j, bins - 1)];
        }
    return r;
}

inline int responsive_columns(int width, int minimum, int gap, int maximum = 64) noexcept {
    if (width <= 0 || minimum <= 0 || maximum <= 0)
        return 0;
    gap = std::max(0, gap);
    return static_cast<int>(
        std::clamp<std::int64_t>((std::int64_t(width) + gap) / (std::int64_t(minimum) + gap), 1, maximum));
}

// Uses the existing equal-track GridLayout; host owns the output and HWNDs.
inline bool responsive_grid(Box bounds, unsigned dpi, int minimum_width, int row_height, int gap, Box *out,
                            std::size_t count) noexcept {
    if (!valid_layout_box(bounds) || !out || !count || count > 4096 || row_height < 1 || minimum_width < 1 ||
        gap < 0)
        return false;
    int columns = responsive_columns(bounds.width, scale(minimum_width, dpi), scale(gap, dpi));
    if (!columns)
        return false;
    int rows = (static_cast<int>(count) + columns - 1) / columns;
    GridLayout grid{bounds, dpi, columns, rows, gap, gap};
    const int row = scale(row_height, dpi), spacing = std::max(0, scale(gap, dpi));
    for (std::size_t i = 0; i < count; ++i) {
        auto b = grid.cell(static_cast<int>(i) % columns, static_cast<int>(i) / columns);
        auto offset = std::min<std::int64_t>(bounds.height, static_cast<std::int64_t>(i / columns) *
                                                                (std::int64_t(row) + spacing));
        b.y = bounds.y + static_cast<int>(offset);
        b.height = std::min(row, bounds.height - static_cast<int>(offset));
        out[i] = b;
    }
    return true;
}

struct TranslationEntry {
    std::wstring key, value;
};

class Localization {
    std::vector<TranslationEntry> entries_;

public:
    bool set(std::wstring key, std::wstring value) {
        if (key.empty() || key.size() > 256 || value.size() > 4096)
            return false;
        for (auto &e : entries_)
            if (e.key == key) {
                e.value = std::move(value);
                return true;
            }
        if (entries_.size() >= 4096)
            return false;
        entries_.push_back({std::move(key), std::move(value)});
        return true;
    }

    std::wstring get(const std::wstring &key, const std::wstring &fallback = L"") const {
        for (auto &e : entries_)
            if (e.key == key)
                return e.value;
        return fallback.empty() ? key : fallback;
    }
};

// Four dock slots with a central workspace; ratios in permille, no native handles.
struct DockLayoutModel {
    int left = 230, right = 240, bottom = 230;
    bool show_left = true, show_right = true, show_bottom = true, swap_sides = false;

    Box panel(Box b, int slot) const noexcept {
        if (!valid_layout_box(b))
            return {};
        int l = show_left ? int(std::int64_t(b.width) * std::clamp(left, 0, 450) / 1000) : 0;
        int r = show_right ? int(std::int64_t(b.width) * std::clamp(right, 0, 450) / 1000) : 0;
        int d = show_bottom ? int(std::int64_t(b.height) * std::clamp(bottom, 0, 450) / 1000) : 0;
        switch (slot) {
        case 0:
            return {b.x, b.y, l, b.height - d};
        case 1:
            return {b.x + l, b.y, b.width - l - r, b.height - d};
        case 2:
            return {b.x + b.width - r, b.y, r, b.height - d};
        case 3:
            return {b.x, b.y + b.height - d, b.width, d};
        default:
            return {};
        }
    }

    Box role_panel(Box b, int role) const noexcept {
        return panel(b, swap_sides && role == 0 ? 2 : swap_sides && role == 2 ? 0 : role);
    }
};

inline std::wstring save_dock(const DockLayoutModel &d) {
    std::wostringstream s;
    s << L"GDI-DOCK 2 " << d.left << L' ' << d.right << L' ' << d.bottom << L' ' << d.show_left << L' '
      << d.show_right << L' ' << d.show_bottom << L' ' << d.swap_sides;
    return s.str();
}

inline bool load_dock(const std::wstring &text, DockLayoutModel &out) {
    std::wistringstream s(text);
    std::wstring magic;
    int version = 0;
    DockLayoutModel d;
    if (!(s >> magic >> version >> d.left >> d.right >> d.bottom >> d.show_left >> d.show_right >>
          d.show_bottom) ||
        magic != L"GDI-DOCK" || (version != 1 && version != 2) || d.left < 0 || d.left > 450 || d.right < 0 ||
        d.right > 450 || d.bottom < 0 || d.bottom > 450)
        return false;
    if (version == 2 && !(s >> d.swap_sides))
        return false;
    s >> std::ws;
    if (!s.eof())
        return false;
    out = d;
    return true;
}

struct AnimationValue {
    double from = 0, to = 0;
    std::uint64_t start = 0, duration = 0;

    bool active(std::uint64_t now) const noexcept {
        return duration && (now < start || now - start < duration);
    }

    double at(std::uint64_t now) const noexcept {
        if (!duration)
            return to;
        if (now <= start)
            return from;
        double t = std::min(1., double(now - start) / double(duration));
        return from + (to - from) * (t * t * (3 - 2 * t));
    }
};

// Pixel comparison of 32-bit RGB data (ignores alpha), threshold per channel.
struct PixelDifference {
    std::size_t different = 0;
    unsigned maximum = 0;
};

inline PixelDifference compare_pixels(const std::uint32_t *a, const std::uint32_t *b, std::size_t n,
                                      unsigned tolerance = 0) noexcept {
    PixelDifference r;
    if (!a || !b)
        return r;
    for (std::size_t i = 0; i < n; ++i) {
        unsigned max = 0;
        for (unsigned shift = 0; shift < 24; shift += 8) {
            unsigned x = (a[i] >> shift) & 255, y = (b[i] >> shift) & 255;
            max = std::max(max, x > y ? x - y : y - x);
        }
        r.maximum = std::max(r.maximum, max);
        if (max > tolerance)
            ++r.different;
    }
    return r;
}
}
