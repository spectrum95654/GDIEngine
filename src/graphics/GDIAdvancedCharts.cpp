#include "GDIChart.hpp"
#include <cmath>
#include <vector>
#include <cwchar>
#include "GDIStroke.hpp"
#include "detail/GDIChartCoverage.hpp"

namespace gdi_engine {
namespace {
constexpr double pi = 3.14159265358979323846;

bool ok(HDC dc, RECT b) {
    return dc && b.right > b.left && b.bottom > b.top && RectVisible(dc, &b);
}

LONG yval(RECT b, double v, double lo, double hi) {
    return b.bottom - 1 - static_cast<LONG>(unit_ratio(v, lo, hi) * (b.bottom - b.top - 1) + .5);
}

void line(HDC dc, POINT a, POINT b, COLORREF color, int width = 1) {
    GdiOwner<HPEN> pen(width > 1 ? CreatePen(PS_SOLID, width, color) : nullptr);
    DcState s(dc);
    if (s) {
        SelectObject(dc, pen ? static_cast<HGDIOBJ>(pen.get()) : GetStockObject(DC_PEN));
        if (!pen)
            SetDCPenColor(dc, color);
        MoveToEx(dc, a.x, a.y, nullptr);
        LineTo(dc, b.x, b.y);
    }
}

using detail::chart_coverage::Point;
using detail::chart_coverage::Sector;
namespace coverage = detail::chart_coverage;

std::uint32_t rgb(COLORREF c) {
    return (std::uint32_t(GetRValue(c)) << 16) | (std::uint32_t(GetGValue(c)) << 8) | GetBValue(c);
}

Point polar(double x, double y, double r, double angle) {
    return {x + r * std::cos(angle), y + r * std::sin(angle)};
}

void stroke(HDC dc, RECT b, unsigned dpi, const Point *p, std::size_t n, COLORREF color,
            bool closed = false) {
    if (!n)
        return;
    SmoothStroke path(dc, b, dpi, color, {1, true});
    for (std::size_t i = 0; i < n; ++i)
        path.point({p[i].x - .5, p[i].y - .5});
    if (closed)
        path.point({p[0].x - .5, p[0].y - .5});
}

// Clip to the actual invalidated rectangle; retain only the existing raster DIB.
// Read the destination once to preserve grid/background under fractional pixels.
bool polygon_fill(HDC dc, RECT b, const Point *points, std::size_t n, COLORREF face) {
    if (n < 3)
        return true;
    RECT clip{};
    int kind = GetClipBox(dc, &clip);
    if (kind == NULLREGION)
        return true;
    if (kind == ERROR || !IntersectRect(&b, &b, &clip))
        return false;
    const int w = b.right - b.left, h = b.bottom - b.top;
    if (w > 4096 || h > 4096)
        return false;
    try {
        std::vector<std::uint8_t> mask(w);
        std::vector<double> crossings;
        crossings.reserve(n);
        detail::PaintDibLease lease;
        if (!lease.acquire(detail::raster_dib_slot(), dc, w, h, detail::raster_dib_budget))
            return false;
        auto &surf = lease.surface();
        if (!BitBlt(surf.dc(), 0, 0, w, h, dc, b.left, b.top, SRCCOPY) || !GdiFlush())
            return false;
        for (int y = 0; y < h; ++y) {
            coverage::polygon_row(points, n, b.left, b.top + y, w, mask.data(), crossings);
            coverage::blend_row(mask.data(), surf.bits() + std::size_t(y) * surf.width(), w, rgb(face));
        }
        return BitBlt(dc, b.left, b.top, w, h, surf.dc(), 0, 0, SRCCOPY) != FALSE;
    } catch (...) {
        return false;
    }
}

void fallback_polygon(HDC dc, const Point *p, std::size_t n, COLORREF color) {
    try {
        std::vector<POINT> pts;
        pts.reserve(n);
        for (std::size_t i = 0; i < n; ++i)
            pts.push_back({LONG(std::lround(p[i].x)), LONG(std::lround(p[i].y))});
        DcState g(dc);
        if (g) {
            SelectObject(dc, GetStockObject(NULL_PEN));
            SelectObject(dc, GetStockObject(DC_BRUSH));
            SetDCBrushColor(dc, color);
            Polygon(dc, pts.data(), int(pts.size()));
        }
    } catch (...) {}
}

void fill_polygon(HDC dc, RECT b, const Point *p, std::size_t n, COLORREF color) {
    if (!polygon_fill(dc, b, p, n, color))
        fallback_polygon(dc, p, n, color);
}

// Compose all sectors in a single opaque DIB, including their shared edges.
bool ring(HDC dc, RECT b, double x, double y, double r, double inner, const Sector *sectors, std::size_t n,
          COLORREF bg) {
    if (r <= 0 || n == 0)
        return true;
    RECT bounds{LONG(std::floor(x - r)), LONG(std::floor(y - r)), LONG(std::ceil(x + r)),
                LONG(std::ceil(y + r))},
        clip{};
    int kind = GetClipBox(dc, &clip);
    if (kind == NULLREGION)
        return true;
    if (kind == ERROR)
        return false;
    if (!IntersectRect(&bounds, &bounds, &b) || !IntersectRect(&bounds, &bounds, &clip))
        return true;
    int w = bounds.right - bounds.left, h = bounds.bottom - bounds.top;
    detail::PaintDibLease lease;
    if (!lease.acquire(detail::raster_dib_slot(), dc, w, h, detail::raster_dib_budget) || !GdiFlush())
        return false;
    auto &surf = lease.surface();
    if (n == 1 && sectors[0].end >= 2 * pi) {
        try {
            std::vector<std::uint8_t> mask(w);
            detail::CoverageColors palette{};
            for (unsigned i = 0; i <= 16; ++i)
                palette[i] = coverage::blend_scalar(rgb(bg), sectors[0].color, i);
            for (int j = 0; j < h; ++j) {
                for (int i = 0; i < w; ++i)
                    mask[i] =
                        coverage::radial_mask(bounds.left + i + .5 - x, bounds.top + j + .5 - y, r, inner);
                detail::compose_coverage(mask.data(), surf.bits() + std::size_t(j) * surf.width(), w,
                                         palette);
            }
        } catch (...) {
            return false;
        }
    } else
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i)
                surf.bits()[std::size_t(j) * surf.width() + i] = coverage::ring_pixel(
                    bounds.left + i + .5 - x, bounds.top + j + .5 - y, r, inner, sectors, n, rgb(bg));
    return BitBlt(dc, bounds.left, bounds.top, w, h, surf.dc(), 0, 0, SRCCOPY) != FALSE;
}

void arc_fallback(HDC dc, double x, double y, double r, double inner, double begin, double end,
                  COLORREF color) {
    if (end <= begin || r <= 0)
        return;
    Point pts[514]{};
    int steps = std::clamp(int(std::ceil((end - begin) * std::sqrt(r * 2))), 2, 256);
    for (int i = 0; i <= steps; ++i) {
        double a = begin + (end - begin) * i / steps;
        pts[i] = polar(x, y, r, a);
        pts[2 * steps + 1 - i] = polar(x, y, inner, a);
    }
    fallback_polygon(dc, pts, 2 * (steps + 1), color);
}

COLORREF from_rgb(std::uint32_t c) {
    return RGB((c >> 16) & 255, (c >> 8) & 255, c & 255);
}

void draw_ring(HDC dc, RECT b, double x, double y, double r, double inner, const Sector *s, std::size_t n,
               COLORREF bg) {
    if (!ring(dc, b, x, y, r, inner, s, n, bg)) {
        double start = 0;
        for (std::size_t i = 0; i < n; ++i) {
            arc_fallback(dc, x, y, r, inner, start - pi / 2, s[i].end - pi / 2, from_rgb(s[i].color));
            start = s[i].end;
        }
    }
}

}

