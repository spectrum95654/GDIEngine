#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include "detail/GDIPixelSse2.hpp"

namespace gdi_engine {
// Packed straight-alpha 0xAARRGGBB source, opaque 0x00RRGGBB destination.
// Caller supplies distinct source/destination buffers and valid pixel strides.
// Layer order is back-to-front. No implicit allocation or global cache.
struct PixelLayer {
    const std::uint32_t *pixels = nullptr;
    int width = 0, height = 0, stride = 0, x = 0, y = 0;
    unsigned opacity = 255;
};

inline std::uint32_t blend_layer_pixel(std::uint32_t dst, std::uint32_t src, unsigned opacity) noexcept {
    unsigned a = ((src >> 24) * std::min(opacity, 255u) + 127) / 255, inv = 255 - a;
    std::uint32_t result = 0;
    for (unsigned shift = 0; shift < 24; shift += 8) {
        unsigned v = (((src >> shift) & 255) * a + ((dst >> shift) & 255) * inv + 127) / 255;
        result |= v << shift;
    }
    return result;
}

inline bool compose_layer(std::uint32_t *dst, int w, int h, int stride, const PixelLayer &src) noexcept {
    if (!dst || w <= 0 || h <= 0 || stride < w || !src.pixels || src.width <= 0 || src.height <= 0 ||
        src.stride < src.width || src.opacity > 255)
        return false;
    if (std::uint64_t(stride) * h > SIZE_MAX / sizeof(std::uint32_t) ||
        std::uint64_t(src.stride) * src.height > SIZE_MAX / sizeof(std::uint32_t))
        return false;
    const auto l = std::max<std::int64_t>(0, src.x), t = std::max<std::int64_t>(0, src.y),
               r = std::min<std::int64_t>(w, std::int64_t(src.x) + src.width),
               b = std::min<std::int64_t>(h, std::int64_t(src.y) + src.height);
    if (!src.opacity)
        return true;
    if (r <= l || b <= t)
        return true;
    for (auto y = t; y < b; ++y)
        detail::blend_pixels_sse2(dst + std::size_t(y) * stride + std::size_t(l),
                                  src.pixels + std::size_t(y - src.y) * src.stride + std::size_t(l - src.x),
                                  std::size_t(r - l), src.opacity);
    return true;
}
}
