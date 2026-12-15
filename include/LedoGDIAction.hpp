#pragma once
#include "LedoGDIActionModel.hpp"
#include "LedoGDITheme.hpp"
namespace ledo_gdi {
// The native owner-drawn BUTTON retains input and focus. No polling or timer.
// Attach once after creating the control, on its UI thread. Subclass removes itself.
bool action_available(Action action) noexcept;
bool track_action_hover(HWND button) noexcept;
// Optional module action_buttons. Font borrowed; pass nullptr to use native DC font.
int measure_action_button(HDC dc,HFONT font,const wchar_t* label,unsigned dpi) noexcept;
void paint_action_button(const DRAWITEMSTRUCT& item,const Theme& theme,HFONT font,Action action) noexcept;
}