void area_chart(HDC dc, RECT b, unsigned dpi, const Theme &t, const ChartSeriesView &s, int lo, int hi,
                const ChartViewport *view) noexcept {
    if (!ok(dc, b) || !s.values || !s.count || hi <= lo)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    fill(dc, b, t.background);
    for (int i = 1; i < 4; ++i) {
        LONG y = b.top + (b.bottom - b.top) * i / 4;
        line(dc, {b.left, y}, {b.right, y}, t.border);
    }
    std::size_t first = view ? std::min(view->first, s.count) : 0,
                n = view ? std::min(view->count, s.count - first) : s.count;
    if (!n)
        return;
    auto color = s.color == CLR_INVALID ? t.accent : s.color;
    auto shade = mix_color(t.background, color, 20);
    auto point = [&](std::size_t i) {
        return Point{b.left + .5 + (n > 1 ? double(i) * (b.right - b.left - 1) / double(n - 1) : 0),
                     b.bottom - .5 - unit_ratio(s.values[first + i], lo, hi) * (b.bottom - b.top - 1)};
    };
    // One polygon per contiguous valid run, without seams between trapezoids.
    if (n <= static_cast<std::size_t>(std::max<LONG>(1, (b.right - b.left) * 4))) {
        try {
            std::vector<Point> p;
            p.reserve(n + 2);
            std::size_t i = 0;
            while (i < n) {
                while (i < n && s.missing && s.missing[first + i])
                    ++i;
                auto start = i;
                while (i < n && (!s.missing || !s.missing[first + i]))
                    ++i;
                if (i - start < 2)
                    continue;
                p.clear();
                for (auto j = start; j < i; ++j)
                    p.push_back(point(j));
                p.push_back({p.back().x, double(b.bottom)});
                p.push_back({p.front().x, double(b.bottom)});
                RECT run{LONG(std::floor(p.front().x)), b.top, LONG(std::ceil(p[i - start - 1].x)), b.bottom};
                fill_polygon(dc, run, p.data(), p.size(), shade);
            }
        } catch (...) {}
    } else {
        for (LONG x = b.left; x < b.right; ++x) {
            auto i = static_cast<std::size_t>(double(x - b.left) * double(n - 1) /
                                              std::max<LONG>(1, b.right - b.left - 1));
            if (!s.missing || !s.missing[first + i])
                fill(dc, {x, yval(b, s.values[first + i], lo, hi), x + 1, b.bottom}, shade);
        }
    }
    ChartSeriesView visible{s.values + first, s.missing ? s.missing + first : nullptr, n, color};
    sparkline(dc, b, dpi, visible, lo, hi);
}

