#pragma once
#include "GDILayout.hpp"
#include <array>

namespace gdi_engine {
inline constexpr int header_height = 28, header_icon_size = 22, header_button_width = 26,
                     header_button_height = 24, header_button_radius = 6, header_action_icon_size = 14,
                     header_gap = 2, header_margin = 5;
inline constexpr int header_content_gap = 2;

constexpr int header_content_top(unsigned dpi, int logical_height = header_height) noexcept {
    return scale(logical_height, dpi) + scale(header_content_gap, dpi);
}

inline constexpr std::size_t header_max_buttons = 12;

struct HeaderLayout {
    Box icon{}, title{}, credits{};
    std::array<Box, header_max_buttons> buttons{};
    int height = 0;
    Box status{}, right_text{};
};

// Physical width, optional logical button widths in visual order, rightmost action
// has priority. If the host is too narrow, omit actions from the left, never overlap.
// At extreme widths omit icon/text before the rightmost action; host can enforce a minimum width.
inline HeaderLayout header_layout(int width, unsigned dpi, const int *widths, std::size_t count,
                                  bool has_icon = true, int logical_height = header_height,
                                  int status_width = 0, int right_text_width = 0) noexcept {
    HeaderLayout r{};
    dpi = std::clamp(dpi ? dpi : 96u, 48u, 768u);
    auto px = [dpi](int n) { return scale(n, dpi); };
    r.height = px(std::clamp(logical_height, header_height, 96));
    width = std::max(0, width);
    if (count > header_max_buttons || (!widths && count))
        return r;
    const int margin = px(header_margin), gap = px(header_gap), bh = px(header_button_height),
              is = px(header_icon_size);
    const int y = (r.height - bh) / 2;
    const int wanted = px(has_icon ? 186 : 148); // minimum readable title region, including icon and gaps
    int right = std::max(0, width - margin);
    for (std::size_t k = count; k > 0; --k) {
        const auto i = k - 1;
        const int bw = px(std::clamp(widths[i], header_button_width, 240));
        const int reserve = (i == count - 1) ? margin : std::min(wanted, right);
        if (right - bw < reserve)
            break;
        r.buttons[i] = {right - bw, y, bw, bh};
        right = std::max(0, right - bw - gap);
    }
    int left = margin;
    if (has_icon && right - left >= is + px(20)) {
        r.icon = {left, (r.height - is) / 2, is, is};
        left += is + px(8);
    }
    // Optional right text: preserve caption buttons and at least a readable title.
    const int rw = std::min(std::max(0, right_text_width), px(160));
    if (rw >= px(28) && right - left - rw >= px(108)) {
        r.right_text = {right - rw, 0, rw, r.height};
        right -= rw + px(8);
    }
    int tw = std::max(0, right - left - gap);
    // Status is optional, and is discarded before title/caption buttons on narrow windows.
    // Width is physical, including its glyph; preserve a usable title region.
    const int center = width / 2;
    const int half = std::max(0, std::min(center - left - px(100) - px(8), right - gap - center));
    const int sw = std::min(std::max(0, status_width), 2 * half);
    if (sw >= px(66)) {
        r.status = {center - sw / 2, 0, sw, r.height};
        tw = r.status.x - left - px(8);
    }
    r.title = {left, 0, tw, r.height};
    r.credits = {};
    return r;
}
// Logical resize hit zones leave the six-pixel header margin available.
enum class FrameHit { Client, Left, Right, Top, Bottom, TopLeft, TopRight, BottomLeft, BottomRight };

constexpr FrameHit frame_hit(int x, int y, int w, int h, int edge) noexcept {
    if (w <= 0 || h <= 0 || edge <= 0 || x < 0 || y < 0 || x >= w || y >= h)
        return FrameHit::Client;
    const bool l = x < edge, r = x >= w - edge, t = y < edge, b = y >= h - edge;
    if (t)
        return l ? FrameHit::TopLeft : r ? FrameHit::TopRight : FrameHit::Top;
    if (b)
        return l ? FrameHit::BottomLeft : r ? FrameHit::BottomRight : FrameHit::Bottom;
    return l ? FrameHit::Left : r ? FrameHit::Right : FrameHit::Client;
}
}
