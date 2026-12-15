#pragma once
// Single rounded selection control; no native combo list or native scrollbar.
#include "LedoGDIUI.hpp"
#include <commctrl.h>
namespace ledo_gdi {
constexpr Theme dropdown_light_theme() noexcept {
    return {RGB(255,255,255),RGB(255,255,255),RGB(218,218,218),RGB(35,35,35),RGB(170,170,170),RGB(0,120,215),RGB(225,239,252),RGB(255,255,255)};
}
inline constexpr wchar_t dropdown_class_name[]=L"LedoGDIEngine.Dropdown";
// For consumers that previously created a ComboBox directly, use this factory.
// style supports CBS_SORT, WS_VISIBLE, WS_TABSTOP, WS_DISABLED and WS_GROUP.
HWND create_rounded_dropdown(HWND parent,int id,const Theme& theme=dropdown_light_theme(),DWORD style=WS_VISIBLE|WS_TABSTOP) noexcept;
bool is_rounded_dropdown(HWND h) noexcept;
// Host with close-on-deactivation policy must exempt its own dropdown popup.
bool is_dropdown_popup(HWND h) noexcept;
bool set_dropdown_theme(HWND h,const Theme& theme) noexcept;
inline bool style_rounded_dropdown(HWND h,const Theme& theme=dropdown_light_theme()) noexcept {return set_dropdown_theme(h,theme);}
// Legacy compatibility helpers: no native owner-draw or parent subclass needed.
inline constexpr DWORD rounded_dropdown_style(DWORD style) noexcept {return style&(WS_VISIBLE|WS_TABSTOP|WS_DISABLED|WS_GROUP|CBS_SORT);}
inline bool draw_rounded_dropdown_item(const DRAWITEMSTRUCT&) noexcept {return false;}
}