void circular_chart(HDC dc, RECT b, unsigned dpi, const Theme &t, const ChartSlice *a, std::size_t n,
                    bool ring, double hole) noexcept {
    if (!ok(dc, b) || !a || !n || n > 4096)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    fill(dc, b, t.background);
    double total = 0;
    for (std::size_t i = 0; i < n; ++i)
        if (std::isfinite(a[i].value) && a[i].value > 0)
            total += a[i].value;
    double r = std::min(b.right - b.left, b.bottom - b.top) / 2. - scale(3, dpi), x = (b.left + b.right) / 2.,
           y = (b.top + b.bottom) / 2.,
           inner = ring ? r * std::clamp(std::isfinite(hole) ? hole : .65, 0., .95) : 0.;
    if (!std::isfinite(total) || total <= 0) {
        Sector empty{2 * pi, rgb(t.border)};
        draw_ring(dc, b, x, y, r, inner, &empty, 1, t.background);
        return;
    }
    try {
        std::vector<Sector> sectors;
        sectors.reserve(n);
        double end = 0;
        for (std::size_t i = 0; i < n; ++i) {
            if (!std::isfinite(a[i].value) || a[i].value <= 0)
                continue;
            end += 2 * pi * (a[i].value / total);
            sectors.push_back(
                {std::min(2 * pi, end), rgb(a[i].color == CLR_INVALID ? t.accent : a[i].color)});
        }
        if (!sectors.empty()) {
            sectors.back().end = 2 * pi;
            draw_ring(dc, b, x, y, r, inner, sectors.data(), sectors.size(), t.background);
        }
    } catch (...) {}
}

