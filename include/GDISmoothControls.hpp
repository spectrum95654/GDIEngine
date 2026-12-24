#pragma once
#include <windows.h>
#include "GDICheckGeometry.hpp"
#include "GDIResources.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <new>
#include <cmath>

// Coverage rasterizer for small native controls. Bounded thread-local DIB scratch;
// no timer, GDI+ or dependency. Multi-color sampling retains the original math.
namespace gdi_engine::smooth_controls {
inline int scale(HWND h, int n) noexcept {
    const auto dpi = gdi_engine::detail::render_dpi(h);
    return MulDiv(n, dpi ? dpi : 96, 96);
}

inline double clamp(double x, double lo, double hi) noexcept {
    return (std::max)(lo, (std::min)(hi, x));
}

inline bool rounded(double x, double y, double w, double h, double rad) noexcept {
    if (x < 0 || y < 0 || x >= w || y >= h)
        return false;
    rad = (std::min)(rad, (std::min)(w, h) * 0.5);
    const double dx = x - clamp(x, rad, w - rad), dy = y - clamp(y, rad, h - rad);
    return dx * dx + dy * dy <= rad * rad;
}

inline bool segment(double x, double y, double ax, double ay, double bx, double by, double radius) noexcept {
    const double dx = bx - ax, dy = by - ay,
                 t = clamp(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0.0, 1.0);
    const double ex = x - ax - t * dx, ey = y - ay - t * dy;
    return ex * ex + ey * ey <= radius * radius;
}

template <class Paint> inline bool raster(HDC dc, int x, int y, int w, int h, Paint paint) noexcept {
    if (!dc || w <= 0 || h <= 0 || w > 256 || h > 256)
        return false;
    gdi_engine::detail::PaintDibLease lease;
    if (!lease.acquire(gdi_engine::detail::raster_dib_slot(), dc, w, h,
                       gdi_engine::detail::raster_dib_budget) ||
        !GdiFlush())
        return false;
    auto &surface = lease.surface();
    auto *pixels = surface.bits();
    const int stride = surface.width();
    constexpr int samples = 4, total = samples * samples;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            unsigned r = 0, g = 0, b = 0;
            for (int sy = 0; sy < samples; ++sy)
                for (int sx = 0; sx < samples; ++sx) {
                    const auto c = paint(i + (sx + 0.5) / samples, j + (sy + 0.5) / samples);
                    r += GetRValue(c);
                    g += GetGValue(c);
                    b += GetBValue(c);
                }
            pixels[static_cast<size_t>(j) * stride + i] =
                ((r + total / 2) / total << 16) | ((g + total / 2) / total << 8) | ((b + total / 2) / total);
        }
    return BitBlt(dc, x, y, w, h, surface.dc(), 0, 0, SRCCOPY) != FALSE;
}

// Paint a single rounded silhouette. Only the four corners are sampled.
inline bool rounded_frame(HDC dc, RECT r, int radius, COLORREF bg, COLORREF face, COLORREF edge,
                          int stroke = 1) noexcept {
    const int w = r.right - r.left, h = r.bottom - r.top;
    if (!dc || w <= 0 || h <= 0)
        return false;
    const int n = std::clamp(radius, 0, std::min(w, h) / 2);
    if (n > 128)
        return false;
    auto old = SetDCBrushColor(dc, edge);
    auto br = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
    FillRect(dc, &r, br);
    stroke = std::clamp(stroke, 0, std::min(w, h) / 2);
    RECT inside{r.left + stroke, r.top + stroke, r.right - stroke, r.bottom - stroke};
    SetDCBrushColor(dc, face);
    if (inside.right > inside.left && inside.bottom > inside.top)
        FillRect(dc, &inside, br);
    SetDCBrushColor(dc, old);
    if (!n)
        return true;
    auto paint = [=](double x, double y) {
        if (!rounded(x, y, w, h, n))
            return bg;
        return rounded(x - stroke, y - stroke, w - 2 * stroke, h - 2 * stroke, std::max(0, n - stroke))
                   ? face
                   : edge;
    };
    bool ok = true;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i) {
            int x = i ? w - n : 0, y = j ? h - n : 0;
            RECT corner{r.left + x, r.top + y, r.left + x + n, r.top + y + n};
            if (!RectVisible(dc, &corner))
                continue;
            ok = raster(dc, corner.left, corner.top, n, n,
                        [&](double a, double b) { return paint(a + x, b + y); }) &&
                 ok;
        }
    return ok;
}

