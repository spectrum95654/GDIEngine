#pragma once
#include "GDIResources.hpp"
#include "GDILayerModel.hpp"

namespace gdi_engine {
// Uses the existing bounded reusable raster DIB. No AlphaBlend dependency;
// preserves the destination under transparent layers. All layer coordinates
// are relative to bounds. Device-pixel DC with identity mapping expected.
inline bool paint_layers(HDC dc, RECT bounds, const PixelLayer *layers, std::size_t count) noexcept {
    if (!dc || !layers || !count || count > 256)
        return false;
    const auto w64 = std::int64_t(bounds.right) - bounds.left, h64 = std::int64_t(bounds.bottom) - bounds.top;
    if (w64 <= 0 || h64 <= 0 || w64 > 4096 || h64 > 4096 || w64 * h64 > 4194304)
        return false;
    const int w = int(w64), h = int(h64);
    detail::PaintDibLease lease;
    if (!lease.acquire(detail::raster_dib_slot(), dc, w, h, detail::raster_dib_budget))
        return false;
    auto &s = lease.surface();
    if (!BitBlt(s.dc(), 0, 0, w, h, dc, bounds.left, bounds.top, SRCCOPY) || !GdiFlush())
        return false;
    for (std::size_t i = 0; i < count; ++i)
        if (!compose_layer(s.bits(), w, h, s.width(), layers[i]))
            return false;
    return BitBlt(dc, bounds.left, bounds.top, w, h, s.dc(), 0, 0, SRCCOPY) != FALSE;
}
}
