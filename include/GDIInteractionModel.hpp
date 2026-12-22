#pragma once
#include <algorithm>
#include <cstdint>

namespace gdi_engine {
// Saturating integer arithmetic, including INT_MIN and INT_MAX.
constexpr int stepped_value(int value, int minimum, int maximum, int step, int direction) noexcept {
    if (minimum > maximum || step <= 0 || direction == 0)
        return value;
    const auto base = std::clamp(value, minimum, maximum);
    const auto next = static_cast<std::int64_t>(base) +
                      (direction > 0 ? static_cast<std::int64_t>(step) : -static_cast<std::int64_t>(step));
    return static_cast<int>(
        std::clamp(next, static_cast<std::int64_t>(minimum), static_cast<std::int64_t>(maximum)));
}

// Accumulate precision-wheel deltas independently per axis. A full detent
// is 120 units; opposite partial deltas cancel without changing the value.
struct WheelStep {
    int steps = 0, remainder = 0;
};

constexpr WheelStep wheel_step(int remainder, int delta) noexcept {
    const auto total = static_cast<std::int64_t>(std::clamp(remainder, -119, 119)) + delta;
    return {static_cast<int>(total / 120), static_cast<int>(total % 120)};
}

// One line per detent, with a single saturating update for multi-detent events.
constexpr int slider_steps(int value, int minimum, int maximum, int line, int steps) noexcept {
    if (minimum > maximum || line <= 0 || steps == 0)
        return value;
    const auto next = static_cast<std::int64_t>(std::clamp(value, minimum, maximum)) +
                      static_cast<std::int64_t>(line) * steps;
    return static_cast<int>(
        std::clamp(next, static_cast<std::int64_t>(minimum), static_cast<std::int64_t>(maximum)));
}

// Return -1 if no selectable item; from -1, Up starts at the last row.
template <class Valid> constexpr int menu_step(int count, int from, int direction, Valid valid) noexcept {
    if (count <= 0 || !direction)
        return -1;
    int i = from >= 0 && from < count ? from : (direction > 0 ? count - 1 : 0);
    for (int n = 0; n < count; ++n) {
        i = direction > 0 ? (i == count - 1 ? 0 : i + 1) : (i == 0 ? count - 1 : i - 1);
        if (valid(i))
            return i;
    }
    return -1;
}

constexpr int menu_visible_row(int index, int first, int rows) noexcept {
    return index >= first && index - first < rows ? index - first : -1;
}
}

#include <cstddef>

namespace gdi_engine {
// Caller-owned expansion state. A single accordion section may remain open;
// independent mode leaves other sections unchanged. No timers or allocation.
inline bool set_section_expanded(bool *states, std::size_t count, std::size_t index, bool expanded,
                                 bool accordion = false) noexcept {
    if (!states || index >= count)
        return false;
    if (expanded && accordion)
        for (std::size_t i = 0; i < count; ++i)
            states[i] = (i == index);
    else
        states[index] = expanded;
    return true;
}
}
