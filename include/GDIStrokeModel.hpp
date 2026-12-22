#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace gdi_engine {
struct StrokePoint {
    double x = 0, y = 0;
};

struct StrokeStyle {
    double width = 2;
    bool antialias = true;
}; // logical pixels at 96 DPI

namespace stroke_model {
// Pixel centers are integer coordinates; a one-pixel ramp approximates area coverage.
inline unsigned coverage(StrokePoint p, StrokePoint a, StrokePoint b, double radius) noexcept {
    const double dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
    const double t = l2 > 0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / l2, 0.0, 1.0) : 0;
    const double ex = p.x - a.x - t * dx, ey = p.y - a.y - t * dy, d2 = ex * ex + ey * ey;
    const double outer = radius + 0.5, inner = std::max(0.0, radius - 0.5);
    if (d2 >= outer * outer)
        return 0;
    if (radius >= 0.5 && d2 <= inner * inner)
        return 255;
    return static_cast<unsigned>(std::clamp(outer - std::sqrt(d2), 0.0, 1.0) * 255 + 0.5);
}

// Scan a narrow band along the major axis, not the full diagonal bounding box.
// Bounds are half-open; callback receives nonzero coverage only.
template <class Pixel>
void capsule(StrokePoint a, StrokePoint b, double radius, int left, int top, int right, int bottom,
             Pixel pixel) noexcept {
    if (left >= right || top >= bottom || !std::isfinite(a.x) || !std::isfinite(a.y) || !std::isfinite(b.x) ||
        !std::isfinite(b.y) || !std::isfinite(radius) || radius <= 0 || radius > 256)
        return;
    const bool swap = std::abs(b.y - a.y) > std::abs(b.x - a.x);
    if (swap) {
        std::swap(a.x, a.y);
        std::swap(b.x, b.y);
        std::swap(left, top);
        std::swap(right, bottom);
    }
    if (a.x > b.x)
        std::swap(a, b);
    const double dx = b.x - a.x, dy = b.y - a.y, reach = radius + 0.5;
    const double first = std::max<double>(left, std::ceil(a.x - reach)),
                 last = std::min<double>(right - 1, std::floor(b.x + reach));
    if (first > last)
        return;
    for (int x = static_cast<int>(first); x <= static_cast<int>(last); ++x) {
        const double t = dx > 0 ? std::clamp((x - a.x) / dx, 0.0, 1.0) : 0;
        const double center = a.y + t * dy, band = reach * 2;
        const double start = std::max<double>(top, std::ceil(center - band)),
                     end = std::min<double>(bottom - 1, std::floor(center + band));
        if (start > end)
            continue;
        for (int y = static_cast<int>(start); y <= static_cast<int>(end); ++y) {
            const auto alpha = coverage({static_cast<double>(x), static_cast<double>(y)}, a, b, radius);
            if (alpha) {
                if (swap)
                    pixel(y, x, alpha);
                else
                    pixel(x, y, alpha);
            }
        }
    }
}

constexpr std::uint32_t premultiply(unsigned alpha, unsigned r, unsigned g, unsigned b) noexcept {
    return (alpha << 24) | (((r * alpha + 127) / 255) << 16) | (((g * alpha + 127) / 255) << 8) |
           ((b * alpha + 127) / 255);
}
}
}
