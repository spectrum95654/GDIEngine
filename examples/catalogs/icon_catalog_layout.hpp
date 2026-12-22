#pragma once

namespace studio::icon_catalog {
inline constexpr int sizes[] = {14, 16, 18, 20, 24, 32, 40, 48};

inline constexpr unsigned capacity(bool compare) noexcept {
    return compare ? 5u : 24u;
}

inline constexpr unsigned page_count(unsigned n, bool compare) noexcept {
    auto c = capacity(compare);
    return n ? 1 + (n - 1) / c : 1;
}
}
