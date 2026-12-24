#pragma once
#include "GDIUI.hpp"

namespace gdi_engine::detail {
// Shared glyph for input validation, state indicator and inline notices.
inline void notice_icon(HDC dc, RECT r, NoticeKind kind, COLORREF ink, COLORREF paper) {
    int n = std::min<int>(r.right - r.left, r.bottom - r.top);
    if (n < 4)
        return;
    cached_geometry(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, n,
                    {IconFamily::Notice, static_cast<unsigned>(kind)}, ink, paper, [&](GlyphCanvas &c) {
                        c.circle(12, 12, 9);
                        switch (kind) {
                        case NoticeKind::Success:
                            c.path({{7, 12}, {11, 16}, {17, 8}});
                            break;
                        case NoticeKind::Error:
                            c.line(8, 8, 16, 16);
                            c.line(8, 16, 16, 8);
                            break;
                        case NoticeKind::Warning:
                            c.line(12, 7, 12, 13);
                            c.filled_circle(12, 17, 1);
                            break;
                        case NoticeKind::Inactive:
                            c.line(8, 12, 16, 12);
                            break;
                        default:
                            c.filled_circle(12, 7, 1);
                            c.line(12, 11, 12, 17);
                            break;
                        }
                    });
}
}
