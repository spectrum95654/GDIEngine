#pragma once
#include "GDITheme.hpp"
namespace gdi_engine {
using PopupIconPainter=void(*)(HDC,RECT,COLORREF,COLORREF);
struct PopupItem { unsigned id=0; const wchar_t* text=nullptr; bool enabled=true; bool checked=false; PopupIconPainter icon=nullptr; const PopupItem* children=nullptr; int child_count=0; }; // id 0: separator (unless children are supplied)
// Synchronous menu; returns leaf id or 0 on cancellation. Borrowed tree remains valid until return.
// Submenus replace the current panel; maximum eight levels and 4096 total items.
unsigned popup_menu(HWND anchor,const PopupItem* items,int count,bool right_align=false) noexcept;
// Screen coordinates, including WM_CONTEXTMENU keyboard fallback supplied by host.
unsigned popup_context_menu(HWND anchor,POINT screen,const PopupItem* items,int count) noexcept;
bool is_action_popup(HWND h) noexcept;
// Nonactivating, mouse-transparent tooltip. Caller destroys on leave, press or hide.
HWND show_gdi_engine_tooltip(HWND anchor,const wchar_t* text,bool dark) noexcept;
// Optional automatic tooltip for any same-thread HWND; copies up to 511 characters.
// Pass nullptr/empty text to remove; no timer or global registry.
bool set_gdi_engine_tooltip(HWND anchor,const wchar_t* text) noexcept;
// Explicit theme for local header styles, same attachment and lifecycle.
bool set_gdi_engine_tooltip_theme(HWND anchor,const wchar_t* text,bool dark) noexcept;
// Cascading variant: opens a new GDI popup to the right (or left at screen edge).
unsigned popup_cascade(HWND anchor,const PopupItem* items,int count,bool right_align=false) noexcept;
unsigned popup_context_cascade(HWND anchor,POINT screen,const PopupItem* items,int count) noexcept;
// Multi-choice control; copied labels, state retained until the control is destroyed.
// Sends WM_COMMAND/CBN_SELCHANGE once when a popup closes with changes.
HWND create_multi_dropdown(HWND parent,int id,const wchar_t* const* labels,int count) noexcept;
bool multi_dropdown_set(HWND dropdown,int index,bool checked) noexcept;
bool multi_dropdown_get(HWND dropdown,int index) noexcept;
int multi_dropdown_count(HWND dropdown) noexcept;
// Single choice helper compatible with GridChoicePicker, no grid dependency.
int popup_choose_option(HWND anchor,POINT screen,const wchar_t* const* labels,int count,int selected) noexcept;
}
