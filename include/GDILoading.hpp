#pragma once
#include "GDIUI.hpp"
#include "GDILoadingModel.hpp"

namespace gdi_engine {
// Optional action_buttons module. Paint-only: use any existing HWND/parent.
void paint_loading_indicator(HDC, RECT, unsigned dpi, COLORREF ink, COLORREF paper, COLORREF track,
                             LoadingStyle, unsigned phase) noexcept;
// Shared by widgets and action_buttons. One UI-thread timer for active visible targets. The caller paints in WM_PAINT;
// region is in target client pixels. Passing false unregisters the target.
// No new HWND. A hidden target resumes on its next paint/show.
bool set_loading_animation(HWND target, bool active, RECT region = {}, LoadingStyle style = {}) noexcept;
// True if this thread has a running scheduler timer; intended for diagnostics.
bool loading_animation_active() noexcept;
bool loading_animation_active(HWND target) noexcept;
}

#include "GDIVisualModels.hpp"

namespace gdi_engine {
// Separate finite transition slot on the existing shared scheduler. Does not
// replace a running loading indicator on the same HWND. No timer after expiry.
bool set_transition_animation(HWND target, bool active, RECT region = {}, unsigned duration_ms = 150,
                              unsigned fps = 30) noexcept;

// Host owns this value and calls sample() while painting. One transition per
// target; cancel explicitly if replacing the host's state before destruction.
struct AnimationController {
    AnimationValue value{};

    bool start(HWND target, RECT region, double from, double to, unsigned duration_ms = 150,
               unsigned fps = 30) noexcept {
        duration_ms = std::min(duration_ms, 60000u);
        value = {from, to, GetTickCount64(), duration_ms};
        return set_transition_animation(target, duration_ms != 0, region, duration_ms, fps);
    }

    double sample() const noexcept {
        return value.at(GetTickCount64());
    }

    bool active() const noexcept {
        return value.active(GetTickCount64());
    }

    void cancel(HWND target) noexcept {
        value.duration = 0;
        set_transition_animation(target, false);
    }
};
}
