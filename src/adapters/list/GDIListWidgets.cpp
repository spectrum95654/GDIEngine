#include "GDIList.hpp"
#include "detail/GDISelectionPaint.hpp"
#include "GDIScrollBar.hpp"
#include <cwchar>

namespace gdi_engine {
namespace {
const wchar_t *safe(const wchar_t *s) {
    return s ? s : L"";
}

int measure(HDC dc, const wchar_t *s, int width, unsigned dpi) {
    RECT r{0, 0, std::max(1, width), 0};
    DrawTextW(dc, safe(s), -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    return std::max(scale(14, dpi), static_cast<int>(r.bottom));
}

struct Columns {
    int title, size, status, end;
};

Columns columns(RECT r, unsigned dpi) {
    const int width = std::max(0, static_cast<int>(r.right - r.left));
    const int tail = std::min(width / 2, scale(190, dpi));
    const int size = std::min(tail / 2, scale(70, dpi));
    const int left = static_cast<int>(r.right) - tail;
    return {left, left + size, left + size + std::min(scale(20, dpi), tail - size),
            static_cast<int>(r.right)};
}
}

int measure_list_row(HDC dc, HFONT font, int width, unsigned dpi, const ListRowView &row) {
    if (!dc || width <= 0)
        return 0;
    DcState guard(dc);
    if (!guard)
        return 0;
    if (font)
        SelectObject(dc, font);
    auto c = columns({0, 0, width, 0}, dpi);
    int w = std::max(1, c.title - scale(34, dpi));
    return std::max(scale(54, dpi), measure(dc, row.title, w, dpi) + measure(dc, L"Ag", w, dpi) +
                                        measure(dc, row.description, w, dpi) + scale(9, dpi));
}

void paint_list_row(HDC dc, RECT r, unsigned dpi, HFONT font, const Theme &theme, const ListRowView &row) {
    if (!dc || !RectVisible(dc, &r))
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    if (font)
        SelectObject(dc, font);
    DrawContext canvas(dc, dpi, theme);
    auto px = [dpi](int n) { return scale(n, dpi); };
    auto c = columns(r, dpi);
    const auto bg = row.checked ? theme.selected : theme.surface;
    fill(dc, r, bg);
    detail::paint_selection_box(dc, r.left + px(8), r.top + px(8), px(16), row.checked ? 1 : 0, theme, bg,
                                true, row.circular_check);
    RECT tr{r.left + px(30), r.top + px(4), c.title - px(4), r.bottom};
    int w = std::max(1, static_cast<int>(tr.right - tr.left));
    int a = measure(dc, row.title, w, dpi), b = measure(dc, L"Ag", w, dpi);
    canvas.text({tr.left, tr.top, tr.right, tr.top + a}, safe(row.title), font, theme.text,
                DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
    tr.top += a;
    canvas.text({tr.left, tr.top, tr.right, tr.top + b}, safe(row.subtitle), font, theme.muted);
    tr.top += b;
    canvas.text(tr, safe(row.description), font, theme.muted, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
    canvas.text({c.title, r.top + px(8), c.size, r.bottom}, safe(row.size), font, theme.text,
                DT_LEFT | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    const auto status_ink =
        row.visible ? (theme.background == RGB(25, 25, 25) ? RGB(100, 210, 150) : RGB(22, 128, 75))
                    : theme.muted;
    draw_list_glyph(dc, row.visible ? ListGlyph::Eye : ListGlyph::EyeOff,
                    {c.size, r.top + px(7), c.size + px(16), r.top + px(23)}, status_ink, bg);
    canvas.text({c.status, r.top + px(8), c.end - px(20), r.bottom}, safe(row.status), font, status_ink,
                DT_LEFT | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    draw_list_glyph(dc, row.expanded ? ListGlyph::Up : ListGlyph::Down,
                    {r.right - px(18), r.top + px(8), r.right - px(2), r.top + px(24)}, theme.text, bg);
    fill(dc, {r.left, r.bottom - 1, r.right, r.bottom}, theme.border);
}

void paint_list_header(HDC dc, RECT r, unsigned dpi, HFONT font, const Theme &theme, SelectionMark mark,
                       const wchar_t *title, const wchar_t *size, const wchar_t *status,
                       bool circular_check) {
    if (!dc || !RectVisible(dc, &r))
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    DrawContext c(dc, dpi, theme);
    auto col = columns(r, dpi);
    auto px = [dpi](int n) { return scale(n, dpi); };
    fill(dc, r, theme.background);
    const int n = px(16);
    detail::paint_selection_box(dc, r.left + px(8), (r.top + r.bottom - n) / 2, n,
                                mark == SelectionMark::All       ? 1
                                : mark == SelectionMark::Partial ? 2
                                                                 : 0,
                                theme, theme.background, true, circular_check);
    c.text({r.left + px(30), r.top, col.title, r.bottom}, safe(title), font, theme.text);
    c.text({col.title, r.top, col.size, r.bottom}, safe(size), font, theme.text);
    c.text({col.size, r.top, r.right, r.bottom}, safe(status), font, theme.text);
}

void paint_list_counter(HDC dc, RECT r, unsigned dpi, HFONT font, const Theme &theme, const wchar_t *label,
                        const wchar_t *count, ButtonState state) {
    if (!dc || !RectVisible(dc, &r))
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    DrawContext c(dc, dpi, theme);
    fill(dc, r, theme.background);
    auto paper = state.selected || state.pressed ? theme.selected : theme.surface;
    paint_focus_frame(dc, r, dpi, scale(4, dpi), theme, paper, state.selected ? theme.accent : theme.border,
                      state.focused && !state.disabled);
    auto ink = state.disabled ? theme.muted : theme.text;
    r.left += scale(8, dpi);
    r.right -= scale(8, dpi);
    int split = r.right - (r.right - r.left) / 3;
    c.text({r.left, r.top, split, r.bottom}, safe(label), font, ink);
    c.text({split, r.top, r.right, r.bottom}, safe(count), font, ink,
           DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

namespace {
void list_button_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, const void *ctx) noexcept {
    draw_list_glyph(dc, *static_cast<const ListGlyph *>(ctx), r, ink, paper);
}
}

void paint_list_button(HDC dc, RECT r, unsigned dpi, HFONT font, const Theme &theme, ListGlyph icon,
                       const wchar_t *label, ButtonState state, bool close_hover) {
    auto colors =
        control_colors(theme, {state.disabled, close_hover, state.pressed, state.focused, state.selected});
    if (close_hover && !state.disabled && theme.selected_text == CLR_INVALID)
        colors = {RGB(253, 232, 234), RGB(209, 52, 56), RGB(209, 52, 56)};
    ActionLayout layout;
    layout.icon_size = icon == ListGlyph::Close ? 14 : 20;
    layout.padding = 4;
    paint_button_surface(dc, r, dpi, theme, font, label, layout, colors, colors.ink, state.focused,
                         *list_glyph_name(icon) ? list_button_icon : nullptr, &icon);
}

void paint_list_scrollbar(HDC dc, RECT bounds, const Theme &theme, ScrollThumb thumb, unsigned dpi,
                          bool hot) {
    paint_scrollbar(dc, bounds, theme, Axis::Vertical, dpi, thumb, hot);
}

int detail_section(HDC dc, RECT r, unsigned dpi, HFONT font, const Theme &theme, const wchar_t *title,
                   ListGlyph icon, const DetailField *fields, std::size_t count, unsigned cols, bool paint) {
    if (!dc || !cols || cols > 16 || (count && !fields) || r.right <= r.left)
        return 0;
    DcState guard(dc);
    if (!guard)
        return 0;
    if (font)
        SelectObject(dc, font);
    auto px = [dpi](int n) { return scale(n, dpi); };
    DrawContext c(dc, dpi, theme);
    int y = r.top;
    if (paint) {
        IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
        fill(dc, {r.left, y, r.right, y + 1}, theme.border);
        draw_list_glyph(dc, icon, {r.left + px(8), y + px(3), r.left + px(24), y + px(19)}, theme.accent,
                        theme.surface);
        c.text({r.left + px(30), y + px(3), r.right, y + px(21)}, safe(title), font, theme.text);
    }
    y += px(22);
    int width = std::max(1, static_cast<int>(r.right - r.left) - px(16)),
        col = std::max(1, width / static_cast<int>(cols));
    for (std::size_t i = 0; i < count; i += cols) {
        int height = 0;
        for (std::size_t j = i; j < std::min(i + cols, count); ++j) {
            int x = r.left + px(8) + static_cast<int>(j - i) * col;
            int tw = std::max(1, col - px(6));
            int a = measure(dc, fields[j].label, tw, dpi), b = measure(dc, fields[j].value, tw, dpi);
            height = std::max(height, a + b);
            if (paint) {
                c.text({x, y, x + tw, y + a}, safe(fields[j].label), font, theme.muted,
                       DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
                c.text({x, y + a, x + tw, y + a + b}, safe(fields[j].value), font, theme.text,
                       DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
            }
        }
        y += height + px(1);
    }
    return y - r.top;
}
}
