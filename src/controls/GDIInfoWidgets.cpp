#include "GDIWidgets.hpp"
#include "detail/GDINoticeIcon.hpp"

namespace gdi_engine {
namespace {
bool valid(RECT r) {
    return r.right > r.left && r.bottom > r.top;
}

void xmark(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    int n = std::min<int>(r.right - r.left, r.bottom - r.top);
    if (n < 4)
        return;
    detail::cached_geometry(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, n,
                            {detail::IconFamily::UiDetail, 3}, ink, paper, [](GlyphCanvas &c) {
                                c.line(8, 8, 16, 16);
                                c.line(8, 16, 16, 8);
                            });
}
}

void paint_state_indicator(HDC dc, RECT r, unsigned dpi, const Theme &t, HFONT font, NoticeKind kind,
                           const wchar_t *text) noexcept {
    if (!dc || !valid(r))
        return;
    DrawContext c(dc, dpi, t);
    int n = std::min<int>(scale(16, dpi), r.bottom - r.top), y = (r.top + r.bottom - n) / 2;
    detail::notice_icon(dc, {r.left, y, r.left + n, y + n}, kind, notice_ink(t, kind), t.background);
    r.left += n + scale(6, dpi);
    c.text(r, text, font, t.text);
}

RECT notice_close_bounds(RECT r, unsigned dpi) noexcept {
    int n = std::max(0, std::min<int>(scale(26, dpi), std::min(r.right - r.left, r.bottom - r.top)));
    return {r.right - n, r.top, r.right, r.top + n};
}

void paint_notice(HDC dc, RECT r, unsigned dpi, const Theme &t, HFONT font, NoticeKind kind,
                  const wchar_t *title, const wchar_t *message, bool dismissible) noexcept {
    if (!dc || !valid(r) || !RectVisible(dc, &r))
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    DrawContext c(dc, dpi, t);
    c.background(r);
    c.panel(r);
    int pad = scale(8, dpi), line = scale(19, dpi), n = scale(20, dpi);
    auto ink = notice_ink(t, kind);
    detail::notice_icon(dc, {r.left + pad, r.top + pad, r.left + pad + n, r.top + pad + n}, kind, ink,
                        t.surface);
    int left = r.left + pad + n + pad, right = r.right - pad;
    if (dismissible) {
        auto close = notice_close_bounds(r, dpi);
        xmark(dc, close, t.muted, t.surface);
        right = close.left;
    }
    RECT heading{left, r.top + pad, right, std::min<LONG>(r.bottom, r.top + pad + line)};
    c.text(heading, title, font, ink);
    RECT body{left, heading.bottom, r.right - pad, r.bottom - pad};
    if (valid(body) && message)
        c.text(body, message, font, t.text, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_END_ELLIPSIS);
}

void paint_capacity(HDC dc, RECT r, unsigned dpi, const Theme &t, HFONT font, const wchar_t *label,
                    const wchar_t *value_text, int value, int minimum, int maximum, int warning, int critical,
                    bool higher) noexcept {
    if (!dc || !valid(r) || minimum >= maximum)
        return;
    DrawContext c(dc, dpi, t);
    int line = std::min<int>(scale(20, dpi), (r.bottom - r.top) / 2), mid = (r.left + r.right) / 2;
    c.text({r.left, r.top, mid, r.top + line}, label, font, t.text);
    c.text({mid, r.top, r.right, r.top + line}, value_text, font, t.text,
           DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    auto p = t;
    auto kind = capacity_kind(value, warning, critical, higher);
    p.accent = notice_ink(t, kind);
    ProgressModel model;
    model.set_range(minimum, maximum);
    model.set_value(value);
    RECT bar{r.left, r.top + line + scale(3, dpi), r.right,
             std::min<LONG>(r.bottom, r.top + line + scale(13, dpi))};
    if (valid(bar))
        DrawContext(dc, dpi, p).progress(bar, model);
}

void paint_info_card(HDC dc, RECT r, unsigned dpi, const Theme &t, HFONT font, HFONT value_font,
                     const wchar_t *title, const wchar_t *value, const wchar_t *secondary,
                     WidgetIconPainter icon) noexcept {
    if (!dc || !valid(r) || !RectVisible(dc, &r))
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    DrawContext c(dc, dpi, t);
    c.background(r);
    c.panel(r);
    int pad = scale(10, dpi), line = scale(20, dpi);
    InflateRect(&r, -pad, -pad);
    if (!valid(r))
        return;
    RECT top{r.left, r.top, r.right, std::min<LONG>(r.bottom, r.top + line)};
    if (icon) {
        int n = std::min<int>(scale(18, dpi), top.bottom - top.top);
        if (n > 0) {
            try {
                icon(dc, {top.left, top.top, top.left + n, top.top + n}, t.muted, t.surface);
            } catch (...) {}
            top.left += n + scale(6, dpi);
        }
    }
    c.text(top, title, font, t.muted);
    RECT body{r.left, top.bottom, r.right,
              secondary ? std::max<LONG>(top.bottom, r.bottom - line) : r.bottom};
    c.text(body, value, value_font ? value_font : font, t.text);
    if (secondary)
        c.text({r.left, body.bottom, r.right, r.bottom}, secondary, font, t.muted);
}
}

namespace gdi_engine {
void paint_active_card(HDC dc, RECT r, unsigned dpi, const Theme &t, HFONT font, HFONT value_font,
                       HFONT level_font, const ActiveCardData &data, COLORREF divider) noexcept {
    if (!dc || !valid(r) || !RectVisible(dc, &r))
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    auto l = active_card_layout(r.right - r.left, r.bottom - r.top, dpi);
    DrawContext c(dc, dpi, t);
    c.background(r);
    const auto colors = control_colors(t, {false, false, false, false, data.available});
    paint_rounded_frame(dc, r, scale(9, dpi) / 2, t.background, colors.paper, colors.border);
    if (!data.available) {
        c.text(r, L"—", font, t.muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        return;
    }
    const auto ink = colors.ink, accent = t.selected_text != CLR_INVALID ? ink : t.accent,
               muted = t.selected_text != CLR_INVALID ? ink : t.muted;
    auto rect = [&](Box b) {
        return RECT{r.left + b.x, r.top + b.y, r.left + b.x + b.width, r.top + b.y + b.height};
    };
    auto text = [&](Box b, const wchar_t *s, HFONT f, COLORREF color) {
        auto a = rect(b);
        if (valid(a))
            c.text(a, s ? s : L"—", f ? f : font, color);
    };
    auto icon = [&](Box b, ActiveCardSlot slot, COLORREF color) {
        if (data.icon && b.width > 0 && b.height > 0)
            data.icon(dc, rect(b), color, colors.paper, slot, data.icon_context);
    };
    icon(l.primary_icon, ActiveCardSlot::Primary, accent);
    text(l.primary_text, data.primary, font, accent);
    if (data.secondary)
        text(l.secondary_text, data.secondary, font, muted);
    icon(l.source_icon, ActiveCardSlot::Source, ink);
    text(l.source_text, data.source, font, ink);
    icon(l.level_icon, ActiveCardSlot::Level, ink);
    text(l.level_text, data.level, level_font, ink);
    auto line = rect(l.divider);
    if (valid(line))
        fill(dc, line, divider == CLR_INVALID || t.selected_text != CLR_INVALID ? t.border : divider);
    for (unsigned i = 0; i < 3; ++i) {
        icon(l.metric_icons[i],
             static_cast<ActiveCardSlot>(static_cast<unsigned>(ActiveCardSlot::Metric0) + i), ink);
        text(l.metric_labels[i], data.metrics[i].label, font, ink);
        text(l.metric_values[i], data.metrics[i].value, value_font, ink);
    }
}
}

namespace gdi_engine {
void paint_card(HDC dc, RECT r, unsigned dpi, const Theme &t, HFONT font, HFONT value_font,
                const CardData &data) noexcept {
    if (!dc || !valid(r) || !RectVisible(dc, &r))
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    DrawContext c(dc, dpi, t);
    c.background(r);
    auto colors = control_colors(t, data.state);
    paint_focus_frame(dc, r, dpi, scale(std::clamp(data.radius, 0, 32), dpi) / 2, t, colors.paper,
                      colors.border, data.state.focused && !data.state.disabled);
    RECT b = r;
    if (data.content && data.content_height > 0) {
        int height = std::min<int>((r.bottom - r.top) / 2, scale(std::min(data.content_height, 8192), dpi));
        RECT content{r.left + scale(6, dpi), r.bottom - height - scale(3, dpi), r.right - scale(6, dpi),
                     r.bottom - scale(3, dpi)};
        if (valid(content))
            data.content(dc, content, colors.ink, colors.paper, data.context);
        b.bottom = content.top;
    }
    if (data.original_tile) {
        auto px = [&](int n) { return scale(n, dpi); };
        int size = std::min({px(std::clamp(data.icon_size, 1, 256)), static_cast<int>(r.right - r.left),
                             static_cast<int>(r.bottom - r.top)});
        int x = (r.left + r.right) / 2, y = r.top + px(data.icon_size == 34 ? 19 : 23);
        if (size > 0) {
            RECT icon_bounds{x - size / 2, y - size / 2, x - size / 2 + size, y - size / 2 + size};
            auto ink = data.state.disabled || t.selected_text != CLR_INVALID ? colors.ink
                       : data.state.selected                                 ? t.accent
                                                                             : colors.ink;
            if (data.contextual_icon)
                data.contextual_icon(dc, icon_bounds, ink, colors.paper, data.context);
            else if (data.icon)
                try {
                    data.icon(dc, icon_bounds, ink, colors.paper);
                } catch (...) {}
        }
        RECT label = r;
        label.top += px(data.icon_size == 34 ? 38 : 45);
        c.text(label, data.title, font,
               data.state.selected && !data.state.disabled && t.selected_text == CLR_INVALID ? t.accent
                                                                                             : colors.ink,
               DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        return;
    }
    InflateRect(&b, -scale(6, dpi), -scale(3, dpi));
    if (!valid(b))
        return;
    if (data.expandable) {
        int n = std::min<int>(scale(16, dpi), b.bottom - b.top);
        int x = b.right - n / 2, y = b.top + n / 2;
        detail::cached_geometry(dc, x, y, n, {detail::IconFamily::UiDetail, data.expanded ? 4u : 5u},
                                colors.ink, colors.paper, [&](GlyphCanvas &g) {
                                    if (data.expanded)
                                        g.path({{5, 15}, {12, 8}, {19, 15}});
                                    else
                                        g.path({{5, 9}, {12, 16}, {19, 9}});
                                });
        b.right -= n;
    }
    if (data.icon || data.contextual_icon) {
        int n = std::min({scale(std::clamp(data.icon_size, 1, 256), dpi), static_cast<int>(b.right - b.left),
                          static_cast<int>(b.bottom - b.top)});
        if (data.vertical)
            n = std::min<int>(n, (b.bottom - b.top) * 2 / 3);
        if (n > 0) {
            RECT a = data.vertical
                         ? RECT{(b.left + b.right - n) / 2, b.top, (b.left + b.right + n) / 2, b.top + n}
                         : RECT{b.left, (b.top + b.bottom - n) / 2, b.left + n, (b.top + b.bottom + n) / 2};
            COLORREF ink = data.state.disabled ? colors.ink
                                               : (t.selected_text != CLR_INVALID   ? colors.ink
                                                  : data.icon_color != CLR_INVALID ? data.icon_color
                                                  : data.state.selected            ? t.accent
                                                                                   : colors.ink);
            if (data.contextual_icon)
                data.contextual_icon(dc, a, ink, colors.paper, data.context);
            else
                try {
                    data.icon(dc, a, ink, colors.paper);
                } catch (...) {}
            if (data.vertical)
                b.top += n + scale(2, dpi);
            else
                b.left += n + scale(6, dpi);
        }
    }
    if (valid(b)) {
        const int rows = 1 + (data.value ? 1 : 0) + (data.description ? 1 : 0);
        int y = b.top, i = 0;
        auto line = [&](const wchar_t *text, HFONT f, COLORREF ink) {
            int end = b.top + MulDiv(b.bottom - b.top, ++i, rows);
            c.text({b.left, y, b.right, end}, text, f, ink,
                   (data.vertical ? DT_CENTER : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX |
                       DT_END_ELLIPSIS);
            y = end;
        };
        line(data.title, font, colors.ink);
        if (data.value)
            line(data.value, value_font ? value_font : font, colors.ink);
        if (data.description)
            line(data.description, font, t.selected_text != CLR_INVALID ? colors.ink : t.muted);
    }
}

int layout_card_content(HWND panel, RECT bounds, unsigned dpi, int header_height, bool expanded) noexcept {
    if (!panel || !IsWindow(panel) || header_height < 0 || !valid(bounds))
        return 0;
    const int head = std::min<int>(bounds.bottom - bounds.top, scale(std::min(header_height, 8192), dpi));
    const int body = std::max<int>(0, bounds.bottom - bounds.top - head);
    place(panel, bounds.left, bounds.top + head, bounds.right - bounds.left, body);
    const bool visible = expanded && body > 0;
    if (((GetWindowLongPtrW(panel, GWL_STYLE) & WS_VISIBLE) != 0) != visible)
        ShowWindow(panel, visible ? SW_SHOWNA : SW_HIDE);
    return head + (expanded ? body : 0);
}

void paint_technical_panel(HDC dc, RECT r, unsigned dpi, const Theme &t, HFONT font, const TechnicalRow *rows,
                           int count, int columns) noexcept {
    if (!dc || !rows || count <= 0 || count > 65536 || columns <= 0 || columns > 32 || !valid(r))
        return;
    DcState guard(dc);
    if (!guard)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    DrawContext c(dc, dpi, t);
    c.background(r);
    const int height = std::max(1, scale(24, dpi)), pad = scale(4, dpi);
    columns = std::min(columns, count);
    const int per = (count + columns - 1) / columns;
    for (int col = 0; col < columns; ++col) {
        int left = r.left + MulDiv(r.right - r.left, col, columns),
            right = r.left + MulDiv(r.right - r.left, col + 1, columns);
        for (int j = 0; j < per && col * per + j < count && j < (r.bottom - r.top + height - 1) / height;
             ++j) {
            const auto &row = rows[col * per + j];
            int y = r.top + j * height, mid = left + (right - left) / 2;
            RECT a{left + pad, y, mid - pad, y + height}, b{mid + pad, y, right - pad, y + height};
            c.text(a, row.label ? row.label : L"", font, t.muted);
            c.text(b, row.value ? row.value : L"—", font, t.text,
                   DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        }
    }
}
}
