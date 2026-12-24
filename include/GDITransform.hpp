#pragma once
#include <cmath>
#include <limits>

namespace gdi_engine {
struct Point2D {
    double x = 0, y = 0;
};

// Column-vector affine convention: (a*b).map(p) == a.map(b.map(p)).
struct Transform2D {
    double m11 = 1, m12 = 0, m21 = 0, m22 = 1, dx = 0, dy = 0;

    static constexpr Transform2D translation(double x, double y) noexcept {
        return {1, 0, 0, 1, x, y};
    }

    static constexpr Transform2D scaling(double x, double y) noexcept {
        return {x, 0, 0, y, 0, 0};
    }

    static Transform2D rotation(double radians) noexcept {
        auto c = std::cos(radians), s = std::sin(radians);
        return {c, -s, s, c, 0, 0};
    }

    bool valid() const noexcept {
        return std::isfinite(m11) && std::isfinite(m12) && std::isfinite(m21) && std::isfinite(m22) &&
               std::isfinite(dx) && std::isfinite(dy);
    }

    constexpr Point2D map(Point2D p) const noexcept {
        return {m11 * p.x + m12 * p.y + dx, m21 * p.x + m22 * p.y + dy};
    }

    constexpr Transform2D operator*(Transform2D b) const noexcept {
        return {m11 * b.m11 + m12 * b.m21, m11 * b.m12 + m12 * b.m22,    m21 * b.m11 + m22 * b.m21,
                m21 * b.m12 + m22 * b.m22, m11 * b.dx + m12 * b.dy + dx, m21 * b.dx + m22 * b.dy + dy};
    }

    bool inverse(Transform2D &out) const noexcept {
        if (!valid())
            return false;
        double d = m11 * m22 - m12 * m21;
        if (!std::isfinite(d) || d == 0)
            return false;
        Transform2D t{m22 / d, -m12 / d, -m21 / d, m11 / d, 0, 0};
        auto p = t.map({-dx, -dy});
        t.dx = p.x;
        t.dy = p.y;
        if (!t.valid())
            return false;
        out = t;
        return true;
    }
};
}
