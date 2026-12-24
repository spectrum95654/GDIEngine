#pragma once
#include "GDIEngine.hpp"

namespace gdi_engine {
// Shared cross geometry, with legacy and compact metrics kept distinct.
inline void caption_close_glyph(GlyphCanvas &c, int inset, int grid) {
    c.line(inset, inset, grid - inset, grid - inset);
    c.line(grid - inset, inset, inset, grid - inset);
}
}
