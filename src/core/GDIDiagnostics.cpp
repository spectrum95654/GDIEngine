#include "GDIDiagnostics.hpp"
#include <vector>
#include <cwchar>

namespace gdi_engine {
DirtyRegionSnapshot inspect_dirty_region(HWND h) noexcept {
    DirtyRegionSnapshot out;
    RECT client{};
    if (!h || !GetClientRect(h, &client))
        return out;
    out.client_pixels = std::uint64_t(client.right) * client.bottom;
    GdiOwner<HRGN> r(CreateRectRgn(0, 0, 0, 0));
    if (!r || GetUpdateRgn(h, r.get(), FALSE) <= NULLREGION)
        return out;
    GetRgnBox(r.get(), &out.bounds);
    auto bytes = GetRegionData(r.get(), 0, nullptr);
    if (!bytes || bytes > 1024 * 1024)
        return out;
    try {
        std::vector<DWORD> buf((bytes + sizeof(DWORD) - 1) / sizeof(DWORD));
        auto data = reinterpret_cast<RGNDATA *>(buf.data());
        if (GetRegionData(r.get(), bytes, data) != bytes)
            return out;
        auto rects = reinterpret_cast<const RECT *>(data->Buffer);
        out.rectangles = data->rdh.nCount;
        for (DWORD i = 0; i < out.rectangles; ++i) {
            RECT clipped{};
            if (IntersectRect(&clipped, &client, &rects[i]))
                out.pixels += std::uint64_t(clipped.right - clipped.left) * (clipped.bottom - clipped.top);
        }
    } catch (...) {}
    return out;
}

void paint_inspector(HDC dc, RECT area, unsigned dpi, const Theme &t, HFONT f, const RECT *a, std::size_t n,
                     InspectorOptions o, RECT dirty) noexcept {
    if (!dc || !a || n > 4096)
        return;
    GdiOwner<HPEN> pen(CreatePen(PS_DOT, 1, t.accent));
    DcState g(dc);
    if (!g)
        return;
    IntersectClipRect(dc, area.left, area.top, area.right, area.bottom);
    if (pen)
        SelectObject(dc, pen.get());
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    for (std::size_t i = 0; i < n; ++i) {
        auto r = a[i];
        if (o.bounds)
            Rectangle(dc, r.left, r.top, r.right, r.bottom);
        if (o.margins) {
            RECT inner = r;
            InflateRect(&inner, -scale(4, dpi), -scale(4, dpi));
            if (inner.right > inner.left && inner.bottom > inner.top)
                Rectangle(dc, inner.left, inner.top, inner.right, inner.bottom);
        }
        if (o.bounds && r.bottom - r.top >= scale(18, dpi)) {
            wchar_t text[64]{};
            swprintf_s(text, 64, L"%d x %d DIP", MulDiv(r.right - r.left, 96, dpi ? dpi : 96),
                       MulDiv(r.bottom - r.top, 96, dpi ? dpi : 96));
            DrawContext(dc, dpi, t)
                .text({r.left, r.top, r.right, r.top + scale(18, dpi)}, text, f, t.accent,
                      DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        }
    }
    if (o.invalid) {
        GdiOwner<HPEN> red(CreatePen(PS_SOLID, 1, RGB(200, 65, 65)));
        if (red) {
            auto old = SelectObject(dc, red.get());
            Rectangle(dc, dirty.left, dirty.top, dirty.right, dirty.bottom);
            SelectObject(dc, old);
        }
    }
}
}
