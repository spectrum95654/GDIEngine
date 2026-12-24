#pragma once
#include "GDICoverageComposition.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace gdi_engine::detail::chart_coverage {
struct Point {
    double x, y;
};

constexpr double pi = 3.14159265358979323846;

// Four subscanlines; full horizontal spans accumulate without testing every edge
// against every pixel. Half-open crossings avoid duplicate vertices.
inline void polygon_row(const Point *p, std::size_t n, int x, int y, int w, std::uint8_t *mask,
                        std::vector<double> &crossings) {
    std::fill_n(mask, w, std::uint8_t(0));
    for (int sy = 0; sy < 4; ++sy) {
        const double yy = y + (sy + .5) / 4.;
        crossings.clear();
        for (std::size_t i = 0, j = n - 1; i < n; j = i++) {
            auto a = p[j], b = p[i];
            if ((a.y > yy) != (b.y > yy))
                crossings.push_back(a.x + (yy - a.y) * (b.x - a.x) / (b.y - a.y));
        }
        std::sort(crossings.begin(), crossings.end());
        for (std::size_t i = 1; i < crossings.size(); i += 2) {
            double l = std::clamp((crossings[i - 1] - x) * 4 - .5, 0., w * 4.),
                   r = std::clamp((crossings[i] - x) * 4 - .5, 0., w * 4.);
            int a = int(std::ceil(l)), b = int(std::ceil(r));
            if (a >= b)
                continue;
            int first = a / 4, last = (b - 1) / 4;
            if (first == last) {
                mask[first] += std::uint8_t(b - a);
                continue;
            }
            mask[first] += std::uint8_t(4 - a % 4);
            for (int k = first + 1; k < last; ++k)
                mask[k] += 4;
            mask[last] += std::uint8_t((b - 1) % 4 + 1);
        }
    }
}

inline std::uint32_t blend_scalar(std::uint32_t paper, std::uint32_t ink, unsigned w) noexcept {
    const auto blend = [&](unsigned shift) {
        return ((((paper >> shift) & 255) * (16 - w) + ((ink >> shift) & 255) * w + 8) >> 4) << shift;
    };
    return blend(0) | blend(8) | blend(16);
}

// Variable destination background, unlike the existing constant-paper palette.
// Four BGRX pixels per vector; exact same rounding as compose_coverage.
inline void blend_row(const std::uint8_t *mask, std::uint32_t *pixels, std::size_t n,
                      std::uint32_t ink) noexcept {
    std::size_t i = 0;
    const auto z = _mm_setzero_si128(), c = _mm_set1_epi32(static_cast<int>(ink)), round = _mm_set1_epi16(8),
               sixteen = _mm_set1_epi16(16);
    const auto cl = _mm_unpacklo_epi8(c, z), ch = _mm_unpackhi_epi8(c, z);
    for (; n - i >= 4; i += 4) {
        if (!(mask[i] | mask[i + 1] | mask[i + 2] | mask[i + 3]))
            continue;
        const auto p = _mm_loadu_si128(reinterpret_cast<const __m128i *>(pixels + i));
        const auto wl = _mm_set_epi16(mask[i + 1], mask[i + 1], mask[i + 1], mask[i + 1], mask[i], mask[i],
                                      mask[i], mask[i]),
                   wh = _mm_set_epi16(mask[i + 3], mask[i + 3], mask[i + 3], mask[i + 3], mask[i + 2],
                                      mask[i + 2], mask[i + 2], mask[i + 2]);
        auto mix = [&](__m128i a, __m128i b, __m128i w) {
            return _mm_srli_epi16(
                _mm_add_epi16(round, _mm_add_epi16(_mm_mullo_epi16(a, _mm_sub_epi16(sixteen, w)),
                                                   _mm_mullo_epi16(b, w))),
                4);
        };
        auto out =
            _mm_packus_epi16(mix(_mm_unpacklo_epi8(p, z), cl, wl), mix(_mm_unpackhi_epi8(p, z), ch, wh));
        _mm_storeu_si128(reinterpret_cast<__m128i *>(pixels + i),
                         _mm_and_si128(out, _mm_set1_epi32(0x00ffffff)));
    }
    for (; i < n; ++i)
        if (mask[i])
            pixels[i] = blend_scalar(pixels[i], ink, mask[i]);
}

// Full circle/ring: radial coverage only; reuse the original icon palette/SSE2.
inline std::uint8_t radial_mask(double x, double y, double outer, double inner) noexcept {
    constexpr double reach = .708;
    const double d2 = x * x + y * y;
    if (d2 > (outer + reach) * (outer + reach) || (inner > reach && d2 < (inner - reach) * (inner - reach)))
        return 0;
    if (outer >= reach && d2 <= (outer - reach) * (outer - reach) &&
        (inner <= 0 || d2 >= (inner + reach) * (inner + reach)))
        return 16;
    unsigned count = 0;
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i) {
            double xx = x + (i - 1.5) / 4., yy = y + (j - 1.5) / 4., q = xx * xx + yy * yy;
            count += q <= outer * outer && q >= inner * inner;
        }
    return static_cast<std::uint8_t>(count);
}

struct Sector {
    double end;
    std::uint32_t color;
};

inline double angle(double x, double y) noexcept {
    double a = std::atan2(y, x) + pi / 2;
    return a < 0 ? a + 2 * pi : a;
}

inline std::size_t sector_at(const Sector *s, std::size_t n, double a) noexcept {
    return std::size_t(std::upper_bound(s, s + n, a, [](double x, const Sector &q) { return x < q.end; }) -
                       s);
}

// Exact analytic radius; only pixels near radial/angular boundaries are sampled.
// All sectors composed together, so adjacent slices never expose a paper seam.
inline std::uint32_t ring_pixel(double x, double y, double outer, double inner, const Sector *s,
                                std::size_t n, std::uint32_t bg) noexcept {
    constexpr double reach = .708;
    const double d2 = x * x + y * y;
    if (d2 > (outer + reach) * (outer + reach) || (inner > reach && d2 < (inner - reach) * (inner - reach)))
        return bg;
    const double d = std::sqrt(d2), a = angle(x, y);
    const auto k = sector_at(s, n, a);
    if (d <= outer - reach && (inner <= 0 || d >= inner + reach) && d > reach) {
        const double margin = std::asin(reach / d);
        const double l = k ? s[k - 1].end : 0., r = k < n ? s[k].end : 2 * pi;
        if ((n == 1 && s[0].end >= 2 * pi) || (a - l > margin && r - a > margin))
            return k < n ? s[k].color : bg;
    }
    unsigned rr = 0, gg = 0, bb = 0;
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i) {
            double xx = x + (i - 1.5) / 4., yy = y + (j - 1.5) / 4., q = xx * xx + yy * yy;
            std::uint32_t c = bg;
            if (q <= outer * outer && q >= inner * inner) {
                auto idx = sector_at(s, n, angle(xx, yy));
                if (idx < n)
                    c = s[idx].color;
            }
            rr += (c >> 16) & 255;
            gg += (c >> 8) & 255;
            bb += c & 255;
        }
    return ((rr + 8) / 16 << 16) | ((gg + 8) / 16 << 8) | ((bb + 8) / 16);
}
}
