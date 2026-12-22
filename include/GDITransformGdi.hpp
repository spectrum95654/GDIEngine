#pragma once
#include "GDIEngine.hpp"
#include "GDITransform.hpp"

namespace gdi_engine {
// Scoped transform for GDI vector primitives. Does not transform HWNDs or
// guarantee compatibility with device-pixel cached DIB/BitBlt painters.
class GdiTransformScope {
    DcState state_;
    bool active_ = false;

public:
    GdiTransformScope(HDC dc, const Transform2D &t) noexcept : state_(dc) {
        if (!dc || !state_ || !t.valid())
            return;
        constexpr auto max = std::numeric_limits<float>::max();
        for (double v : {t.m11, t.m12, t.m21, t.m22, t.dx, t.dy})
            if (std::abs(v) > max)
                return;
        XFORM x{float(t.m11), float(t.m21), float(t.m12), float(t.m22), float(t.dx), float(t.dy)};
        active_ =
            SetGraphicsMode(dc, GM_ADVANCED) != 0 && ModifyWorldTransform(dc, &x, MWT_RIGHTMULTIPLY) != FALSE;
    }

    explicit operator bool() const noexcept {
        return active_;
    }
};
}
