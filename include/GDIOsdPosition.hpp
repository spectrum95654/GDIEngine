#pragma once
#include <algorithm>

namespace gdi_engine {
struct OsdBounds {
    int x, y, width, height;
};

// Default placement from PredatorNative v0.5.85. Coordinates are physical pixels.
constexpr OsdBounds osd_bounds(int left, int top, int width, int height, int requested_width,
                               int requested_height) noexcept {
    if (width <= 0 || height <= 0 || requested_width <= 0 || requested_height <= 0)
        return {left, top, 0, 0};
    const auto w = std::min(width, requested_width), h = std::min(height, requested_height);
    return {left + (width - w) / 2, top + std::min(height / 50, height - h), w, h};
}
}
