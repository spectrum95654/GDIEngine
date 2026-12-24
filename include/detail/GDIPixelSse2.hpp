#pragma once
#include <cstdint>
#include <cstddef>
#if defined(GDI_ENGINE_SCALAR_COMPOSITION)
#error Scalar production composition is prohibited
#endif
#if !defined(_M_X64) && !(defined(__x86_64__) && defined(__SSE2__))
#error GDIEngine pixel composition requires x64 SSE2
#endif
#include <emmintrin.h>

namespace gdi_engine::detail {
inline __m128i divide255(__m128i v) noexcept {
    const auto t = _mm_add_epi16(v, _mm_set1_epi16(128));
    return _mm_srli_epi16(_mm_add_epi16(t, _mm_srli_epi16(t, 8)), 8);
}

inline __m128i replicate_alpha(__m128i v) noexcept {
    return _mm_shufflehi_epi16(_mm_shufflelo_epi16(v, _MM_SHUFFLE(3, 3, 3, 3)), _MM_SHUFFLE(3, 3, 3, 3));
}

// Straight or premultiplied ARGB onto opaque BGRX. Premultiplied input uses opacity 255.
inline void blend_pixels_sse2(std::uint32_t *dst, const std::uint32_t *src, std::size_t n,
                              unsigned opacity = 255, bool premultiplied = false) noexcept {
    const auto zero = _mm_setzero_si128(), full = _mm_set1_epi16(255),
               op = _mm_set1_epi16(static_cast<short>(opacity));
    const auto mask = _mm_set1_epi32(0x00ffffff);
    auto half = [&](__m128i d, __m128i s) {
        const auto a = divide255(_mm_mullo_epi16(replicate_alpha(s), op));
        if (premultiplied)
            return _mm_add_epi16(s, divide255(_mm_mullo_epi16(d, _mm_sub_epi16(full, a))));
        return divide255(_mm_add_epi16(_mm_mullo_epi16(s, a), _mm_mullo_epi16(d, _mm_sub_epi16(full, a))));
    };
    std::size_t i = 0;
    for (; n - i >= 4; i += 4) {
        const auto d = _mm_loadu_si128(reinterpret_cast<const __m128i *>(dst + i)),
                   s = _mm_loadu_si128(reinterpret_cast<const __m128i *>(src + i));
        _mm_storeu_si128(
            reinterpret_cast<__m128i *>(dst + i),
            _mm_and_si128(_mm_packus_epi16(half(_mm_unpacklo_epi8(d, zero), _mm_unpacklo_epi8(s, zero)),
                                           half(_mm_unpackhi_epi8(d, zero), _mm_unpackhi_epi8(s, zero))),
                          mask));
    }
    for (; i < n; ++i) {
        const unsigned a = ((src[i] >> 24) * opacity + 127) / 255;
        std::uint32_t out = 0;
        for (unsigned sh = 0; sh < 24; sh += 8) {
            const unsigned s = (src[i] >> sh) & 255, d = (dst[i] >> sh) & 255;
            const unsigned v =
                premultiplied ? s + (d * (255 - a) + 127) / 255 : (s * a + d * (255 - a) + 127) / 255;
            out |= (v > 255 ? 255 : v) << sh;
        }
        dst[i] = out;
    }
}

// Nearest-neighbour resampling into destination-resolution DIB; SSE2 has no gather.
inline void resize_pixel_row(std::uint32_t *dst, int width, const std::uint32_t *src,
                             int source_width) noexcept {
    if (!dst || !src || width <= 0 || source_width <= 0)
        return;
    auto at = [&](int x) { return src[std::uint64_t(x) * source_width / width]; };
    int x = 0;
    if (width == source_width) {
        for (; width - x >= 4; x += 4)
            _mm_storeu_si128(reinterpret_cast<__m128i *>(dst + x),
                             _mm_loadu_si128(reinterpret_cast<const __m128i *>(src + x)));
    } else
        for (; width - x >= 4; x += 4)
            _mm_storeu_si128(reinterpret_cast<__m128i *>(dst + x),
                             _mm_set_epi32(static_cast<int>(at(x + 3)), static_cast<int>(at(x + 2)),
                                           static_cast<int>(at(x + 1)), static_cast<int>(at(x))));
    for (; x < width; ++x)
        dst[x] = at(x);
}
}
