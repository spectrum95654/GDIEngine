#pragma once
#include "GDIUI.hpp"
#include "GDIScrollModel.hpp"

namespace gdi_engine {
// Optional module: scrollbar. No polling, animation, backing bitmap or timer.
// Notification is synchronous; the host reads position and scrolls its own content.
inline constexpr UINT GDI_ENGINE_SCROLL_CHANGED = static_cast<UINT>(-1800);

struct ScrollNotification {
    NMHDR hdr;
    int position;
    Axis axis;
};

void paint_scrollbar(HDC dc, RECT bounds, const Theme &theme, Axis axis, unsigned dpi, ScrollThumb thumb,
                     bool hot = false, bool dragging = false, bool focused = false) noexcept;

class ScrollBar {
    HWND hwnd_ = nullptr;
    Axis axis_ = Axis::Vertical;
    unsigned dpi_ = 96;
    Theme theme_{};
    ScrollModel model_{};
    bool hot_ = false, dragging_ = false, keyboard_focus_ = true, follow_theme_ = true;
    int grab_ = 0, line_ = 1;
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    int length() const noexcept;
    int minimum() const noexcept;
    void refresh_visibility() noexcept;
    void changed(bool) noexcept;
    void cancel_drag() noexcept;

public:
    ScrollBar() = default;

    ~ScrollBar() {
        destroy();
    }

    ScrollBar(const ScrollBar &) = delete;
    ScrollBar &operator=(const ScrollBar &) = delete;
    bool create(HWND parent, UINT id, Axis axis, const Theme &theme = light_theme(),
                bool keyboard_focus = true, bool follow_theme = true) noexcept;
    void destroy() noexcept;

    HWND hwnd() const noexcept {
        return hwnd_;
    }

    int position() const noexcept {
        return model_.position();
    }

    int maximum() const noexcept {
        return model_.maximum();
    }

    bool visible() const noexcept {
        return model_.visible();
    }

    // x/y and length in physical pixels; cross-axis thickness is 14 logical pixels.
    void place(int x, int y, int length, unsigned dpi) noexcept;
    void set_theme(const Theme &theme) noexcept;
    // Programmatic changes are silent. Host must use returned position after clamping.
    int set_range(int content, int viewport, int line = 1) noexcept;
    int set_position(int position) noexcept;
    // Forward WM_MOUSEWHEEL / WM_MOUSEHWHEEL from the content to this control.
    // Positive delta: toward right for horizontal wheel, toward start otherwise.
    bool wheel(int delta, bool horizontal_message = false) noexcept;
};
}
