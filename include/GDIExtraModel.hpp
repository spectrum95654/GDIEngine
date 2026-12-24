#pragma once
#include "GDILayout.hpp"

namespace gdi_engine {
// Pure geometry/state, shared by the two-thumb control and tests.
struct RangeValues {
    int minimum = 0, maximum = 100, lower = 20, upper = 80, step = 1;

    constexpr bool valid() const noexcept {
        return minimum < maximum && lower >= minimum && upper <= maximum && lower <= upper && step > 0;
    }

    constexpr bool move(bool high, int value) noexcept {
        if (!valid())
            return false;
        auto &v = high ? upper : lower;
        int next = std::clamp(value, high ? lower : minimum, high ? maximum : upper);
        bool changed = v != next;
        v = next;
        return changed;
    }

    constexpr bool advance(bool high, int direction) noexcept {
        if (!valid())
            return false;
        const auto v =
            static_cast<std::int64_t>(high ? upper : lower) + static_cast<std::int64_t>(step) * direction;
        return move(high, static_cast<int>(std::clamp<std::int64_t>(v, minimum, maximum)));
    }

    constexpr int at(int x, int width) const noexcept {
        return valid() ? slider_value_at(x, minimum, maximum, width) : minimum;
    }
};

constexpr int segment_edge(int width, int index, int count) noexcept {
    return width > 0 && count > 0
               ? static_cast<int>(static_cast<std::int64_t>(width) * std::clamp(index, 0, count) / count)
               : 0;
}

constexpr int segment_hit(int width, int x, int count) noexcept {
    if (width <= 0 || x < 0 || x >= width || count <= 0)
        return -1;
    return static_cast<int>(((static_cast<std::int64_t>(x) + 1) * count - 1) / width);
}
enum class NoticeKind { Info, Success, Warning, Error, Inactive };

// Thresholds expressed on the caller's scale; direction can be reversed for battery.
constexpr NoticeKind capacity_kind(int value, int warning, int critical,
                                   bool higher_is_worse = true) noexcept {
    if (higher_is_worse)
        return value >= critical  ? NoticeKind::Error
               : value >= warning ? NoticeKind::Warning
                                  : NoticeKind::Info;
    return value <= critical  ? NoticeKind::Error
           : value <= warning ? NoticeKind::Warning
                              : NoticeKind::Success;
}
}
