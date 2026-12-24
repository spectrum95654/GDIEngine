#pragma once
// Private geometry retained from PredatorNative, by Abel Elias Ledo Amachi.
#include "GDIUI.hpp"
#include "GDIProfileGeometry.hpp"
#include "GDIActionGeometry.hpp"

namespace gdi_engine::predator_style {
using gdi_engine::GlyphCanvas;
using detail::cached_geometry;
using detail::IconFamily;
using gdi_engine::fill;
using gdi_engine::rounded;
inline constexpr COLORREF bg = RGB(255, 255, 255), tab = RGB(243, 243, 243), line = RGB(218, 218, 218),
                          fg = RGB(35, 35, 35), disabled = RGB(170, 170, 170), blue = RGB(0, 120, 215),
                          outline = blue;

inline int scale(HWND h, int n) {
    return gdi_engine::scale(n, window_dpi(h));
}

inline void label(HDC dc, HWND h, const wchar_t *str, RECT r, UINT flags, COLORREF c = fg) {
    DrawContext(dc, window_dpi(h), light_theme())
        .text(r, str, reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0)), c, flags | DT_NOPREFIX);
}

using action_geometry::ActionIcon;
using action_geometry::action_glyph;

inline void module_icon(HDC dc, int cx, int cy, int size, int index, COLORREF ink = fg, COLORREF paper = bg) {
    if (index == 1 && size <= 24) {
        cached_geometry(dc, cx, cy, size, {IconFamily::Module, 1}, ink, paper,
                        [](GlyphCanvas &c) { technical_geometry::fan_compact(c); });
        return;
    }
    cached_geometry(
        dc, cx, cy, size, {IconFamily::Module, static_cast<unsigned>(index), 40, 2}, ink, paper,
        [&](GlyphCanvas &c) {
            if (index == 0) {
                c.circle(20, 20, 8);
                c.line(20, 3, 20, 8);
                c.line(20, 32, 20, 37);
                c.line(3, 20, 8, 20);
                c.line(32, 20, 37, 20);
                c.line(8, 8, 12, 12);
                c.line(28, 28, 32, 32);
                c.line(8, 32, 12, 28);
                c.line(28, 12, 32, 8);
            } else if (index == 1) {
                c.curve(17, 16, {{9, 14}, {9, 4}, {16, 3}, {23, 2}, {30, 9}, {24, 15}});
                c.line(24, 15, 22, 17);
                c.curve(25, 19, {{31, 14}, {39, 19}, {36, 26}, {34, 33}, {24, 35}, {22, 27}});
                c.line(22, 27, 22, 23);
                c.curve(17, 25, {{19, 33}, {10, 38}, {5, 31}, {1, 25}, {4, 16}, {12, 18}});
                c.line(12, 18, 16, 20);
                c.circle(20, 20, 4);
            } else if (index == 2) {
                for (int i = 0; i < 3; ++i) {
                    int y = 9 + 11 * i, x = i == 0 ? 14 : i == 1 ? 27 : 18;
                    c.line(4, y, x - 4, y);
                    c.line(x + 4, y, 36, y);
                    c.circle(x, y, 4);
                }
            } else if (index == 3) {
                c.curve(
                    5, 29,
                    {{-1, 16}, {7, 5}, {20, 5}, {33, 5}, {41, 16}, {35, 29}, {35, 32}, {32, 32}, {32, 32}});
                c.line(32, 32, 8, 32);
                c.curve(8, 32, {{5, 32}, {5, 31}, {5, 29}});
                c.line(20, 8, 20, 11);
                c.line(9, 14, 12, 17);
                c.line(31, 14, 28, 17);
                c.line(20, 26, 28, 15);
                c.filled_circle(20, 26, 3);
            } else if (index == 4) {
                c.rounded(9, 9, 31, 31, 8);
                for (int p : {14, 20, 26}) {
                    c.line(p, 4, p, 9);
                    c.line(p, 31, p, 36);
                    c.line(4, p, 9, p);
                    c.line(31, p, 36, p);
                }
                c.solid({{22, 13}, {15, 21}, {21, 21}, {18, 27}, {26, 18}, {20, 18}});
            }
        });
}

inline void emblem(HDC dc, int cx, int cy, int size, COLORREF ink, COLORREF paper) {
    cached_geometry(dc, cx, cy, size, {IconFamily::Emblem, 0, 64, 1}, ink, paper, [&](GlyphCanvas &c) {
        c.solid({{3, 2}, {15, 19}, {30, 32}, {32, 62}, {21, 47}, {21, 36}, {14, 29}, {14, 46}, {3, 35}});
        c.solid({{61, 2}, {49, 19}, {34, 32}, {32, 62}, {43, 47}, {43, 36}, {50, 29}, {50, 46}, {61, 35}});
    });
}