inline bool checkbox_state(HDC dc, int x, int y, int size, int state, COLORREF bg, COLORREF face,
                           COLORREF border, COLORREF mark, bool circular = false, int stroke = 1) noexcept {
    return raster(dc, x, y, size, size, [=](double a, double b) {
        const double u = a * 16 / size, v = b * 16 / size;
        if (!rounded(u, v, 16, 16, circular ? 8 : 4))
            return bg;
        constexpr auto q = [](int n) { return 2.0 + n * 0.5; };
        using namespace check_geometry;
        if (state == 1 && (segment(u, v, q(ax), q(ay), q(bx), q(by), 0.8) ||
                           segment(u, v, q(bx), q(by), q(cx), q(cy), 0.8)))
            return mark;
        if (state == 2 && segment(u, v, 4, 8, 12, 8, 1.0))
            return mark;
        return rounded(u - stroke, v - stroke, 16 - 2 * stroke, 16 - 2 * stroke, (circular ? 8 : 4) - stroke)
                   ? face
                   : border;
    });
}

inline bool checkbox(HDC dc, int x, int y, int size, bool checked, COLORREF bg, COLORREF face,
                     COLORREF border, COLORREF mark) noexcept {
    return checkbox_state(dc, x, y, size, checked ? 1 : 0, bg, face, border, mark);
}

// Common antialiased switch, uses the same coverage rasterizer as the checkbox.
inline bool toggle(HDC dc, RECT rc, bool on, COLORREF bg, COLORREF track, COLORREF knob,
                   COLORREF focus = CLR_INVALID, int stroke = 1) noexcept {
    const int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w < h || h < 4)
        return false;
    return raster(dc, rc.left, rc.top, w, h, [=](double x, double y) {
        if (!rounded(x, y, w, h, h * .5))
            return bg;
        if (focus != CLR_INVALID &&
            !rounded(x - stroke, y - stroke, w - 2 * stroke, h - 2 * stroke, h * .5 - stroke))
            return focus;
        const double dx = x - (on ? w - h * .5 : h * .5), dy = y - h * .5, rad = h * .35;
        return dx * dx + dy * dy <= rad * rad ? knob : track;
    });
}

// Long pills rasterize only the endcaps. The interior uses one GDI fill.
inline void pill(HDC dc, RECT r, COLORREF bg, COLORREF ink, int radius) noexcept {
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0)
        return;
    int n = std::max(0, std::min({radius, w / 2, h / 2}));
    const auto old_color = SetDCBrushColor(dc, ink);

    struct RestoreColor {
        HDC dc;
        COLORREF color;

        ~RestoreColor() {
            SetDCBrushColor(dc, color);
        }
    } restore{dc, old_color};

    auto br = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
    if (!n) {
        FillRect(dc, &r, br);
        return;
    }
    if (h > w) {
        RECT mid{r.left, r.top + n, r.right, r.bottom - n};
        if (mid.bottom > mid.top)
            FillRect(dc, &mid, br);
        auto paint = [=](double x, double y) { return rounded(x, y, w, h, n) ? ink : bg; };
        if (!raster(dc, r.left, r.top, w, n, paint) ||
            !raster(dc, r.left, r.bottom - n, w, n,
                    [=](double x, double y) { return paint(x, y + h - n); })) {
            FillRect(dc, &r, br);
        }
        return;
    }
    RECT mid{r.left + n, r.top, r.right - n, r.bottom};
    if (mid.right > mid.left)
        FillRect(dc, &mid, br);
    auto paint = [=](double x, double y) { return rounded(x, y, w, h, n) ? ink : bg; };
    if (!raster(dc, r.left, r.top, n, h, paint) ||
        !raster(dc, r.right - n, r.top, n, h, [=](double x, double y) { return paint(x + w - n, y); })) {
        FillRect(dc, &r, br);
    }
}

inline void disc(HDC dc, int cx, int cy, int radius, COLORREF bg, COLORREF face, COLORREF border,
                 int stroke = 1, int dot = 0) noexcept {
    if (radius < 1)
        return;
    const int n = radius * 2;
    if (raster(dc, cx - radius, cy - radius, n, n, [=](double x, double y) {
            double dx = x - radius, dy = y - radius, d2 = dx * dx + dy * dy;
            int inner = std::max(0, radius - stroke);
            return d2 > radius * radius         ? bg
                   : d2 <= dot * dot && dot > 0 ? border
                   : d2 <= inner * inner        ? face
                                                : border;
        }))
        return;
    auto pen = SelectObject(dc, GetStockObject(DC_PEN));
    auto br = SelectObject(dc, GetStockObject(DC_BRUSH));
    SetDCPenColor(dc, border);
    SetDCBrushColor(dc, face);
    Ellipse(dc, cx - radius, cy - radius, cx + radius, cy + radius);
    if (br && br != HGDI_ERROR)
        SelectObject(dc, br);
    if (pen && pen != HGDI_ERROR)
        SelectObject(dc, pen);
}

