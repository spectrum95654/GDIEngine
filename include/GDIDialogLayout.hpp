#pragma once
#include "GDIWindowLayout.hpp"
#include "GDIActionModel.hpp"

namespace gdi_engine {
struct DialogLayout {
    Box message, accept, cancel, scroll;
    int width = 0, height = 0, viewport = 0;
};

// Actual measured text height and available monitor area in physical pixels.
inline DialogLayout dialog_layout(unsigned dpi, int max_width, int max_height, int text_height, bool confirm,
                                  int accept_width = 0, int cancel_width = 0) noexcept {
    dpi = std::clamp(dpi ? dpi : 96u, 48u, 768u);
    auto px = [dpi](int n) { return scale(n, dpi); };
    DialogLayout r{};
    r.width = std::min(px(440), std::max(0, max_width));
    const int margin = px(16), header = px(header_height), button = px(action_height),
              gap = px(action_button_gap), footer = button + 2 * margin;
    const int top = header + margin, room = std::max(0, max_height - top - footer - margin);
    r.viewport = std::min(std::max(0, text_height), room);
    r.viewport = std::max(r.viewport, std::min(px(48), room));
    r.height = std::min(std::max(0, max_height), top + r.viewport + margin + footer);
    const bool scroll = text_height > r.viewport;
    int left = std::min(margin, r.width), right = std::max(left, r.width - margin);
    r.message = {left, top, std::max(0, right - left - (scroll ? px(14) : 0)), r.viewport};
    if (scroll)
        r.scroll = {right - px(14), top, px(14), r.viewport};
    int y = std::max(0, r.height - margin - button), available = std::max(0, right - left);
    const int want_a = std::max(px(action_min_width), accept_width),
              want_c = std::max(px(action_min_width), cancel_width);
    int aw = std::min(want_a, available), cw = 0, actual_gap = 0;
    if (confirm) {
        actual_gap = std::min(gap, available);
        const int budget = available - actual_gap;
        if (static_cast<std::int64_t>(want_a) + want_c <= budget) {
            aw = want_a;
            cw = want_c;
        } else {
            aw = std::min(want_a, std::max(budget / 2, budget - want_c));
            cw = std::min(want_c, budget - aw);
        }
    }
    r.accept = {right - aw, y, aw, button};
    if (confirm)
        r.cancel = {right - aw - cw - actual_gap, y, cw, button};
    return r;
}
}
