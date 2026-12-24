#pragma once
#include "GDIActionModel.hpp"
#include "GDITheme.hpp"
#include "GDILoading.hpp"
#include "GDIColorPaletteModel.hpp"

namespace gdi_engine {
// The native owner-drawn BUTTON retains input and focus. No polling or timer.
// Attach once after creating the control, on its UI thread. Subclass removes itself.
bool action_available(Action action) noexcept;
bool track_action_hover(HWND button) noexcept;
// Optional module action_buttons. Font borrowed; pass nullptr to use native DC font.
int measure_action_button(HDC dc, HFONT font, const wchar_t *label, unsigned dpi) noexcept;
void paint_action_button(const DRAWITEMSTRUCT &item, const Theme &theme, HFONT font, Action action) noexcept;
using ActionIconPainter = void (*)(HDC, RECT, COLORREF, COLORREF) noexcept;

struct ActionPresentation {
    Action glyph = Action::Accept;
    ActionRole role = ActionRole::Secondary;
    bool show_icon = true;
    bool show_text = true;
    Glyph custom_glyph = Glyph::Count;
    ActionLayout layout{};
    COLORREF icon_color = CLR_INVALID;
    ActionIconPainter painter = nullptr;
    bool loading = false;
    LoadingStyle loading_style{};
    COLORREF sample_color = CLR_INVALID;
    ColorButtonStyle color_style = ColorButtonStyle::Full;
    bool selected = false;
    // Independent trailing icon; no input or timer. Ignored for sample-color buttons.
    ActionIconPainter trailing_painter = nullptr;
    int trailing_size = 16;
};

// Text comes from the HWND; glyph is selected independently of visual role; custom_glyph overrides the semantic glyph.
void paint_action_button(const DRAWITEMSTRUCT &, const Theme &, HFONT, ActionPresentation) noexcept;
// Self-routing owner-drawn button: parent receives standard BN_CLICKED, no WM_DRAWITEM boilerplate.
bool set_action_presentation(HWND, const ActionPresentation &) noexcept;
HWND create_action_button(HWND parent, int id, const wchar_t *text,
                          ActionPresentation presentation = {Action::Accept, ActionRole::Secondary, false,
                                                             true}) noexcept;
}
