#pragma once
#include "GDITheme.hpp"
#include <string>

namespace gdi_engine {
// Borrowed-HDC drawing helper. Coordinates and dimensions passed to the methods
// are logical 96-DPI units; resources and application data remain host-owned.
class PaintCanvas {
public:
    HDC dc;
    RECT r;
    unsigned dpi;
    const Theme &t;
    HFONT font;

    PaintCanvas(HDC target, RECT bounds, unsigned target_dpi, const Theme &theme, HFONT text_font) noexcept
        : dc(target), r(bounds), dpi(target_dpi ? target_dpi : 96u), t(theme), font(text_font) {}

    int px(int logical) const noexcept { return scale(logical, dpi); }
    int x(int logical) const noexcept { return r.left + px(logical); }
    int y(int logical) const noexcept { return r.top + px(logical); }

    void text(int left, int top, int width, const wchar_t *value, COLORREF color,
              UINT align = DT_LEFT) const noexcept {
        if (!dc || !value || !*value) return;
        const int saved = SaveDC(dc);
        if (!saved) return;
        if (font) SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, color);
        RECT bounds{x(left), y(top), x(left + width), y(top + 16)};
        DrawTextW(dc, value, -1, &bounds,
                  align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        RestoreDC(dc, saved);
    }

    void text(int left, int top, int width, const std::wstring &value, COLORREF color,
              UINT align = DT_LEFT) const noexcept {
        text(left, top, width, value.c_str(), color, align);
    }

    void row(int left, int top, int width, const std::wstring &label,
             const std::wstring &value) const noexcept {
        text(left, top, width, label, t.muted);
        text(left, top, width, value, t.text, DT_RIGHT);
    }

    void bar(int left, int top, int width, unsigned percent, COLORREF color = CLR_INVALID,
             int height = 5) const noexcept {
        if (!dc || width <= 0 || height <= 0) return;
        const RECT track{x(left), y(top), x(left + width), y(top + height)};
        fill(dc, track, t.border);
        const unsigned bounded = (std::min)(percent, 100u);
        const int filled = MulDiv(px(width), static_cast<int>(bounded), 100);
        if (filled > 0)
            fill(dc, {track.left, track.top, track.left + filled, track.bottom},
                 color == CLR_INVALID ? t.accent : color);
    }

    void box(int left, int top, int width, int height, int radius = 4,
             COLORREF paper = CLR_INVALID, COLORREF outline = CLR_INVALID) const noexcept {
        if (!dc || width <= 0 || height <= 0) return;
        rounded(dc, {x(left), y(top), x(left + width), y(top + height)}, px(radius),
                paper == CLR_INVALID ? t.surface : paper,
                outline == CLR_INVALID ? t.border : outline);
    }

    // Paints host background, card face and outline together using logical DIP.
    void frame(int left, int top, int width, int height, int radius = 4,
               COLORREF background = CLR_INVALID, COLORREF face = CLR_INVALID,
               COLORREF edge = CLR_INVALID) const noexcept {
        if (!dc || width <= 0 || height <= 0) return;
        paint_rounded_frame(dc, {x(left), y(top), x(left + width), y(top + height)}, px(radius),
                            background == CLR_INVALID ? t.background : background,
                            face == CLR_INVALID ? t.surface : face,
                            edge == CLR_INVALID ? t.border : edge);
    }

    void head(int left, int top, Glyph glyph, const wchar_t *label,
              int icon_x = 16, int icon_y = 14, int icon_size = 16,
              int text_x = 30, int text_y = 6, int text_width = 190) const noexcept {
        if (!dc) return;
        draw(dc, x(left + icon_x), y(top + icon_y), px(icon_size), glyph, t.text, t.surface);
        text(left + text_x, top + text_y, text_width, label, t.text);
    }
};
} // namespace gdi_engine
