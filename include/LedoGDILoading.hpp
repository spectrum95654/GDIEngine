#pragma once
#include "LedoGDIUI.hpp"
#include "LedoGDILoadingModel.hpp"
namespace ledo_gdi {
// Optional action_buttons module. Paint-only: use any existing HWND/parent.
void paint_loading_indicator(HDC,RECT,unsigned dpi,COLORREF ink,COLORREF paper,COLORREF track,LoadingStyle,unsigned phase) noexcept;
// Shared by widgets and action_buttons. One UI-thread timer for active visible targets. The caller paints in WM_PAINT;
// region is in target client pixels. Passing false unregisters the target.
// No new HWND. A hidden target resumes on its next paint/show.
bool set_loading_animation(HWND target,bool active,RECT region={},LoadingStyle style={}) noexcept;
// True if this thread has a running scheduler timer; intended for diagnostics.
bool loading_animation_active() noexcept;
bool loading_animation_active(HWND target) noexcept;
}
