#pragma once
#include "GDILayout.hpp"

namespace gdi_engine {
struct ScrollThumb {
    int top = 0, height = 0;
}; // offsets along either axis, in physical pixels

constexpr int scroll_limit(int content, int viewport) noexcept {
    return std::max(0, std::max(0, content) - std::max(0, viewport));
}

constexpr int clamp_scroll(int pos, int content, int viewport) noexcept {
    return std::clamp(pos, 0, scroll_limit(content, viewport));
}

// Track length may differ from viewport (e.g. header or margins).
constexpr ScrollThumb scroll_thumb(int content, int viewport, int position, int track, int minimum) noexcept {
    if (viewport <= 0 || content <= viewport || track <= 0)
        return {};
    const int h = std::clamp(static_cast<int>(static_cast<std::int64_t>(track) * viewport / content),
                             std::clamp(minimum, 1, track), track);
    return {static_cast<int>(static_cast<std::int64_t>(clamp_scroll(position, content, viewport)) *
                             (track - h) / (content - viewport)),
            h};
}

constexpr int scroll_from_thumb(int content, int viewport, int top, int track, int minimum) noexcept {
    const auto t = scroll_thumb(content, viewport, 0, track, minimum);
    if (!t.height || t.height >= track)
        return 0;
    return static_cast<int>(static_cast<std::int64_t>(std::clamp(top, 0, track - t.height)) *
                            scroll_limit(content, viewport) / (track - t.height));
}

class ScrollModel {
    int content_ = 0, viewport_ = 0, position_ = 0, line_ = 1, wheel_remainder_ = 0;

public:
    int content() const noexcept {
        return content_;
    }

    int viewport() const noexcept {
        return viewport_;
    }

    int position() const noexcept {
        return position_;
    }

    int maximum() const noexcept {
        return scroll_limit(content_, viewport_);
    }

    bool visible() const noexcept {
        return viewport_ > 0 && maximum() > 0;
    }

    void range(int content, int viewport, int line = 1) noexcept {
        content_ = std::max(0, content);
        viewport_ = std::max(0, viewport);
        line_ = std::max(1, line);
        position_ = clamp_scroll(position_, content_, viewport_);
        if (!visible())
            wheel_remainder_ = 0;
    }

    bool set(std::int64_t position) noexcept {
        const auto p = static_cast<int>(std::clamp<std::int64_t>(position, 0, maximum()));
        if (p == position_)
            return false;
        position_ = p;
        return true;
    }

    bool move(std::int64_t pixels) noexcept {
        // Clamp delta first so even INT64_MIN/MAX cannot overflow addition.
        return set(static_cast<std::int64_t>(position_) +
                   std::clamp<std::int64_t>(pixels, -maximum(), maximum()));
    }

    bool line(int direction) noexcept {
        return move(static_cast<std::int64_t>(direction) * line_);
    }

    bool page(int direction) noexcept {
        return move(static_cast<std::int64_t>(direction) * viewport_);
    }

    ScrollThumb thumb(int track, int minimum) const noexcept {
        return scroll_thumb(content_, viewport_, position_, track, minimum);
    }

    bool drag(int top, int track, int minimum) noexcept {
        const auto t = thumb(track, minimum);
        if (!t.height || t.height >= track)
            return false;
        return set(scroll_from_thumb(content_, viewport_, top, track, minimum));
    }

    // Positive delta means forward. Accumulate partial wheel notches (120 units).
    bool wheel(int delta, unsigned units, bool by_page = false) noexcept {
        if (!visible() || (!units && !by_page))
            return false;
        const auto sum = static_cast<std::int64_t>(wheel_remainder_) + delta;
        const auto notches = sum / 120;
        wheel_remainder_ = static_cast<int>(sum % 120);
        const auto step =
            by_page ? viewport_ : std::min<std::int64_t>(maximum(), static_cast<std::int64_t>(units) * line_);
        return move(notches * step);
    }
};

struct ScrollGeometry {
    Box track{}, thumb{};
    ScrollThumb extent{};
};

constexpr ScrollGeometry scroll_geometry(Axis axis, int width, int height, unsigned dpi, bool hot,
                                         ScrollThumb extent) noexcept {
    const int length = std::max(0, axis == Axis::Vertical ? height : width);
    const int cross = std::max(0, axis == Axis::Vertical ? width : height);
    const int thickness = std::min(cross, std::max(1, scale(hot ? 10 : 6, dpi)));
    const int offset = (cross - thickness) / 2;
    extent.height = std::clamp(extent.height, 0, length);
    extent.top = std::clamp(extent.top, 0, length - extent.height);
    return axis == Axis::Vertical ? ScrollGeometry{{offset, 0, thickness, length},
                                                   {offset, extent.top, thickness, extent.height},
                                                   extent}
                                  : ScrollGeometry{{0, offset, length, thickness},
                                                   {extent.top, offset, extent.height, thickness},
                                                   extent};
}
}
