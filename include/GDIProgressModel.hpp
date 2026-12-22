#pragma once
#include "GDILayout.hpp"
#include <array>

namespace gdi_engine {
enum class ProgressShape { Bar, Ring, Vertical, Semicircle };
enum class ProgressLabel { Legacy, Hidden, Inside, Outside };
enum class ProgressMode { Determinate, Indeterminate };
enum class ProgressStatus { Normal, Success, Error, Paused, Warning };

struct ProgressOptions {
    ProgressShape shape = ProgressShape::Bar;
    ProgressMode mode = ProgressMode::Determinate;
    ProgressStatus status = ProgressStatus::Normal;
    bool percentage = false;
    int thickness = 0;     // logical px; 0 = fit available (bar), 6 (ring)
    int radius = -1;       // -1 = rounded; 0 = flat
    unsigned segments = 1; // 1 = continuous, 2..64 = segmented
    ProgressLabel label = ProgressLabel::Legacy;
    unsigned animation_fps = 30, animation_period_ms = 1500;

    constexpr bool show_label() const noexcept {
        return label == ProgressLabel::Legacy ? percentage : label != ProgressLabel::Hidden;
    }

    constexpr unsigned segment_count() const noexcept {
        return std::clamp(segments, 1u, 64u);
    }
};

struct ProgressModel {
    int low = 0, high = 100, value = 0, step = 10;
    ProgressOptions options{};

    constexpr bool set_range(int a, int b) noexcept {
        if (a >= b)
            return false;
        low = a;
        high = b;
        value = std::clamp(value, low, high);
        return true;
    }

    constexpr int set_value(int v) noexcept {
        int old = value;
        value = std::clamp(v, low, high);
        return old;
    }

    constexpr int advance(int v) noexcept {
        int old = value;
        value = static_cast<int>(std::clamp<std::int64_t>(static_cast<std::int64_t>(value) + v, low, high));
        return old;
    }

    constexpr int percent() const noexcept {
        return slider_offset(value, low, high, 100);
    }

    constexpr bool animates(bool visible, bool enabled) const noexcept {
        return visible && enabled && options.mode == ProgressMode::Indeterminate &&
               options.status == ProgressStatus::Normal;
    }
};

constexpr std::array<wchar_t, 5> progress_percent_text(int n) noexcept {
    n = std::clamp(n, 0, 100);
    std::array<wchar_t, 5> label{};
    int i = 0;
    if (n == 100)
        label[i++] = L'1';
    if (n >= 10)
        label[i++] = static_cast<wchar_t>(L'0' + n / 10 % 10);
    label[i++] = static_cast<wchar_t>(L'0' + n % 10);
    label[i] = L'%';
    return label;
}

// The active arc remains within the visible semicircle.
constexpr unsigned progress_semicircle_phase(unsigned phase) noexcept {
    const auto p = phase % 1000;
    return (p <= 500 ? p : 1000 - p) * 3 / 2;
}

struct ProgressSpan {
    int start, end;
};

// Phase in thousandths of one cycle. The segment travels fully offscreen at both ends.
constexpr ProgressSpan progress_span(int width, unsigned phase) noexcept {
    if (width <= 0)
        return {0, 0};
    const auto length = std::max(1, width / 3);
    const auto left =
        static_cast<std::int64_t>(phase % 1000) * (static_cast<std::int64_t>(width) + length) / 1000 - length;
    return {static_cast<int>(std::clamp<std::int64_t>(left, 0, width)),
            static_cast<int>(std::clamp<std::int64_t>(left + length, 0, width))};
}
}
