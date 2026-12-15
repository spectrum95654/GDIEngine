#pragma once
#include "LedoGDITheme.hpp"
#include <commctrl.h>
namespace ledo_gdi {
// Optional widgets module. Native HWND ownership, no resident workers or polling.
// Native radio handles group traversal (WS_GROUP) and BN_CLICKED; GDI paints it.
HWND create_radio(HWND parent,int id,const wchar_t* label,bool first=false,bool checked=false) noexcept;
// Own GDI progress control, no native progress renderer. UI-thread only.
// Supports the documented PBM subset (range, position, step, state and marquee).
HWND create_progress(HWND parent,int id,int minimum,int maximum,int value) noexcept;
HWND create_progress(HWND parent,int id,int minimum,int maximum,int value,const ProgressOptions& options) noexcept;
bool set_progress_options(HWND progress,const ProgressOptions& options) noexcept;
bool get_progress_options(HWND progress,ProgressOptions& options) noexcept;
// True only while this HWND owns a running animation timer.
bool progress_animation_active(HWND progress) noexcept;
// Custom GDI tabs, subset of TCM_* (text, param, count, selection, item rect, insert/delete/adjust).
// Use create_native_tabs when full native TCM compatibility or accessibility is needed.
HWND create_tabs(HWND parent,int id,const wchar_t* const* labels,int count) noexcept;
HWND create_native_tabs(HWND parent,int id,const wchar_t* const* labels,int count) noexcept;
struct TableColumn {const wchar_t* label;int logical_width;};
HWND create_table(HWND parent,int id,const TableColumn* columns,int count,bool multiple=false) noexcept;
// lParam is a caller-owned key; compare follows PFNLVCOMPARE (no item indices).
// Host calls on LVN_COLUMNCLICK, and chooses the comparison and direction.
bool sort_table(HWND table,int column,bool ascending,PFNLVCOMPARE compare,LPARAM context) noexcept;
// One-column ListView; insert items using LVM_INSERTITEM.
HWND create_multi_list(HWND parent,int id) noexcept;
// Host forwards BN_CLICKED from this checkbox to sync_expandable().
HWND create_expandable(HWND parent,int id,const wchar_t* label,bool expanded=false) noexcept;
bool sync_expandable(HWND toggle,HWND panel) noexcept;
// Place two siblings in logical-height rows. Returns occupied pixel height, or 0 on error.
int layout_expandable(HWND toggle,HWND panel,RECT bounds,unsigned dpi,int toggle_height,int panel_height,int gap=4) noexcept;
// Hotkey capture only, never registers global shortcuts. Native HKM_* semantics.
HWND create_hotkey_input(HWND parent,int id,WORD hotkey=0) noexcept;
// Paint-only widgets; no window or scheduler. Borrowed font, synchronous.
void paint_status(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,HFONT font,const wchar_t* left,const wchar_t* right) noexcept;
void paint_progress_ring(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,int value,int low,int high) noexcept;
void paint_progress_ring(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,const ProgressModel& model,unsigned phase=0,HFONT font=nullptr,bool enabled=true) noexcept;
// Splitter between two sibling panels. Host passes parent-client bounds on resize.
HWND create_splitter(HWND parent,int id,HWND first,HWND second,bool vertical=true,int ratio=500,int minimum_first=80,int minimum_second=80) noexcept;
bool layout_splitter(HWND splitter,RECT bounds) noexcept;
int splitter_ratio(HWND splitter) noexcept;
bool set_splitter_ratio(HWND splitter,int ratio) noexcept;
// Automatic stack reflows on BN_CLICKED, WM_SIZE and DPI change. Logical margins.
// Host owns children, scroll container and its range; reflow returns occupied pixels.
struct ExpandableSection {HWND toggle,panel;int toggle_height,panel_height;};
bool bind_expandable_stack(HWND parent,const ExpandableSection* sections,int count,RECT margins,int gap=4) noexcept;
int reflow_expandable_stack(HWND parent) noexcept;
}

