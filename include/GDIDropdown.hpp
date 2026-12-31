#pragma once
// Single rounded selection control; no native combo list or native scrollbar.
#include "GDIUI.hpp"
#include <commctrl.h>

namespace gdi_engine {
constexpr Theme dropdown_light_theme() noexcept {
    return {RGB(245, 245, 245), RGB(255, 255, 255), RGB(218, 218, 218), RGB(35, 35, 35),
            RGB(170, 170, 170), RGB(0, 120, 215),   RGB(225, 239, 252), RGB(255, 255, 255)};
}

inline constexpr wchar_t dropdown_class_name[] = L"GDIEngine.Dropdown";
// For consumers that previously created a ComboBox directly, use this factory.
// style supports CBS_SORT, WS_VISIBLE, WS_TABSTOP, WS_DISABLED and WS_GROUP.
HWND create_rounded_dropdown(HWND parent, int id, const Theme &theme = dropdown_light_theme(),
                             DWORD style = WS_VISIBLE | WS_TABSTOP) noexcept;
bool is_rounded_dropdown(HWND h) noexcept;
// Host with close-on-deactivation policy must exempt its own dropdown popup.
bool is_dropdown_popup(HWND h) noexcept;
bool set_dropdown_theme(HWND h, const Theme &theme) noexcept;
// Replace all options atomically on the owning UI thread. The selection is an
// index in the resulting list; -1 means no selection. Retains HWND and font.
bool replace_dropdown_items(HWND h, const wchar_t *const *items, int count, int selected) noexcept;
// Optional 16 DIP icon for one option, shown in the list and in the closed control.
// Compatible with predator_action_icon<>. nullptr removes it. Call on the owning UI
// thread after adding the option; replacing or clearing the options discards icons.
using DropdownIconPainter = void (*)(HDC, RECT, COLORREF, COLORREF) noexcept;
bool set_dropdown_item_icon(HWND h, int index, DropdownIconPainter icon) noexcept;
// Semantic colour for one option: its icon and, while selected, the closed control
// (border and soft fill). High contrast and disabled controls ignore it.
bool set_dropdown_item_tone(HWND h, int index, NoticeKind tone) noexcept;
}
