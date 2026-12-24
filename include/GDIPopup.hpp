#pragma once
#include "GDITheme.hpp"

namespace gdi_engine {
using PopupIconPainter = void (*)(HDC, RECT, COLORREF, COLORREF);

struct PopupItem {
    unsigned id = 0;
    const wchar_t *text = nullptr;
    bool enabled = true;
    bool checked = false;
    PopupIconPainter icon = nullptr;
    const PopupItem *children = nullptr;
    int child_count = 0;
}; // id 0: separator (unless children are supplied)

// Synchronous menu; returns leaf id or 0 on cancellation. Borrowed tree remains valid until return.
// Submenus replace the current panel; maximum eight levels and 4096 total items.
unsigned popup_menu(HWND anchor, const PopupItem *items, int count, bool right_align = false) noexcept;
// Screen coordinates, including WM_CONTEXTMENU keyboard fallback supplied by host.
unsigned popup_context_menu(HWND anchor, POINT screen, const PopupItem *items, int count) noexcept;
// Narrower context menu: smaller padding, and rows without an icon start at the left edge.
unsigned popup_context_menu_compact(HWND anchor, POINT screen, const PopupItem *items, int count) noexcept;
bool is_action_popup(HWND h) noexcept;

// Interactive overlay using the same surface and region as the action menu.
// Callbacks and context are borrowed during this synchronous UI-thread call.
// initialize receives the *actual* content rectangle in client pixels (already
// inset by border and padding); it creates child controls and may register events.
// destroy is called once when initialize was attempted, before children are destroyed.
// message receives other application/control notifications; paint is optional and
// clipped to the content rectangle. No timer, polling, host resize or extra process.
struct PopupPanelConfig {
    const wchar_t *title = L"";
    int width = 320, height = 200; // outer dimensions, logical 96-DPI units
    bool right_align = true, prefer_above = false;
    void *context = nullptr;
    bool (*initialize)(HWND, RECT, unsigned, void *) noexcept = nullptr;
    void (*destroy)(HWND, void *) noexcept = nullptr;
    bool (*message)(HWND, UINT, WPARAM, LPARAM, LRESULT &, void *) noexcept = nullptr;
    void (*paint)(HDC, RECT, unsigned, const Theme &, void *) noexcept = nullptr;
};

// Returns true if initialized/shown, false on invalid input or creation failure.
// Close with WM_CLOSE or Escape; nested owned dropdowns do not dismiss the panel.
// Caller owns the content, including scrolling when needed.
bool show_popup_panel(HWND anchor, const PopupPanelConfig &config) noexcept;
bool is_popup_panel(HWND h) noexcept;
// Nonactivating, mouse-transparent tooltip. Caller destroys on leave, press or hide.
HWND show_gdi_engine_tooltip(HWND anchor, const wchar_t *text, bool dark) noexcept;
// Optional automatic tooltip for any same-thread HWND; copies up to 511 characters.
// Pass nullptr/empty text to remove; no timer or global registry.
bool set_gdi_engine_tooltip(HWND anchor, const wchar_t *text) noexcept;
// Explicit theme for local header styles, same attachment and lifecycle.
bool set_gdi_engine_tooltip_theme(HWND anchor, const wchar_t *text, bool dark) noexcept;
// Cascading variant: opens a new GDI popup to the right (or left at screen edge).
unsigned popup_cascade(HWND anchor, const PopupItem *items, int count, bool right_align = false) noexcept;
unsigned popup_context_cascade(HWND anchor, POINT screen, const PopupItem *items, int count) noexcept;
// Multi-choice control; copied labels, state retained until the control is destroyed.
// Sends WM_COMMAND/CBN_SELCHANGE once when a popup closes with changes.
HWND create_multi_dropdown(HWND parent, int id, const wchar_t *const *labels, int count) noexcept;
bool multi_dropdown_set(HWND dropdown, int index, bool checked) noexcept;
bool multi_dropdown_get(HWND dropdown, int index) noexcept;
int multi_dropdown_count(HWND dropdown) noexcept;
// Single choice helper compatible with GridChoicePicker, no grid dependency.
int popup_choose_option(HWND anchor, POINT screen, const wchar_t *const *labels, int count,
                        int selected) noexcept;
}
