#pragma once
#include <algorithm>
#include <array>
#include <cstddef>

namespace gdi_engine::detail {
// Common extrema reducer. Keeps values alongside their original indices so a
// ring-buffer source is read only once per sample. No allocation or callbacks
// beyond synchronous emission. Identical extrema indices are emitted once.
template <class Value> class PixelBucket {
    struct Sample {
        std::size_t index;
        Value value;
    };

    Sample first_{}, last_{}, lo_{}, hi_{};
    int column_ = 0;
    bool active_ = false;

public:
    template <class Point> void flush(Point &point) {
        if (!active_)
            return;
        std::array<Sample, 4> order{first_, lo_, hi_, last_};
        std::sort(order.begin(), order.end(),
                  [](const Sample &a, const Sample &b) { return a.index < b.index; });
        auto previous = static_cast<std::size_t>(-1);
        for (const auto &sample : order) {
            if (sample.index != previous)
                point(column_, sample.value);
            previous = sample.index;
        }
        active_ = false;
    }

    template <class Point> void push(int column, std::size_t index, Value value, Point &point) {
        Sample sample{index, value};
        if (!active_ || column != column_) {
            flush(point);
            first_ = last_ = lo_ = hi_ = sample;
            column_ = column;
            active_ = true;
            return;
        }
        last_ = sample;
        if (value < lo_.value)
            lo_ = sample;
        if (value > hi_.value)
            hi_ = sample;
    }
};
}
