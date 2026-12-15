#pragma once
#include "LedoGDIEngine.hpp"
namespace ledo_gdi {
// Shared cross geometry, with legacy and compact metrics kept distinct.
inline void caption_close_glyph(GlyphCanvas& c,int inset,int grid) {
 c.line(inset,inset,grid-inset,grid-inset);c.line(grid-inset,inset,inset,grid-inset);
}
}
