#pragma once
#include "GDITheme.hpp"

namespace gdi_engine {
bool style_input(HWND edit) noexcept;
// Set on EN_CHANGE or after validation, no polling. None resets the border.
// Optional message is drawn by paint_validation_message in the host's client area.
enum class InputValidation { None, Valid, Warning, Error };
bool set_input_validation(HWND edit, InputValidation state) noexcept;
InputValidation input_validation(HWND edit) noexcept;
void paint_validation_message(HDC dc, RECT bounds, unsigned dpi, const Theme &theme, HFONT font,
                              InputValidation state, const wchar_t *message) noexcept;
// EDIT with built-in search glyph; EN_CHANGE remains a host notification.
HWND create_search_input(HWND parent, int id, const wchar_t *text = L"") noexcept;
enum class InputAlignment { Left, Center, Right };
HWND create_input(HWND parent, int id, const wchar_t *text, bool numeric = false) noexcept;
// Alignment is opt-in; ordinary text/numeric inputs retain their previous alignment.
HWND create_input(HWND parent, int id, const wchar_t *text, bool numeric, InputAlignment alignment) noexcept;
bool read_numeric_input(HWND edit, int minimum, int maximum, int &value) noexcept;
void set_numeric_input(HWND edit, int value) noexcept;
// Optional GDI-painted stepper (no native UpDown) with range validation; the host places both HWNDs.
// Creates a sibling BUTTON HWND owned by the edit attachment. IDs must be distinct.
// Repeat timer exists only while held; use edit Up/Down for keyboard. UDM_* is not supported.
HWND attach_numeric_stepper(HWND edit, int spin_id, int minimum, int maximum, int step = 1) noexcept;
// True only for a live GDI-painted numeric/decimal stepper.
bool is_gdi_stepper(HWND control) noexcept;
// Fixed-point decimal API; ranges and step are in scaled integer units.
bool read_decimal_input(HWND edit, unsigned digits, int minimum, int maximum, int &units) noexcept;
bool set_decimal_input(HWND edit, unsigned digits, int units) noexcept;
HWND attach_decimal_stepper(HWND edit, int spin_id, unsigned digits, int minimum, int maximum,
                            int step = 1) noexcept;
// Optional leading icon painter, borrowed function; nullptr clears the icon.
using InputIconPainter = void (*)(HDC, RECT, COLORREF, COLORREF);
bool set_input_icon(HWND edit, InputIconPainter painter) noexcept;
// Place edit and stepper inside a single rectangle in parent client pixels.
bool place_numeric_stepper(HWND edit, RECT bounds) noexcept;
}

namespace gdi_engine {
// Native EDIT password mode, caller places a separate show/hide action if desired.
HWND create_password_input(HWND parent, int id, const wchar_t *text = L"") noexcept;
bool set_password_visible(HWND, bool visible) noexcept;
bool password_visible(HWND) noexcept;

struct Shortcut {
    unsigned key = 0, modifiers = 0;
}; // MOD_CONTROL/SHIFT/ALT/WIN; no system registration

inline constexpr unsigned GDI_ENGINE_SHORTCUT_CHANGED = 0x7103;
HWND create_shortcut_input(HWND parent, int id, Shortcut initial = {}) noexcept;
bool get_shortcut(HWND, Shortcut &) noexcept;
bool set_shortcut(HWND, Shortcut) noexcept;
// TagInput reuses a styled edit, toolbar and popup in host layouts. Model owns text.
}
