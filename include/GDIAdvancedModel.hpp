#pragma once
#include "detail/GDIPixelBucket.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace gdi_engine {
// Disjoint half-open ranges. Select-all is one range, not a bit per record.
class RowSelection {
    struct Range {
        int first, last;
    };

    std::vector<Range> ranges_;

public:
    bool contains(int row) const noexcept {
        auto it = std::upper_bound(ranges_.begin(), ranges_.end(), row,
                                   [](int v, const Range &r) { return v < r.first; });
        return it != ranges_.begin() && row < (--it)->last;
    }

    std::int64_t count() const noexcept {
        std::int64_t n = 0;
        for (auto r : ranges_)
            n += r.last - r.first;
        return n;
    }

    template <class Visit> bool visit(Visit &&visitor) const noexcept {
        for (const auto &r : ranges_)
            if (!visitor(r.first, r.last))
                return false;
        return true;
    }

    void clear() noexcept {
        ranges_.clear();
    }

    void trim(int count) noexcept {
        count = std::max(0, count);
        while (!ranges_.empty() && ranges_.back().first >= count)
            ranges_.pop_back();
        if (!ranges_.empty())
            ranges_.back().last = std::min(count, ranges_.back().last);
    }

    // Strong exception guarantee, including when an interval is split.
    bool set(int first, int last, bool on) noexcept {
        if (first < 0 || last <= first)
            return false;
        try {
            std::vector<Range> next;
            next.reserve(ranges_.size() + 1);
            bool inserted = false;
            for (auto r : ranges_) {
                if (on) {
                    if (r.last < first)
                        next.push_back(r);
                    else if (r.first > last) {
                        if (!inserted) {
                            next.push_back({first, last});
                            inserted = true;
                        }
                        next.push_back(r);
                    } else {
                        first = std::min(first, r.first);
                        last = std::max(last, r.last);
                    }
                } else {
                    if (r.last <= first || r.first >= last)
                        next.push_back(r);
                    else {
                        if (r.first < first)
                            next.push_back({r.first, first});
                        if (r.last > last)
                            next.push_back({last, r.last});
                    }
                }
            }
            if (on && !inserted)
                next.push_back({first, last});
            ranges_.swap(next);
            return true;
        } catch (...) {
            return false;
        }
    }

    bool replace(int first, int last) noexcept {
        if (first < 0 || last <= first)
            return false;
        try {
            if (ranges_.empty())
                ranges_.push_back({first, last});
            else {
                ranges_[0] = {first, last};
                ranges_.resize(1);
            }
            return true;
        } catch (...) {
            return false;
        }
    }
};

// First/last/min/max in chronological order per pixel and uninterrupted run.
// No copied samples, no heap allocation, 64-bit index products.
template <class Point, class Break>
void series_pixels(const int *values, const unsigned char *missing, std::size_t count, std::size_t axis_count,
                   int width, Point point, Break gap) {
    if (!values || !count || count > axis_count || axis_count > INT32_MAX || width < 0)
        return;
    detail::PixelBucket<int> bucket;
    for (std::size_t i = 0; i < count; ++i) {
        if (missing && missing[i]) {
            bucket.flush(point);
            gap();
            continue;
        }
        const int x = axis_count > 1
                          ? static_cast<int>(static_cast<std::int64_t>(i) * width / (axis_count - 1))
                          : width / 2;
        bucket.push(x, i, values[i], point);
    }
    bucket.flush(point);
}

constexpr int tab_at(int x, int width, int count) noexcept {
    return x >= 0 && x < width && count > 0 ? static_cast<int>(static_cast<std::int64_t>(x) * count / width)
                                            : -1;
}

constexpr int tab_edge(int index, int width, int count) noexcept {
    return count > 0 ? static_cast<int>((static_cast<std::int64_t>(index) * width + count - 1) / count) : 0;
}
}
