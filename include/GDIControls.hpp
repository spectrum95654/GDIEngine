#pragma once
#include "GDIUI.hpp"
#include "GDIResources.hpp"
#include "GDIDropdown.hpp"
#include <commctrl.h>
#include "GDIVisualMetrics.hpp"

namespace gdi_engine {
// HWNDs belong to the parent. Fonts are borrowed. Native controls retain
// focus, accessibility and state. Slider drag, wheel and directional keys
// share the GDI paint path and emit one WM_HSCROLL per changed position.
// Wheel and arrows respect TBM_SETLINESIZE, Page Up/Down TBM_SETPAGESIZE.
HWND create_toggle(HWND parent, int id, const wchar_t *label, bool checked = false);
HWND create_slider(HWND parent, int id, int low, int high, int value);
HWND create_dropdown(HWND parent, int id, const wchar_t *const *items, int count, int selected);
// Uses PredatorNative rounded style by default; explicit palette for dark/custom themes.
HWND create_dropdown(HWND parent, int id, const wchar_t *const *items, int count, int selected,
                     const Theme &theme);
bool toggle_value(HWND hwnd) noexcept;
void set_toggle(HWND hwnd, bool value) noexcept;
int slider_value(HWND hwnd) noexcept;
void set_slider(HWND hwnd, int value) noexcept;
int dropdown_value(HWND hwnd) noexcept;
void set_dropdown(HWND hwnd, int selected) noexcept;

// Optional custom painting of native checkboxes; native window retains state.
// Theme and font must outlive HWND. Invalidate on changes to theme or DPI.
struct ToggleStyle {
    const Theme *theme = nullptr;
    HFONT font = nullptr;
};

bool style_toggle(HWND hwnd, ToggleStyle &style) noexcept;
void unstyle_toggle(HWND hwnd) noexcept;
// Route parent WM_NOTIFY/NM_CUSTOMDRAW from a horizontal trackbar here.
// The native thumb and channel geometry remain authoritative.
LRESULT paint_slider(NMCUSTOMDRAW &draw, const Theme &theme) noexcept;
LRESULT paint_slider(NMCUSTOMDRAW &draw, const Theme &theme, const SliderStyle &style) noexcept;
bool set_slider_style(HWND control, const SliderStyle &style) noexcept;
// Themed action popup: returns zero on cancellation, one-based index on selection.
int popup_dropdown(HWND anchor, const wchar_t *const *items, int count, int selected) noexcept;

// Standard keyboard traversal. Host calls before TranslateMessage/DispatchMessage.
inline bool route_keyboard(HWND dialog, MSG &msg) noexcept {
    return IsDialogMessageW(dialog, &msg) != FALSE;
}

// Move only when geometry changes; positions expressed in parent client pixels.
void apply_layout(HWND parent, const HWND *controls, const Box *boxes, std::size_t count) noexcept;
// Invalidates only old/new rectangles, preserving disjoint regions.
void invalidate_rect_transition(HWND hwnd, RECT old_rect, RECT new_rect) noexcept;
}

#include "GDIExtraModel.hpp"
#include "GDIPopup.hpp"

namespace gdi_engine {
// One HWND per control, no timer. Notifications: WM_COMMAND with the control ID
// and GDI_ENGINE_RANGE_CHANGED / GDI_ENGINE_SEGMENT_CHANGED. Programmatic setters are silent.
inline constexpr unsigned GDI_ENGINE_RANGE_CHANGED = 0x7101, GDI_ENGINE_SEGMENT_CHANGED = 0x7102;
// Identifies an attached GDI painter for range, segment, split or toolbar.
bool is_gdi_extra_control(HWND control) noexcept;
HWND create_range_slider(HWND parent, int id, const RangeValues &values) noexcept;
bool get_range_slider(HWND control, RangeValues &values) noexcept;
bool set_range_slider(HWND control, const RangeValues &values) noexcept;
HWND create_segmented(HWND parent, int id, const wchar_t *const *labels, int count,
                      int selected = 0) noexcept;
int segmented_selection(HWND control) noexcept;
bool set_segmented_selection(HWND control, int selected) noexcept;
// Menu tree borrowed for the life of the split button. Each leaf ID and primary
// action ID must be 1..65535. Sends WM_COMMAND (BN_CLICKED) with the action ID.
HWND create_split_button(HWND parent, int id, const wchar_t *label, unsigned primary, const PopupItem *menu,
                         int count) noexcept;

// Toolbar is one HWND. Labels and tooltip text are copied; icon functions borrowed.
// ID zero denotes a separator; action IDs must be distinct and 1..65535.
struct ToolbarItem {
    unsigned id = 0;
    const wchar_t *label = nullptr;
    const wchar_t *tooltip = nullptr;
    PopupIconPainter icon = nullptr;
    bool enabled = true;
};

HWND create_toolbar(HWND parent, int id, const ToolbarItem *items, int count) noexcept;
bool toolbar_enable(HWND toolbar, unsigned action, bool enabled) noexcept;
}

namespace gdi_engine {
// Optional glyphs inside the existing native switch and segmented control.
bool set_toggle_icons(HWND, Glyph on, Glyph off) noexcept;
bool set_segment_icon(HWND, int, PopupIconPainter) noexcept;
// Vertical navigation uses the existing segment model, keyboard and notification.
HWND create_navigation(HWND parent, int id, const wchar_t *const *labels, int count,
                       int selected = 0) noexcept;
bool set_navigation_compact(HWND, bool) noexcept;
}
