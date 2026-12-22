#pragma once
#include <algorithm>
#include <cstdint>

namespace gdi_engine {
enum class ColorButtonStyle { Full, Sample, BottomStripe, SideStripe };
enum class ColorSwatchShape { Rectangle, Square, Circle };

struct ColorPaletteStyle {
    int columns = 10, height = 24, gap = 4, radius = 5;
    ColorSwatchShape shape = ColorSwatchShape::Rectangle;
};

struct PaletteCell {
    int x = 0, y = 0, w = 0, h = 0;

    constexpr bool contains(int a, int b) const noexcept {
        return a >= x && b >= y && a - x < w && b - y < h;
    }
};

struct ColorButtonGeometry {
    PaletteCell content, sample;
};

// All arguments are physical pixels. The sample never overlaps the content.
constexpr ColorButtonGeometry color_button_geometry(int w, int h, int padding, int gap, int sample_width,
                                                    int stripe, ColorButtonStyle style) noexcept {
    if (w <= 0 || h <= 0)
        return {};
    const PaletteCell full{0, 0, w, h};
    if (style == ColorButtonStyle::Full)
        return {full, {}};
    padding = std::clamp(padding, 0, std::min(w, h) / 2);
    gap = std::max(0, gap);
    const int iw = w - 2 * padding, ih = h - 2 * padding;
    if (iw <= 0 || ih <= 0)
        return {full, {}};
    if (style == ColorButtonStyle::BottomStripe) {
        const int n = std::clamp(stripe, 0, ih / 3);
        if (!n)
            return {full, {}};
        const int offset = std::min(ih, n + gap + padding);
        return {{0, 0, w, h - offset}, {padding, h - padding - n, iw, n}};
    }
    const int n = std::clamp(style == ColorButtonStyle::Sample ? sample_width : stripe, 0, iw / 3);
    if (!n)
        return {full, {}};
    const int offset = std::min(w, padding + n + gap);
    return {{offset, 0, w - offset, h}, {padding, padding, n, ih}};
}

// Physical dimensions supplied by the caller; no allocations or Win32 dependency.
constexpr PaletteCell palette_cell(int width, int count, int index, int columns, int height, int gap,
                                   ColorSwatchShape shape) noexcept {
    if (width <= 0 || count <= 0 || index < 0 || index >= count || height <= 0 || columns <= 0)
        return {};
    columns = std::min(columns, count);
    gap = std::clamp(gap, 0, width / columns);
    const int free = std::max(0, width - gap * (columns - 1));
    const int col = index % columns, row = index / columns;
    const int a = static_cast<int>(static_cast<std::int64_t>(free) * col / columns),
              b = static_cast<int>(static_cast<std::int64_t>(free) * (col + 1) / columns);
    const int w = b - a, x = a + col * gap, y = row * (height + gap);
    if (shape == ColorSwatchShape::Rectangle)
        return {x, y, w, height};
    const int n = std::min(w, height);
    return {x + (w - n) / 2, y + (height - n) / 2, n, n};
}

constexpr bool palette_dark_mark(unsigned r, unsigned g, unsigned b) noexcept {
    // Approximate luminance with squared channels, biased toward readable contrast.
    return 2126u * r * r + 7152u * g * g + 722u * b * b >= 120000000u;
}
}