namespace ledo_gdi {
// Paint-only primitives: borrowed strings, font and icon painter; no HWND or polling.
using WidgetIconPainter=void(*)(HDC,RECT,COLORREF,COLORREF);
void paint_state_indicator(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,HFONT font,NoticeKind kind,const wchar_t* label) noexcept;
// Host calls notice_close_bounds for hit testing and owns dismissal state.
RECT notice_close_bounds(RECT bounds,unsigned dpi) noexcept;
void paint_notice(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,HFONT font,NoticeKind kind,const wchar_t* title,const wchar_t* message,bool dismissible=false) noexcept;
void paint_capacity(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,HFONT font,const wchar_t* label,const wchar_t* value_text,int value,int minimum,int maximum,int warning,int critical,bool higher_is_worse=true) noexcept;
void paint_info_card(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,HFONT font,HFONT value_font,const wchar_t* title,const wchar_t* value,const wchar_t* secondary=nullptr,WidgetIconPainter icon=nullptr) noexcept;
}

#include "LedoGDIActiveCardLayout.hpp"
namespace ledo_gdi {
// Synchronous paint-only card. All data, fonts and callback context are borrowed.
// No hardware queries, allocations for data storage, child HWND or timer.
struct ActiveCardMetric {const wchar_t* label=nullptr;const wchar_t* value=nullptr;};
using ActiveCardIconPainter=void(*)(HDC,RECT,COLORREF,COLORREF,ActiveCardSlot,const void*) noexcept;
struct ActiveCardData {
 bool available=false;
 const wchar_t* primary=nullptr;
 const wchar_t* secondary=nullptr;
 const wchar_t* source=nullptr;
 const wchar_t* level=nullptr;
 std::array<ActiveCardMetric,3> metrics{};
 ActiveCardIconPainter icon=nullptr;
 const void* icon_context=nullptr;
};
// Null strings display an em dash (secondary is optional). Color and background
// derive from theme; divider override permits the original Predator appearance.
void paint_active_card(HDC dc,RECT bounds,unsigned dpi,const Theme& theme,HFONT font,HFONT value_font,HFONT level_font,const ActiveCardData& data,COLORREF divider=CLR_INVALID) noexcept;
}

namespace ledo_gdi {
// One paint-only card for selection, navigation, action and technical values.
// Borrowed text/icon/children; the host owns actions, persistence and sampling.
using CardPainter=void(*)(HDC,RECT,COLORREF,COLORREF,const void*) noexcept;
struct CardData {
 const wchar_t* title=nullptr; const wchar_t* value=nullptr; const wchar_t* description=nullptr;
 WidgetIconPainter icon=nullptr; ControlVisual state{};
 bool vertical=false, expandable=false, expanded=false;
 int icon_size=40, radius=9;
 COLORREF icon_color=CLR_INVALID;
 CardPainter contextual_icon=nullptr,content=nullptr; const void* context=nullptr;
 int content_height=0; bool original_tile=false;
};
void paint_card(HDC,RECT,unsigned,const Theme&,HFONT,HFONT,const CardData&) noexcept;
// Paint a card with an optional child panel; layout uses client coordinates of parent.
// Existing HWNDs are reused; no additional windows or timers are created.
int layout_card_content(HWND panel,RECT bounds,unsigned dpi,int header_height,bool expanded) noexcept;
struct TechnicalRow {const wchar_t* label;const wchar_t* value;};
void paint_technical_panel(HDC,RECT,unsigned,const Theme&,HFONT,const TechnicalRow*,int count,int columns=1) noexcept;
// Set per-tab optional icon, placement and logical height; the callback is borrowed.
bool set_tab_icon(HWND,int,WidgetIconPainter) noexcept;
bool set_tab_layout(HWND,bool vertical_icon,int logical_height=36) noexcept;
}