void gauge_chart(HDC dc, RECT b, unsigned dpi, const Theme &t, HFONT f, double v, double lo, double hi,
                 COLORREF color, bool semi) noexcept {
    if (!ok(dc, b) || hi <= lo)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    fill(dc, b, t.background);
    double x = (b.left + b.right) / 2., y = semi ? b.bottom - scale(28, dpi) : (b.top + b.bottom) / 2.;
    double r = std::min((b.right - b.left) / 2., semi ? y - b.top : (b.bottom - b.top) / 2.) - scale(6, dpi);
    if (r < 5)
        return;
    double start = semi ? pi : pi * .75, span = semi ? pi : pi * 1.5, inner = std::max(0., r - scale(7, dpi));
    double angle_start = start + pi / 2;
    if (angle_start >= 2 * pi)
        angle_start -= 2 * pi; // gauge spans wrap through twelve o'clock
    const double amount = span * unit_ratio(v, lo, hi);
    Sector sectors[8]{};
    std::size_t count = 0; // split at 0 and sort intervals by their end

    struct Interval {
        double l, r;
        std::uint32_t c;
    };

    Interval intervals[4]{};
    int used = 0;
    auto add = [&](double l, double e, COLORREF c) {
        if (e <= l)
            return;
        while (l >= 2 * pi) {
            l -= 2 * pi;
            e -= 2 * pi;
        }
        if (e > 2 * pi) {
            intervals[used++] = {l, 2 * pi, rgb(c)};
            intervals[used++] = {0, e - 2 * pi, rgb(c)};
        } else
            intervals[used++] = {l, e, rgb(c)};
    };
    add(angle_start, angle_start + amount, color == CLR_INVALID ? t.accent : color);
    add(angle_start + amount, angle_start + span, t.border);
    std::sort(intervals, intervals + used, [](auto a, auto b) { return a.l < b.l; });
    double prev = 0;
    for (int i = 0; i < used; ++i) {
        if (intervals[i].l > prev)
            sectors[count++] = {intervals[i].l, rgb(t.background)};
        sectors[count++] = {intervals[i].r, intervals[i].c};
        prev = intervals[i].r;
    }
    if (prev < 2 * pi)
        sectors[count++] = {2 * pi, rgb(t.background)};
    draw_ring(dc, b, x, y, r, inner, sectors, count, t.background);
    {
        SmoothStroke ticks(dc, b, dpi, t.muted, {1, true});
        for (int i = 0; i <= 10; ++i) {
            double a = start + span * i / 10;
            auto p = polar(x, y, inner - 2, a), q = polar(x, y, std::max(0., inner - scale(5, dpi)), a);
            ticks.point({p.x - .5, p.y - .5});
            ticks.point({q.x - .5, q.y - .5});
            ticks.gap();
        }
    }
    wchar_t value[64]{};
    if (std::isfinite(v))
        swprintf_s(value, 64, L"%.1f", v);
    else
        wcscpy_s(value, 64, L"—");
    DrawContext c(dc, dpi, t);
    c.text({b.left, LONG(y - scale(18, dpi)), b.right, LONG(y + scale(18, dpi))}, value, f, t.text,
           DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void chart_inspection(HDC dc, RECT b, unsigned dpi, const Theme &t, HFONT f, const ChartSeriesView &s, int lo,
                      int hi, const ChartViewport &v, std::size_t i) noexcept {
    if (!ok(dc, b) || !s.values || i >= s.count || i < v.first || i - v.first >= v.count || !v.count ||
        hi <= lo)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    LONG x = b.left + static_cast<LONG>(
                          v.count > 1 ? double(i - v.first) * (b.right - b.left - 1) / (v.count - 1) : 0);
    line(dc, {x, b.top}, {x, b.bottom}, t.muted);
    wchar_t text[80]{};
    if (s.missing && s.missing[i])
        swprintf_s(text, 80, L"#%zu: —", i + 1);
    else
        swprintf_s(text, 80, L"#%zu: %d", i + 1, s.values[i]);
    LONG w = std::min<LONG>(b.right - b.left, scale(100, dpi)),
         left = std::clamp<LONG>(x + scale(4, dpi), b.left, b.right - w);
    RECT label{left, b.top, left + w, std::min<LONG>(b.bottom, b.top + scale(24, dpi))};
    paint_rounded_frame(dc, label, scale(4, dpi), t.background, t.surface, t.border);
    DrawContext(dc, dpi, t)
        .text(label, text, f, t.text, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void chart_reference(HDC dc, RECT b, unsigned, const Theme &t, int v, int lo, int hi,
                     COLORREF color) noexcept {
    if (!ok(dc, b) || hi <= lo || v < lo || v > hi)
        return;
    auto y = yval(b, v, lo, hi);
    line(dc, {b.left, y}, {b.right, y}, color == CLR_INVALID ? t.muted : color);
}

void radar_chart(HDC dc, RECT b, unsigned dpi, const Theme &t, const double *a, std::size_t n,
                 COLORREF color) noexcept {
    if (!ok(dc, b) || !a || n < 3 || n > 64)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    fill(dc, b, t.background);
    double x = (b.left + b.right) / 2., y = (b.top + b.bottom) / 2.,
           r = std::min(b.right - b.left, b.bottom - b.top) / 2. - scale(5, dpi);
    if (r <= 0)
        return;
    Point p[64]{};
    {
        SmoothStroke grid(dc, b, dpi, t.border, {1, true});
        for (int level = 4; level >= 1; --level) {
            for (std::size_t i = 0; i <= n; ++i) {
                auto q = polar(x, y, r * level / 4, -pi / 2 + 2 * pi * (i % n) / n);
                grid.point({q.x - .5, q.y - .5});
            }
            grid.gap();
        }
        for (std::size_t i = 0; i < n; ++i) {
            double angle = -pi / 2 + 2 * pi * i / n;
            auto q = polar(x, y, r, angle);
            grid.point({x - .5, y - .5});
            grid.point({q.x - .5, q.y - .5});
            grid.gap();
            p[i] = polar(x, y, r * unit_ratio(a[i], 0, 1), angle);
        }
    }
    if (color == CLR_INVALID)
        color = t.accent;
    fill_polygon(dc, b, p, n, mix_color(t.background, color, 20));
    stroke(dc, b, dpi, p, n, color, true);
}

void heatmap_chart(HDC dc, RECT b, unsigned dpi, const Theme &t, const double *a, int rows, int cols,
                   double lo, double hi, COLORREF cold, COLORREF hot) noexcept {
    if (!ok(dc, b) || !a || rows < 1 || cols < 1 || rows > 512 || cols > 512 || hi <= lo)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    fill(dc, b, t.background);
    int gap = std::max(0, scale(1, dpi));
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x) {
            RECT r{b.left + LONG(std::int64_t(b.right - b.left) * x / cols),
                   b.top + LONG(std::int64_t(b.bottom - b.top) * y / rows),
                   b.left + LONG(std::int64_t(b.right - b.left) * (x + 1) / cols),
                   b.top + LONG(std::int64_t(b.bottom - b.top) * (y + 1) / rows)};
            if (r.right > r.left && r.bottom > r.top) {
                r.right -= std::min<LONG>(gap, r.right - r.left - 1);
                r.bottom -= std::min<LONG>(gap, r.bottom - r.top - 1);
                fill(dc, r,
                     std::isfinite(a[y * cols + x])
                         ? mix_color(cold, hot, unsigned(unit_ratio(a[y * cols + x], lo, hi) * 100))
                         : t.disabled);
            }
        }
}

void stacked_chart(HDC dc, RECT b, unsigned dpi, const Theme &t, const double *a, int bars, int series,
                   const COLORREF *colors, double max) noexcept {
    if (!ok(dc, b) || !a || bars < 1 || bars > 4096 || series < 1 || series > 64 || !std::isfinite(max) ||
        max <= 0)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    fill(dc, b, t.background);
    for (int i = 0; i < bars; ++i) {
        LONG l = b.left + LONG(std::int64_t(b.right - b.left) * i / bars),
             r = b.left + LONG(std::int64_t(b.right - b.left) * (i + 1) / bars);
        if (r <= l)
            continue;
        r -= std::min<LONG>(scale(2, dpi), r - l - 1);
        double sum = 0;
        for (int j = 0; j < series; ++j) {
            double v = a[i * series + j];
            if (!std::isfinite(v) || v <= 0)
                continue;
            auto bottom = b.bottom - LONG(std::lround(unit_ratio(sum, 0, max) * (b.bottom - b.top)));
            sum = std::min(max, sum + v);
            auto top = b.bottom - LONG(std::lround(unit_ratio(sum, 0, max) * (b.bottom - b.top)));
            if (bottom > top)
                fill(dc, {l, top, r, bottom}, colors ? colors[j] : t.accent);
        }
    }
}

void histogram_chart(HDC dc, RECT b, unsigned dpi, const Theme &t, const double *bins, std::size_t n,
                     double max, COLORREF color) noexcept {
    if (n > 4096)
        return;
    if (color == CLR_INVALID)
        color = t.accent;
    stacked_chart(dc, b, dpi, t, bins, static_cast<int>(n), 1, &color, max);
}
}

namespace gdi_engine {
void scatter_chart(HDC dc, RECT b, unsigned dpi, const Theme &t, const TechnicalPoint *p, std::size_t n,
                   const TechnicalAxis &x, const TechnicalAxis &y, COLORREF ink) noexcept {
    if (!ok(dc, b) || !p || !x.valid() || !y.valid() || n > 1000000)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    fill(dc, b, t.background);
    int inset = std::max(2, scale(6, dpi));
    InflateRect(&b, -inset, -inset);
    if (b.right <= b.left || b.bottom <= b.top)
        return;
    for (int i = 0; i <= 4; ++i) {
        LONG xx = b.left + (b.right - b.left - 1) * i / 4, yy = b.top + (b.bottom - b.top - 1) * i / 4;
        line(dc, {xx, b.top}, {xx, b.bottom}, t.border);
        line(dc, {b.left, yy}, {b.right, yy}, t.border);
    }
    SmoothStroke points(dc, b, dpi, ink == CLR_INVALID ? t.accent : ink, {4, true});
    Box box{int(b.left), int(b.top), int(b.right - b.left), int(b.bottom - b.top)};
    for (std::size_t i = 0; i < n; ++i) {
        TechnicalPoint q;
        if (scatter_position(p[i], x, y, box, q))
            points.dot({q.x, q.y});
    }
}

void polar_chart(HDC dc, RECT b, unsigned dpi, const Theme &t, const TechnicalPoint *p, std::size_t n,
                 const TechnicalAxis &radial, COLORREF ink) noexcept {
    if (!ok(dc, b) || !p || !radial.valid() || n > 1000000)
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    fill(dc, b, t.background);
    int inset = std::max(2, scale(6, dpi));
    InflateRect(&b, -inset, -inset);
    if (b.right <= b.left || b.bottom <= b.top)
        return;
    Box box{int(b.left), int(b.top), int(b.right - b.left), int(b.bottom - b.top)};
    TechnicalAxis normalized{0, 1};
    TechnicalPoint center;
    polar_position(0, 0, normalized, box, center);
    {
        SmoothStroke grid(dc, b, dpi, t.border, {1, true});
        for (int level = 1; level <= 4; ++level) {
            for (int i = 0; i <= 96; ++i) {
                TechnicalPoint q;
                polar_position(2 * technical_pi * i / 96, level / 4., normalized, box, q);
                grid.point({q.x, q.y});
            }
            grid.gap();
        }
        for (int i = 0; i < 8; ++i) {
            TechnicalPoint q;
            polar_position(technical_pi * i / 4, 1, normalized, box, q);
            grid.point({center.x, center.y});
            grid.point({q.x, q.y});
            grid.gap();
        }
    }
    SmoothStroke stroke(dc, b, dpi, ink == CLR_INVALID ? t.accent : ink, {1.5, true});
    for (std::size_t i = 0; i < n; ++i) {
        TechnicalPoint q;
        if (polar_position(p[i].x, p[i].y, radial, box, q))
            stroke.point({q.x, q.y});
        else
            stroke.gap();
    }
}
}

namespace gdi_engine {
void scientific_chart(HDC dc, RECT bounds, unsigned dpi, const Theme &t, HFONT font, const ScientificAxis &x,
                      const ScientificAxis *y, unsigned axes, const ScientificSeries *series,
                      std::size_t count, const ScientificArrow *arrows, std::size_t arrow_count,
                      const ScientificBand *bands, std::size_t band_count) noexcept {
    if (!ok(dc, bounds) || !x.range.valid() || !y || axes < 1 || axes > 4 || count > 32 ||
        arrow_count > 4096 || band_count > 64 || (count && !series) || (arrow_count && !arrows) ||
        (band_count && !bands))
        return;
    for (unsigned i = 0; i < axes; ++i)
        if (!y[i].range.valid())
            return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, bounds.left, bounds.top, bounds.right, bounds.bottom);
    fill(dc, bounds, t.background);
    int gutter = scale(43, dpi), bottom = scale(30, dpi);
    RECT b{bounds.left + gutter, bounds.top + scale(14, dpi),
           bounds.right - gutter * int(axes - 1) - scale(4, dpi), bounds.bottom - bottom};
    if (b.right - b.left < 8 || b.bottom - b.top < 8)
        return;
    Box plot{int(b.left), int(b.top), int(b.right - b.left), int(b.bottom - b.top)};
    DrawContext c(dc, dpi, t);
    auto ink = [&](COLORREF color) { return color == CLR_INVALID ? t.accent : color; };
    for (std::size_t i = 0; i < band_count; ++i) {
        const auto &band = bands[i];
        Box a;
        if (band.axis < axes && scientific_band(y[band.axis].range, band.minimum, band.maximum, plot, a))
            fill(dc, {a.x, a.y, a.x + a.width, a.y + a.height}, mix_color(t.background, ink(band.color), 20));
    }
    auto tick = [](const TechnicalAxis &a, double u) {
        return a.scale == TechnicalScale::Logarithmic
                   ? std::exp(std::log(a.minimum) * (1 - u) + std::log(a.maximum) * u)
                   : a.minimum * (1 - u) + a.maximum * u;
    };
    auto label = [&](RECT r, double v, COLORREF color) {
        wchar_t buf[32]{};
        swprintf_s(buf, 32, L"%.4g", v);
        c.text(r, buf, font, color, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    };
    for (int j = 0; j <= 4; ++j) {
        LONG px = b.left + (b.right - b.left - 1) * j / 4, py = b.bottom - 1 - (b.bottom - b.top - 1) * j / 4;
        line(dc, {px, b.top}, {px, b.bottom}, t.border);
        line(dc, {b.left, py}, {b.right, py}, t.border);
        label({px - gutter / 2, b.bottom, px + gutter / 2, b.bottom + scale(14, dpi)}, tick(x.range, j / 4.),
              t.text);
        for (unsigned i = 0; i < axes; ++i) {
            LONG l = i == 0 ? bounds.left : b.right + gutter * int(i - 1);
            label({l, py - scale(7, dpi), l + gutter, py + scale(7, dpi)}, tick(y[i].range, j / 4.),
                  ink(y[i].color));
        }
    }
    if (x.label)
        c.text({b.left, b.bottom + scale(14, dpi), b.right, bounds.bottom}, x.label, font, t.text,
               DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
    for (unsigned i = 0; i < axes; ++i) {
        LONG l = i == 0 ? bounds.left : b.right + gutter * int(i - 1);
        if (y[i].label)
            c.text({l, bounds.top, l + gutter, b.top}, y[i].label, font, ink(y[i].color),
                   DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        if (i)
            line(dc, {l, b.top}, {l, b.bottom}, ink(y[i].color));
    }
    DcState clipped(dc);
    if (!clipped)
        return;
    IntersectClipRect(dc, b.left, b.top, b.right, b.bottom);
    for (std::size_t i = 0; i < count; ++i) {
        const auto &s = series[i];
        if (s.axis >= axes || !s.points || s.count > 65536)
            continue;
        SmoothStroke stroke(dc, b, dpi, ink(s.color), {1.5, true});
        auto emit = [&](ScientificVertex v) {
            if (!v.valid) {
                stroke.gap();
                return;
            }
            if (s.connected)
                stroke.point({v.position.x, v.position.y});
            else
                stroke.dot({v.position.x, v.position.y});
        };
        if (s.cache && s.cache->prepare(s.points, s.count, s.revision, x.range, y[s.axis].range, plot)) {
            for (auto v : s.cache->vertices())
                emit(v);
        } else
            for (std::size_t j = 0; j < s.count; ++j) {
                ScientificVertex v;
                v.valid = scatter_position(s.points[j], x.range, y[s.axis].range, plot, v.position);
                emit(v);
            }
    }
    for (std::size_t i = 0; i < arrow_count; ++i) {
        const auto &a = arrows[i];
        TechnicalPoint p, q;
        if (a.axis >= axes || !scatter_position(a.vector.from, x.range, y[a.axis].range, plot, p) ||
            !scatter_position(a.vector.to, x.range, y[a.axis].range, plot, q))
            continue;
        double dx = q.x - p.x, dy = q.y - p.y, length = std::hypot(dx, dy);
        if (length < 1)
            continue;
        double head = std::min(double(scale(8, dpi)), length * .4), ux = dx / length, uy = dy / length;
        SmoothStroke path(dc, b, dpi, ink(a.color), {1.5, true});
        path.point({p.x, p.y});
        path.point({q.x, q.y});
        path.gap();
        path.point({q.x - head * (ux + uy * .5), q.y - head * (uy - ux * .5)});
        path.point({q.x, q.y});
        path.point({q.x - head * (ux - uy * .5), q.y - head * (uy + ux * .5)});
    }
}
}