// Common geometry for native trackbar, direct painter and dual range.
inline void slider(HDC dc, int left, int right, int y, int a, int b, int rad, int half, COLORREF bg,
                   COLORREF track, COLORREF ink, COLORREF face, COLORREF edge, bool dual, bool filled,
                   bool focus, bool pressed, bool upper = true) noexcept {
    if (right <= left || rad < 1)
        return;
    a = std::clamp(a, left, right);
    b = std::clamp(b, left, right);
    if (a > b)
        std::swap(a, b);
    pill(dc, {left, y - half, right, y + half}, bg, track, half);
    if (filled && b > a)
        pill(dc, {a, y - half, b, y + half}, track, ink, half);
    // Restore the track through transparent thumb corners via small local sampling.
    auto thumb = [&](int x, bool active) {
        int n = rad * 2;
        auto outline = active && focus ? ink : edge;
        if (!raster(dc, x - rad, y - rad, n, n, [=](double u, double v) {
                double dx = u - rad, dy = v - rad, d2 = dx * dx + dy * dy;
                int inner = std::max(1, rad - (active && focus ? 2 : 1));
                if (d2 <= inner * inner)
                    return active && pressed ? track : face;
                if (d2 <= rad * rad)
                    return outline;
                double xx = x + dx;
                return rounded(xx - left, dy + half, right - left, half * 2, half)
                           ? (filled && xx >= a && xx <= b ? ink : track)
                           : bg;
            }))
            disc(dc, x, y, rad, bg, face, outline);
    };
    if (dual && !upper) {
        thumb(b, false);
        thumb(a, true);
    } else {
        if (dual)
            thumb(a, false);
        thumb(b, true);
    }
}

inline void ring(HDC dc, RECT r, int thickness, double fraction, double phase, bool semi, unsigned segments,
                 bool round_caps, COLORREF bg, COLORREF track, COLORREF ink) noexcept {
    const int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0)
        return;
    const double pi = 3.14159265358979323846, sweep = semi ? pi : 2 * pi, start = semi ? -pi / 2 : 0;
    const double outer = std::min(w * .5, semi ? static_cast<double>(h) : h * .5) - 1;
    if (outer <= 1)
        return;
    const double thick = clamp(thickness, 1.0, outer), radius = outer - thick / 2, inner = outer - thick,
                 cx = w * .5, cy = semi ? outer + 1 : h * .5;
    const double end = phase + fraction * sweep;
    const double cap_ax = radius * std::sin(start + phase), cap_ay = radius * std::cos(start + phase),
                 cap_bx = radius * std::sin(start + end), cap_by = radius * std::cos(start + end);
    auto norm = [=](double a) {
        a = std::fmod(a, 2 * pi);
        return a < 0 ? a + 2 * pi : a;
    };
    auto paint = [=](double x, double y) {
        double dx = x - cx, dy = cy - y, rr = dx * dx + dy * dy;
        if (rr > outer * outer || rr < inner * inner)
            return bg;
        double a = norm(std::atan2(dx, dy) - start);
        if (semi && a > sweep)
            return bg;
        if (segments > 1) {
            double cell = sweep / segments, part = std::fmod(a, cell);
            if (part > cell * 0.78)
                return bg;
        }
        bool active = fraction >= 1 || (fraction > 0 && norm(a - phase) <= fraction * sweep);
        if (round_caps && segments == 1 && fraction > 0 && fraction < 1) {
            auto cap = [&](double ax, double ay) {
                double ex = dx - ax, ey = dy - ay;
                return ex * ex + ey * ey <= thick * thick / 4;
            };
            active = active || cap(cap_ax, cap_ay) || cap(cap_bx, cap_by);
        }
        return active ? ink : track;
    };
    const int x0 = std::max(0, static_cast<int>(std::floor(cx - outer))),
              x1 = std::min(w, static_cast<int>(std::ceil(cx + outer))),
              y0 = std::max(0, static_cast<int>(std::floor(cy - outer))),
              y1 = std::min(h, static_cast<int>(std::ceil(cy + (semi ? 0 : outer))));
    for (int y = y0; y < y1; y += 32)
        for (int x = x0; x < x1; x += 32) {
            int tw = std::min(32, x1 - x), th = std::min(32, y1 - y);
            RECT tile{r.left + x, r.top + y, r.left + x + tw, r.top + y + th};
            if (RectVisible(dc, &tile))
                raster(dc, tile.left, tile.top, tw, th,
                       [&](double a, double b) { return paint(a + x, b + y); });
        }
}
}
