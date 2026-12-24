#include "GDILoading.hpp"
#include "GDISmoothControls.hpp"

namespace gdi_engine {
namespace {
constexpr double pi = 3.14159265358979323846;
}

void paint_loading_indicator(HDC dc, RECT r, unsigned dpi, COLORREF ink, COLORREF paper, COLORREF track,
                             LoadingStyle style, unsigned phase) noexcept {
    const int n = std::min({256, static_cast<int>(r.right - r.left), static_cast<int>(r.bottom - r.top)});
    if (!dc || n < 4 || !RectVisible(dc, &r))
        return;
    const int x = r.left + (r.right - r.left - n) / 2, y = r.top + (r.bottom - r.top - n) / 2;
    RECT art{x, y, x + n, y + n};
    const int thick = std::clamp(scale(std::clamp(style.thickness, 1, 12), dpi), 1, std::max(1, n / 3));
    const double a = (phase % 1000) * 2 * pi / 1000;
    if (style.shape == LoadingShape::Ring || style.shape == LoadingShape::Arc ||
        style.shape == LoadingShape::Segments) {
        fill(dc, art, paper);
        smooth_controls::ring(dc, art, thick, style.shape == LoadingShape::Segments ? .3 : .25, a, false,
                              style.shape == LoadingShape::Segments ? 12 : 1, true, paper,
                              style.shape == LoadingShape::Ring ? track : paper, ink);
        return;
    }
    // Small final-size tiles; precompute points once per frame, not per subpixel.
    const double c = n * .5, rad = std::max(1.0, c - thick), dot = std::max(.75, thick * .65);
    std::array<double, 12> xs{}, ys{}, radii{};
    std::array<COLORREF, 12> colors{};
    unsigned count = style.shape == LoadingShape::Pulse ? 3u : 12u;
    for (unsigned i = 0; i < count; ++i) {
        const double angle = 2 * pi * i / count;
        double weight = (1 + std::cos(angle - a)) / 2;
        if (style.shape == LoadingShape::Pulse) {
            xs[i] = c + (static_cast<int>(i) - 1) * n / 3.5;
            ys[i] = c;
            radii[i] = dot * (.65 + .35 * weight);
        } else {
            xs[i] = c + rad * std::sin(angle);
            ys[i] = c - rad * std::cos(angle);
            radii[i] = dot;
        }
        colors[i] = mix_color(paper, ink, static_cast<unsigned>(20 + 80 * weight));
    }
    if (style.shape == LoadingShape::DoubleArc) {
        smooth_controls::raster(dc, x, y, n, n, [=](double u, double v) {
            double dx = u - c, dy = c - v, rr = dx * dx + dy * dy;
            const double outer = c - 1, inner = std::max(0.0, outer - thick);
            if (rr > outer * outer || rr < inner * inner)
                return paper;
            double t = std::fmod(std::atan2(dx, dy) - a + 4 * pi, pi);
            return t < pi * .45 ? ink : paper;
        });
        return;
    }
    smooth_controls::raster(dc, x, y, n, n, [=](double u, double v) {
        for (unsigned i = 0; i < count; ++i) {
            double dx = u - xs[i], dy = v - ys[i];
            if (dx * dx + dy * dy <= radii[i] * radii[i])
                return colors[i];
        }
        return paper;
    });
}
}
