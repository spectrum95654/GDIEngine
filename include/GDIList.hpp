#pragma once
#include "GDIUI.hpp"
#include "GDIListModel.hpp"

namespace gdi_engine {
// Original WUHideNative geometry, no Windows Update dependency.
enum class ListGlyph {
    Refresh,
    Sun,
    Moon,
    Close,
    FolderMinus,
    Drive,
    Eye,
    EyeOff,
    Down,
    Up,
    Check,
    Square,
    Circle,
    CircleCheck,
    Partial,
    Stop,
    Info,
    Count
};
const wchar_t *list_glyph_name(ListGlyph glyph) noexcept;
void draw_list_glyph(HDC dc, ListGlyph glyph, RECT bounds, COLORREF ink, COLORREF paper);

constexpr Theme list_theme(bool dark) noexcept {
    return dark ? Theme{RGB(25, 25, 25),    RGB(34, 34, 34),   RGB(65, 65, 65), RGB(235, 235, 235),
                        RGB(170, 170, 170), RGB(40, 120, 188), RGB(35, 52, 68), RGB(42, 42, 42)}
                : Theme{RGB(245, 245, 245), RGB(255, 255, 255), RGB(225, 225, 225), RGB(37, 37, 37),
                        RGB(105, 105, 105), RGB(40, 120, 188),  RGB(237, 245, 252), RGB(245, 245, 245)};
}

// Drawing primitives; data, input, keyboard focus and update operations remain with host.
struct ListRowView {
    const wchar_t *title = L"";
    const wchar_t *subtitle = L"";
    const wchar_t *description = L"";
    const wchar_t *size = L"";
    const wchar_t *status = L"";
    bool checked = false, expanded = false, visible = true;
    bool circular_check = false;
};

struct DetailField {
    const wchar_t *label;
    const wchar_t *value;
};

int measure_list_row(HDC dc, HFONT font, int width, unsigned dpi, const ListRowView &row);
void paint_list_row(HDC dc, RECT bounds, unsigned dpi, HFONT font, const Theme &theme,
                    const ListRowView &row);
void paint_list_header(HDC dc, RECT bounds, unsigned dpi, HFONT font, const Theme &theme, SelectionMark mark,
                       const wchar_t *title, const wchar_t *size, const wchar_t *status,
                       bool circular_check = false);
void paint_list_counter(HDC dc, RECT bounds, unsigned dpi, HFONT font, const Theme &theme,
                        const wchar_t *label, const wchar_t *count, ButtonState state);
void paint_list_button(HDC dc, RECT bounds, unsigned dpi, HFONT font, const Theme &theme, ListGlyph icon,
                       const wchar_t *label, ButtonState state, bool close_hover = false);
void paint_list_scrollbar(HDC dc, RECT bounds, const Theme &theme, ScrollThumb thumb, unsigned dpi = 96,
                          bool hot = false);
int detail_section(HDC dc, RECT bounds, unsigned dpi, HFONT font, const Theme &theme, const wchar_t *title,
                   ListGlyph icon, const DetailField *fields, std::size_t count, unsigned columns,
                   bool paint);
}
