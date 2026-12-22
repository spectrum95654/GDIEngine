#include "GDIWidgets.hpp"
#include "GDISmoothControls.hpp"
#include "GDIVisualModels.hpp"
#include <cwchar>

namespace gdi_engine {
namespace {
bool valid(HDC dc, RECT r) {
    return dc && r.right > r.left && r.bottom > r.top && RectVisible(dc, &r);
}

int text_width(HDC dc, HFONT font, const wchar_t *text) {
    if (!dc || !text)
        return 0;
    DcState g(dc);
    if (!g)
        return 0;
    if (font)
        SelectObject(dc, font);
    SIZE s{};
    GetTextExtentPoint32W(dc, text, static_cast<int>(std::min<std::size_t>(wcslen(text), 4096)), &s);
    return s.cx;
}

constexpr UINT center = DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS;
}

namespace {
void paint_value_badge(HDC dc, RECT r, unsigned d, const Theme &t, HFONT f, const wchar_t *label,
                       ControlColors colors, int radius, int padding, Glyph icon, UINT flags) noexcept {
    if (!valid(dc, r))
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    paint_rounded_frame(dc, r, scale(radius, d), t.background, colors.paper, colors.border);
    r.left += scale(padding, d);
    r.right -= scale(padding, d);
    if (icon != Glyph::Count) {
        int n = std::min<int>(scale(14, d), r.bottom - r.top - 2);
        if (n > 0) {
            draw_ui_glyph(dc, r.left + n / 2, (r.top + r.bottom) / 2, n, icon, colors.ink, colors.paper);
            r.left += n + scale(4, d);
        }
    }
    if (r.right > r.left)
        DrawContext(dc, d, t).text(r, label, f, colors.ink, flags);
}
}

void paint_status_badge(HDC dc, RECT r, unsigned d, const Theme &t, HFONT f, NoticeKind k,
                        const wchar_t *label, Glyph icon) noexcept {
    const auto ink = notice_ink(t, k),
               paper = t.selected_text == CLR_INVALID ? mix_color(t.surface, ink, 8) : t.surface;
    paint_value_badge(dc, r, d, t, f, label, {paper, ink, ink}, 4, 6, icon,
                      DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
}

void paint_readonly_value(HDC dc, RECT r, unsigned d, const Theme &t, HFONT f, const wchar_t *label,
                          ReadonlyValueKind kind, bool dark) noexcept {
    paint_value_badge(dc, r, d, t, f, label && *label ? label : L"—", readonly_value_colors(t, dark, kind), 6,
                      4, Glyph::Count, center);
}

void paint_segmented_capacity(HDC dc, RECT r, unsigned d, const Theme &t, const CapacitySegment *a,
                              std::size_t n, double total) noexcept {
    if (!valid(dc, r) || !a || n > 4096 || !std::isfinite(total) || total <= 0)
        return;
    DcState g(dc);
    if (!g)
        return;
    GdiOwner<HRGN> region(
        CreateRoundRectRgn(r.left, r.top, r.right + 1, r.bottom + 1, scale(6, d), scale(6, d)));
    if (region)
        ExtSelectClipRgn(dc, region.get(), RGN_AND);
    fill(dc, r, t.border);
    double sum = 0;
    LONG pos = r.left;
    for (std::size_t i = 0; i < n; ++i) {
        if (!std::isfinite(a[i].value) || a[i].value <= 0)
            continue;
        sum = std::min(total, sum + a[i].value);
        LONG next = r.left + LONG(unit_ratio(sum, 0, total) * (r.right - r.left) + .5);
        if (next > pos)
            fill(dc, {pos, r.top, next, r.bottom}, a[i].color == CLR_INVALID ? t.accent : a[i].color);
        pos = next;
        if (sum >= total)
            break;
    }
}

void paint_empty_state(HDC dc, RECT r, unsigned d, const Theme &t, HFONT f, Glyph icon, const wchar_t *title,
                       const wchar_t *detail) noexcept {
    if (!valid(dc, r))
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    int n = std::min<int>(scale(36, d), (r.bottom - r.top) / 3), x = (r.left + r.right) / 2,
        y = (r.top + r.bottom) / 2 - scale(16, d);
    if (n > 0 && icon != Glyph::Count)
        draw_ui_glyph(dc, x, y - n / 2, n, icon, t.muted, t.background);
    DrawContext c(dc, d, t);
    c.text({r.left, y + scale(4, d), r.right, y + scale(25, d)}, title, f, t.text, center);
    c.text({r.left, y + scale(28, d), r.right, r.bottom}, detail, f, t.muted,
           DT_CENTER | DT_WORDBREAK | DT_NOPREFIX);
}

int breadcrumb_hit(HDC dc, RECT r, unsigned d, HFONT f, const BreadcrumbItem *a, int n, POINT p) noexcept {
    if (!valid(dc, r) || !a || n < 1 || n > 64 || !PtInRect(&r, p))
        return -1;
    LONG x = r.left;
    for (int i = 0; i < n && x < r.right; ++i) {
        LONG w = std::min<LONG>(r.right - x, text_width(dc, f, a[i].text) + scale(12, d));
        if (p.x >= x && p.x < x + w)
            return i;
        x += w + scale(12, d);
    }
    return -1;
}

void paint_breadcrumb(HDC dc, RECT r, unsigned d, const Theme &t, HFONT f, const BreadcrumbItem *a,
                      int n) noexcept {
    if (!valid(dc, r) || !a || n < 1 || n > 64)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    LONG x = r.left;
    DrawContext c(dc, d, t);
    for (int i = 0; i < n && x < r.right; ++i) {
        LONG w = std::min<LONG>(r.right - x, text_width(dc, f, a[i].text) + scale(12, d));
        c.text({x, r.top, x + w, r.bottom}, a[i].text, f, i == n - 1 ? t.accent : t.text, center);
        x += w;
        if (i + 1 < n) {
            draw_ui_glyph(dc, x + scale(6, d), (r.top + r.bottom) / 2, scale(10, d), Glyph::ChevronRight,
                          t.muted, t.background);
            x += scale(12, d);
        }
    }
}

void paint_timeline(HDC dc, RECT r, unsigned d, const Theme &t, HFONT f, const TimelineItem *a,
                    int n) noexcept {
    if (!valid(dc, r) || !a || n < 1 || n > 4096)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    int row = scale(38, d), x = r.left + scale(12, d);
    DrawContext c(dc, d, t);
    fill(dc, {x, r.top + row / 2, x + 1, std::min<LONG>(r.bottom, r.top + row * (n - 1) + row / 2)},
         t.border);
    for (int i = 0; i < n && r.top + i * row < r.bottom; ++i) {
        int y = r.top + i * row;
        auto ink = notice_ink(t, a[i].kind);
        smooth_controls::disc(dc, x, y + row / 2, scale(4, d), t.background, ink, ink);
        c.text({x + scale(12, d), y, r.right, y + row / 2}, a[i].time, f, t.muted);
        c.text({x + scale(12, d), y + row / 2, r.right, y + row}, a[i].text, f, t.text);
    }
}

int notification_hit(RECT r, unsigned d, int n, POINT p) noexcept {
    if (n < 1 || !PtInRect(&r, p))
        return -1;
    int row = std::max(1, scale(58, d)), i = (p.y - r.top) / row;
    if (i >= n)
        return -1;
    RECT b{r.left, r.top + i * row, r.right, std::min<LONG>(r.bottom, r.top + (i + 1) * row - scale(4, d))};
    auto close = notice_close_bounds(b, d);
    return PtInRect(&close, p) ? i : -1;
}

void paint_notification_center(HDC dc, RECT r, unsigned d, const Theme &t, HFONT f, const NotificationItem *a,
                               int n) noexcept {
    if (!valid(dc, r) || !a || n < 1 || n > 4096)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    int row = std::max(1, scale(58, d));
    for (int i = 0; i < n && r.top + i * row < r.bottom; ++i)
        paint_notice(
            dc,
            {r.left, r.top + i * row, r.right, std::min<LONG>(r.bottom, r.top + (i + 1) * row - scale(4, d))},
            d, t, f, a[i].kind, a[i].title, a[i].detail, true);
}

void paint_comparison_bar(HDC dc, RECT r, unsigned d, const Theme &t, HFONT f, const wchar_t *a, double x,
                          const wchar_t *b, double y, double max) noexcept {
    if (!valid(dc, r) || !std::isfinite(max) || max <= 0)
        return;
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    int h = (r.bottom - r.top) / 2;
    DrawContext c(dc, d, t);
    for (int i = 0; i < 2; ++i) {
        LONG top = r.top + i * h;
        double v = i ? y : x;
        wchar_t value[48]{};
        swprintf_s(value, 48, L"%.2f", v);
        c.text({r.left, top, r.right, top + h / 2}, i ? b : a, f, t.text);
        c.text({r.left, top, r.right, top + h / 2}, value, f, t.text,
               DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        RECT bar{r.left, top + h / 2, r.right, top + h - scale(4, d)};
        if (bar.bottom > bar.top) {
            fill(dc, bar, t.border);
            bar.right = bar.left + LONG(unit_ratio(v, 0, max) * (bar.right - bar.left));
            fill(dc, bar, i ? t.accent : t.muted);
        }
    }
}
}