inline void cooling_icon(HDC dc, int cx, int cy, int size, int index, COLORREF ink, COLORREF paper) {
    if (index == 1) {
        const int fan = size * 3 / 5, arrow = size - fan, left = cx - size / 2;
        module_icon(dc, left + fan / 2, cy, fan, 1, ink, paper);
        cached_geometry(dc, left + fan + arrow / 2, cy, arrow, {IconFamily::Cooling, 1}, ink, paper,
                        [](GlyphCanvas &c) {
                            c.path({{4, 10}, {12, 2}, {20, 10}});
                            c.line(12, 2, 12, 22);
                        });
        return;
    }
    cached_geometry(dc, cx, cy, size,
                    {IconFamily::Cooling, static_cast<unsigned>(index), 24, index == 3 && size >= 24 ? 1 : 2},
                    ink, paper, [&](GlyphCanvas &c) {
                        if (index == 0) {
                            c.curve(3, 10, {{3, 2}, {13, 1}, {19, 5}});
                            c.path({{22, 2}, {22, 8}, {16, 8}});
                            c.line(19, 5, 22, 8);
                            c.curve(21, 14, {{21, 22}, {11, 23}, {5, 19}});
                            c.path({{2, 22}, {2, 16}, {8, 16}});
                            c.line(5, 19, 2, 16);
                        } else if (index == 2) {
                            for (int i = 0; i < 3; ++i) {
                                int y = 5 + 7 * i, x = i == 0 ? 8 : i == 1 ? 16 : 10;
                                c.line(2, y, x - 3, y);
                                c.line(x + 3, y, 22, y);
                                c.circle(x, y, 3);
                            }
                        } else {
                            c.rounded(5, 2, 11, 17, 6);
                            c.circle(8, 18, 5);
                            c.line(8, 7, 8, 18);
                            c.filled_circle(8, 18, 2);
                            c.path({{15, 20}, {18, 14}, {21, 15}, {23, 7}});
                        }
                    });
}

// RGB destination icons share the same vector renderer as navigation.
inline void rgb_device_icon(HDC dc, int cx, int cy, int size, int index, COLORREF ink = fg,
                            COLORREF paper = bg) {
    if (index == 2) {
        {
            cached_geometry(dc, cx, cy, size, {IconFamily::RgbDevice, 2, 32, 2}, ink, paper,
                            [](GlyphCanvas &c) {
                                c.rounded(5, 3, 27, 24, 3);
                                c.path({{5, 24}, {1, 29}, {31, 29}, {27, 24}});
                            });
        }
        emblem(dc, cx, cy - size / 12, size * 45 / 100, ink, paper);
        return;
    }
    cached_geometry(dc, cx, cy, size, {IconFamily::RgbDevice, static_cast<unsigned>(index), 32, 2}, ink,
                    paper, [&](GlyphCanvas &c) {
                        if (index == 0) {
                            c.rounded(2, 6, 30, 26, 5);
                            if (size <= 20) {
                                for (int x : {8, 16, 24})
                                    c.line(x, 12, x + 2, 12);
                            } else {
                                for (int y : {11, 16})
                                    for (int x : {6, 11, 16, 21, 26})
                                        c.line(x, y, x + 1, y);
                            }
                            c.line(8, 21, 24, 21);
                        } else if (index == 1) {
                            c.rounded(5, 5, 27, 27, 7);
                            c.curve(10, 20, {{4, 12}, {11, 8}, {16, 8}, {21, 8}, {28, 12}, {22, 20}});
                            c.line(16, 17, 21, 11);
                            c.filled_circle(16, 17, 1);
                        }
                    });
}

inline void rgb_label_icon(HDC dc, int cx, int cy, int size, unsigned kind, COLORREF ink = fg,
                           COLORREF paper = bg) {
    if (kind == 3) {
        module_icon(dc, cx, cy, size, 0, ink, paper);
        return;
    }
    cached_geometry(dc, cx, cy, size, {IconFamily::RgbLabel, kind, 24, 2}, ink, paper, [&](GlyphCanvas &c) {
        if (kind == 2) {
            c.path({{10, 2}, {12, 9}, {19, 11}, {12, 13}, {10, 20}, {8, 13}, {1, 11}, {8, 9}, {10, 2}});
            c.line(19, 2, 19, 6);
            c.line(17, 4, 21, 4);
            c.line(20, 17, 20, 23);
            c.line(17, 20, 23, 20);
        } else if (kind == 4) {
            c.path({{3, 18}, {12, 6}, {21, 18}});
            c.line(12, 6, 12, 22);
        } else {
            c.path({{2, 12}, {8, 6}, {8, 18}, {2, 12}});
            c.path({{22, 12}, {16, 6}, {16, 18}, {22, 12}});
        }
    });
}

inline void power_icon(HDC dc, int cx, int cy, int size, int index, COLORREF paper, COLORREF ink = fg) {
    if (index >= 2) {
        cached_geometry(dc, cx, cy, size, {IconFamily::Power, 2, 24, size >= 24 ? 1 : 2}, ink, paper,
                        [](GlyphCanvas &c) { technical_geometry::gpu(c); });
        return;
    }
    cached_geometry(dc, cx, cy, size, {IconFamily::Power, static_cast<unsigned>(index), 40, 2}, ink, paper,
                    [&](GlyphCanvas &c) {
                        c.rounded(8, 8, 32, 32, 6);
                        for (int p : {13, 20, 27}) {
                            c.line(p, 3, p, 8);
                            c.line(p, 32, p, 37);
                            c.line(3, p, 8, p);
                            c.line(32, p, 37, p);
                        }
                        if (index == 0)
                            c.path({{12, 22}, {16, 22}, {19, 15}, {23, 25}, {26, 18}, {29, 18}});
                        else
                            c.solid({{22, 12}, {14, 22}, {20, 22}, {17, 29}, {27, 18}, {21, 18}});
                    });
}

inline void profile_icon(HDC dc, int cx, int cy, int size, int index, COLORREF ink = fg,
                         COLORREF paper = bg) {
    cached_geometry(dc, cx, cy, size,
                    {IconFamily::Profile, static_cast<unsigned>(index), predator_geometry::grid,
                     predator_geometry::stroke},
                    ink, paper, [&](GlyphCanvas &c) { predator_geometry::profile(c, index); });
}

inline void osd_icon(HDC dc, int cx, int cy, int size, int state, COLORREF ink, COLORREF paper) {
    cached_geometry(
        dc, cx, cy, size,
        {IconFamily::Osd, static_cast<unsigned>(state), predator_geometry::grid, predator_geometry::stroke},
        ink, paper, [&](GlyphCanvas &c) { predator_geometry::osd(c, state); });
}
}
