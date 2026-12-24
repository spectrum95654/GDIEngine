#pragma once
#include <cstdint>
#include <limits>
#include <string_view>

namespace gdi_engine {
// Fixed-point decimal: units are scaled by 10^digits (0..6). No floating point
// or locale-dependent conversion. Accepts either decimal separator, no grouping.
constexpr unsigned numeric_scale(unsigned digits) noexcept {
    if (digits > 6)
        return 0;
    unsigned s = 1;
    while (digits--)
        s *= 10;
    return s;
}

constexpr bool parse_fixed(std::wstring_view text, unsigned digits, int &out) noexcept {
    const auto scale = numeric_scale(digits);
    if (!scale || text.empty())
        return false;
    std::size_t i = 0;
    bool neg = false;
    if (text[i] == L'-' || text[i] == L'+') {
        neg = text[i] == L'-';
        ++i;
    }
    const std::uint64_t limit = static_cast<std::uint64_t>(std::numeric_limits<int>::max()) + (neg ? 1u : 0u);
    std::uint64_t whole = 0, frac = 0;
    unsigned used = 0;
    bool separator = false, any = false;
    for (; i < text.size(); ++i) {
        const auto c = text[i];
        if (c == L'.' || c == L',') {
            if (separator || !digits)
                return false;
            separator = true;
            continue;
        }
        if (c < L'0' || c > L'9')
            return false;
        any = true;
        const unsigned d = c - L'0';
        if (separator) {
            if (used == digits)
                return false;
            frac = frac * 10 + d;
            ++used;
        } else {
            if (whole > limit / 10 || whole * 10 + d > limit)
                return false;
            whole = whole * 10 + d;
        }
    }
    if (!any || (separator && !used))
        return false;
    while (used < digits) {
        frac *= 10;
        ++used;
    }
    const auto total = whole * scale + frac;
    if (total > limit)
        return false;
    out = static_cast<int>(neg ? -static_cast<std::int64_t>(total) : static_cast<std::int64_t>(total));
    return true;
}

// 32 wide characters suffice for any signed int with up to six decimal places.
inline bool format_fixed(int units, unsigned digits, wchar_t (&out)[32]) noexcept {
    const auto s = numeric_scale(digits);
    if (!s) {
        out[0] = 0;
        return false;
    }
    auto n = static_cast<std::uint64_t>(units < 0 ? -static_cast<std::int64_t>(units) : units);
    auto whole = n / s;
    auto frac = n % s;
    wchar_t reverse[16]{};
    unsigned k = 0, j = 0;
    do {
        reverse[k++] = static_cast<wchar_t>(L'0' + whole % 10);
        whole /= 10;
    } while (whole);
    if (units < 0)
        out[j++] = L'-';
    while (k)
        out[j++] = reverse[--k];
    if (digits) {
        out[j++] = L'.';
        auto divisor = s / 10;
        while (divisor) {
            out[j++] = static_cast<wchar_t>(L'0' + frac / divisor);
            frac %= divisor;
            divisor /= 10;
        }
    }
    out[j] = 0;
    return true;
}
}
