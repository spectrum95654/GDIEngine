#pragma once
// Port of PredatorNative 0.5.85 temperature_history.hpp and history_graph.hpp.
// By Abel Elias Ledo Amachi. Caller supplies timestamps and readings; no timer.
#include "detail/GDIPixelBucket.hpp"
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <limits>

namespace gdi_engine {
inline constexpr std::array<unsigned, 8> history_ranges{30, 60, 120, 300, 600, 900, 1800, 3600};

struct HistorySample {
    std::uint64_t tick = 0;
    unsigned value = 0;
};

// Compact ring (6 bytes/sample plus metadata). Zero is a gap, as in PredatorNative.
template <std::size_t Capacity = 3602> class HistorySeries {
    static_assert(Capacity > 0, "History capacity must be positive");
    std::array<std::uint32_t, Capacity> ticks_{};
    std::array<std::uint16_t, Capacity> values_{};
    std::uint64_t origin_ = 0;
    std::size_t head_ = 0, count_ = 0;

public:
    std::size_t size() const noexcept {
        return count_;
    }

    HistorySample at(std::size_t i) const noexcept {
        if (i >= count_)
            return {};
        const auto index = (head_ + Capacity - count_ + i) % Capacity;
        return {origin_ + ticks_[index], values_[index]};
    }

    std::size_t first_at_or_after(std::uint64_t tick) const noexcept {
        std::size_t lo = 0, hi = count_;
        while (lo < hi) {
            auto mid = lo + (hi - lo) / 2;
            if (at(mid).tick < tick)
                lo = mid + 1;
            else
                hi = mid;
        }
        return lo;
    }

    bool add(std::uint64_t tick, unsigned value) noexcept {
        if (count_ && tick < at(count_ - 1).tick)
            return false;
        if (value > 65535u)
            value = 0;
        if (count_ && tick == at(count_ - 1).tick) {
            auto &v = values_[(head_ + Capacity - 1) % Capacity];
            if (v == value)
                return false;
            v = static_cast<std::uint16_t>(value);
            return true;
        }
        if (!count_ || tick - origin_ > UINT32_MAX) {
            head_ = count_ = 0;
            origin_ = tick;
        }
        ticks_[head_] = static_cast<std::uint32_t>(tick - origin_);
        values_[head_] = static_cast<std::uint16_t>(value);
        head_ = (head_ + 1) % Capacity;
        if (count_ < Capacity)
            ++count_;
        return true;
    }

    bool gap(std::uint64_t tick) noexcept {
        return count_ && at(count_ - 1).value && add(tick, 0);
    }
};

// Emits the first/last and both extrema of each pixel column in chronological
// order, like PredatorNative; breaks lines at missing samples. No allocation.
// span_ms is bounded to UINT32_MAX for safe integer coordinate math.
template <std::size_t N, class Point, class Break>
void history_pixels(const HistorySeries<N> &s, std::uint64_t now, std::uint32_t span_ms, int width,
                    Point point, Break gap) {
    if (!span_ms || width <= 0)
        return;
    const auto start = now > span_ms ? now - span_ms : 0;
    detail::PixelBucket<unsigned> bucket;
    for (auto i = s.first_at_or_after(start); i < s.size(); ++i) {
        const auto p = s.at(i);
        if (p.tick > now)
            break;
        if (!p.value) {
            bucket.flush(point);
            gap();
            continue;
        }
        const int x = width - static_cast<int>((now - p.tick) * static_cast<std::uint64_t>(width) / span_ms);
        bucket.push(x, i, p.value, point);
    }
    bucket.flush(point);
}

using TemperatureSeries = HistorySeries<>;

struct TemperatureHistory {
    std::array<TemperatureSeries, 3> channels{};
    unsigned range = 300;

    bool add(unsigned c, std::uint64_t tick, unsigned v) noexcept {
        return c < channels.size() && channels[c].add(tick, v);
    }

    bool gap(std::uint64_t tick) noexcept {
        bool changed = false;
        for (auto &s : channels)
            changed = s.gap(tick) || changed;
        return changed;
    }
};
}
