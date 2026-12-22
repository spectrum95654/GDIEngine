#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include "GDILayout.hpp"

namespace gdi_engine {
struct CurvePoint {
    unsigned t = 0, v = 0;
};

// Fixed storage; same editable 30..100°C and monotonic 0..100% constraints as PredatorNative.
struct ThermalCurve {
    std::array<CurvePoint, 71> points{{{30, 0}, {100, 100}}};
    std::size_t count = 2;

    bool valid() const noexcept {
        if (count < 2 || count > points.size() || points[0].t != 30 || points[count - 1].t != 100)
            return false;
        for (std::size_t i = 0; i < count; ++i)
            if (points[i].v > 100 || (i && (points[i].t <= points[i - 1].t || points[i].v < points[i - 1].v)))
                return false;
        return true;
    }

    unsigned interpolate(unsigned t) const noexcept {
        if (!valid())
            return 0;
        t = std::clamp(t, 30u, 100u);
        for (std::size_t i = 1; i < count; ++i)
            if (t <= points[i].t) {
                auto a = points[i - 1], b = points[i];
                return a.v + ((b.v - a.v) * (t - a.t) + (b.t - a.t) / 2) / (b.t - a.t);
            }
        return points[count - 1].v;
    }

    bool move(std::size_t i, unsigned t, unsigned v) noexcept {
        if (!valid() || i >= count)
            return false;
        points[i].t = i == 0           ? 30
                      : i + 1 == count ? 100
                                       : std::clamp(t, points[i - 1].t + 1, points[i + 1].t - 1);
        points[i].v = std::clamp(v, i ? points[i - 1].v : 0u, i + 1 < count ? points[i + 1].v : 100u);
        return true;
    }

    bool add(unsigned t, unsigned v) noexcept {
        if (!valid() || t <= 30 || t >= 100 || count >= points.size())
            return false;
        std::size_t i = 1;
        while (points[i].t < t)
            ++i;
        if (points[i].t == t)
            return false;
        v = std::clamp(v, points[i - 1].v, points[i].v);
        for (std::size_t j = count; j > i; --j)
            points[j] = points[j - 1];
        points[i] = {t, v};
        ++count;
        return true;
    }

    bool remove(std::size_t i) noexcept {
        if (!valid() || i == 0 || i >= count - 1)
            return false;
        for (auto j = i; j + 1 < count; ++j)
            points[j] = points[j + 1];
        --count;
        return true;
    }
};

struct CurvePlot {
    int left = 0, top = 0, right = 0, bottom = 0;

    constexpr bool valid() const noexcept {
        return right > left && bottom > top;
    }

    int x(unsigned t) const noexcept {
        return left + static_cast<int>((static_cast<long long>(right) - left) *
                                       (std::clamp(t, 30u, 100u) - 30) / 70);
    }

    int y(unsigned v) const noexcept {
        return bottom - static_cast<int>((static_cast<long long>(bottom) - top) * std::min(v, 100u) / 100);
    }

    unsigned temp(int x) const noexcept {
        return valid()
                   ? 30 + static_cast<unsigned>((static_cast<long long>(std::clamp(x, left, right)) - left) *
                                                70 / (right - left))
                   : 30;
    }

    unsigned value(int y) const noexcept {
        return valid() ? static_cast<unsigned>((static_cast<long long>(bottom) - std::clamp(y, top, bottom)) *
                                               100 / (bottom - top))
                       : 0;
    }

    int hit(const ThermalCurve &c, int xx, int yy, int radius) const noexcept {
        if (!valid() || !c.valid() || radius < 0)
            return -1;
        int best = -1;
        long long dist = 1ll * radius * radius;
        for (std::size_t i = 0; i < c.count; ++i) {
            long long dx = 1ll * xx - x(c.points[i].t), dy = 1ll * yy - y(c.points[i].v);
            if (dx > radius || dx < -radius || dy > radius || dy < -radius)
                continue;
            long long d = dx * dx + dy * dy;
            if (d <= dist) {
                dist = d;
                best = static_cast<int>(i);
            }
        }
        return best;
    }
};

// Shared thermal chart geometry; both modes use the same logical margins.
constexpr CurvePlot thermal_chart_layout(int left, int top, int right, int bottom, unsigned dpi) noexcept {
    return {left + scale(48, dpi), top + scale(35, dpi), right - scale(24, dpi), bottom - scale(25, dpi)};
}

constexpr CurvePlot thermal_legend_cell(CurvePlot p, int top, unsigned dpi, unsigned index) noexcept {
    if (!p.valid() || index >= 3)
        return {};
    const int width = p.right - p.left;
    return {p.left + width * static_cast<int>(index) / 3, top + scale(3, dpi),
            p.left + width * static_cast<int>(index + 1) / 3, p.top - scale(4, dpi)};
}

}
