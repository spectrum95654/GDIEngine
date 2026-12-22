#pragma once
#include "GDITechnicalModel.hpp"

namespace gdi_engine {
// Series and vector data are borrowed. The owner increments revision whenever
// any coordinate changes. Each cache instance belongs to one series/owner.
struct ScientificVertex {
    TechnicalPoint position{};
    bool valid = false;
};

class ScientificGeometry {
    std::vector<ScientificVertex> points_;
    const TechnicalPoint *source_ = nullptr;
    std::size_t count_ = 0;
    std::uint64_t revision_ = 0;
    Box bounds_{};
    TechnicalAxis x_{}, y_{};
    bool ready_ = false;
    std::uint64_t builds_ = 0;

    static bool equal(TechnicalAxis a, TechnicalAxis b) noexcept {
        return a.minimum == b.minimum && a.maximum == b.maximum && a.scale == b.scale;
    }

public:
    bool prepare(const TechnicalPoint *p, std::size_t n, std::uint64_t revision, TechnicalAxis x,
                 TechnicalAxis y, Box bounds) noexcept {
        if ((n && !p) || n > 65536 || !x.valid() || !y.valid() || bounds.width <= 0 || bounds.height <= 0)
            return false;
        if (ready_ && source_ == p && count_ == n && revision_ == revision && bounds_ == bounds &&
            equal(x_, x) && equal(y_, y))
            return true;
        try {
            points_.resize(n);
            for (std::size_t i = 0; i < n; ++i) {
                auto &q = points_[i];
                q.valid = scatter_position(p[i], x, y, bounds, q.position);
            }
            source_ = p;
            count_ = n;
            revision_ = revision;
            bounds_ = bounds;
            x_ = x;
            y_ = y;
            ready_ = true;
            ++builds_;
            return true;
        } catch (...) {
            ready_ = false;
            return false;
        }
    }

    const std::vector<ScientificVertex> &vertices() const noexcept {
        return points_;
    }

    std::uint64_t builds() const noexcept {
        return builds_;
    }

    std::size_t bytes() const noexcept {
        return points_.capacity() * sizeof(ScientificVertex);
    }

    void clear() noexcept {
        std::vector<ScientificVertex>().swap(points_);
        ready_ = false;
        source_ = nullptr;
        count_ = 0;
    }
};

struct ScientificVector {
    TechnicalPoint from{}, to{};
};

inline bool scientific_band(TechnicalAxis axis, double lo, double hi, Box plot, Box &out) noexcept {
    if (!axis.valid() || !std::isfinite(lo) || !std::isfinite(hi) || hi < lo || hi < axis.minimum ||
        lo > axis.maximum || plot.width <= 0 || plot.height <= 0)
        return false;
    double a, b;
    if (!axis.normalize(std::max(lo, axis.minimum), a) || !axis.normalize(std::min(hi, axis.maximum), b))
        return false;
    int top = int(std::floor((1 - b) * (plot.height - 1))),
        bottom = int(std::ceil((1 - a) * (plot.height - 1))) + 1;
    out = {plot.x, plot.y + top, plot.width, bottom - top};
    return true;
}
}
