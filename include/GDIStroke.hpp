#pragma once
#include "GDIStrokeModel.hpp"
#include "GDIResources.hpp"
#include <cstring>
#include "detail/GDIPixelSse2.hpp"

namespace gdi_engine {
// Leased final-resolution premultiplied DIB, clipped to the paint region.
// Max coverage joins a single stroke without repeatedly blending its vertices.
// Flush before drawing other colors; no background assumptions or cached content.
class SmoothStroke final {
    HDC dc_{};
    detail::PaintDibLease lease_;
    GdiOwner<HPEN> pen_;
    std::uint32_t *pixels_{};
    RECT bounds_{};
    int width_{}, height_{}, stride_{};
    double radius_{};
    COLORREF color_{};
    StrokePoint last_{};
    bool connected_ = false, valid_ = false, dirty_ = false;
    int saved_ = 0;

    void blend_pixel(int x, int y, unsigned a) noexcept {
        auto &dst = pixels_[static_cast<std::size_t>(y - bounds_.top) * stride_ + (x - bounds_.left)];
        if (a > (dst >> 24)) {
            dst = stroke_model::premultiply(a, GetRValue(color_), GetGValue(color_), GetBValue(color_));
            dirty_ = true;
        }
    }

    void segment(StrokePoint a, StrokePoint b) noexcept {
        if (!valid_)
            return;
        if (pixels_) {
            stroke_model::capsule(a, b, radius_, bounds_.left, bounds_.top, bounds_.right, bounds_.bottom,
                                  [this](int x, int y, unsigned alpha) { blend_pixel(x, y, alpha); });
            return;
        }
        if (!pen_)
            return;
        const int ax = static_cast<int>(std::lround(a.x)), ay = static_cast<int>(std::lround(a.y)),
                  bx = static_cast<int>(std::lround(b.x)), by = static_cast<int>(std::lround(b.y));
        if (ax == bx && ay == by) {
            SetPixelV(dc_, ax, ay, color_);
            return;
        }
        MoveToEx(dc_, ax, ay, nullptr);
        LineTo(dc_, bx, by);
        SetPixelV(dc_, bx, by, color_);
    }

public:
    SmoothStroke(HDC dc, RECT bounds, unsigned dpi, COLORREF color, StrokeStyle style = {}) noexcept
        : dc_(dc), color_(color) {
        if (!dc || !std::isfinite(style.width))
            return;
        radius_ = std::clamp(style.width * std::clamp(dpi ? dpi : 96u, 48u, 768u) / 192.0, 0.5, 128.0);
        RECT clip{};
        const int region = GetClipBox(dc, &clip);
        if (region == ERROR || region == NULLREGION || !IntersectRect(&bounds_, &bounds, &clip))
            return;
        width_ = bounds_.right - bounds_.left;
        height_ = bounds_.bottom - bounds_.top;
        saved_ = SaveDC(dc);
        if (!saved_)
            return;
        IntersectClipRect(dc, bounds_.left, bounds_.top, bounds_.right, bounds_.bottom);
        valid_ = true;
        if (style.antialias && static_cast<long long>(width_) * height_ <= 1048576) {
            if (lease_.acquire(detail::stroke_dib_slot(), dc, width_, height_, detail::stroke_dib_budget) &&
                GdiFlush()) {
                auto &surface = lease_.surface();
                pixels_ = surface.bits();
                stride_ = surface.width();
                for (int y = 0; y < height_; ++y)
                    std::memset(pixels_ + static_cast<std::size_t>(y) * stride_, 0,
                                static_cast<std::size_t>(width_) * 4);
            }
        }
        if (style.antialias && !pixels_) {
            valid_ = false;
            return;
        }
        if (!pixels_) {
            pen_.reset(CreatePen(PS_SOLID, std::max(1, static_cast<int>(std::lround(radius_ * 2))), color_));
            if (pen_)
                SelectObject(dc_, pen_.get());
        }
    }

    ~SmoothStroke() {
        finish();
        if (saved_)
            RestoreDC(dc_, saved_);
    }

    SmoothStroke(const SmoothStroke &) = delete;
    SmoothStroke &operator=(const SmoothStroke &) = delete;

    void point(StrokePoint p) noexcept {
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || std::abs(p.x) > 1e8 || std::abs(p.y) > 1e8) {
            gap();
            return;
        }
        segment(connected_ ? last_ : p, p);
        last_ = p;
        connected_ = true;
    }

    void gap() noexcept {
        connected_ = false;
    }

    void dot(StrokePoint p) noexcept {
        gap();
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || std::abs(p.x) > 1e8 || std::abs(p.y) > 1e8)
            return;
        if (pixels_)
            point(p);
        else if (valid_) {
            GdiOwner<HBRUSH> brush(CreateSolidBrush(color_));
            if (brush) {
                auto oldbrush = SelectObject(dc_, brush.get());
                auto oldpen = SelectObject(dc_, GetStockObject(NULL_PEN));
                Ellipse(dc_, static_cast<int>(std::floor(p.x - radius_)),
                        static_cast<int>(std::floor(p.y - radius_)),
                        static_cast<int>(std::ceil(p.x + radius_ + 1)),
                        static_cast<int>(std::ceil(p.y + radius_ + 1)));
                SelectObject(dc_, oldpen);
                SelectObject(dc_, oldbrush);
            }
        }
        gap();
    }

    void finish() noexcept {
        if (pixels_ && dirty_) {
            detail::PaintDibLease background;
            if (background.acquire(detail::raster_dib_slot(), dc_, width_, height_,
                                   detail::raster_dib_budget)) {
                auto &target = background.surface();
                if (BitBlt(target.dc(), 0, 0, width_, height_, dc_, bounds_.left, bounds_.top, SRCCOPY) &&
                    GdiFlush()) {
                    for (int y = 0; y < height_; ++y)
                        detail::blend_pixels_sse2(target.bits() + std::size_t(y) * target.width(),
                                                  pixels_ + std::size_t(y) * stride_, width_, 255, true);
                    BitBlt(dc_, bounds_.left, bounds_.top, width_, height_, target.dc(), 0, 0, SRCCOPY);
                    GdiFlush();
                }
            }
            for (int y = 0; y < height_; ++y)
                std::memset(pixels_ + std::size_t(y) * stride_, 0, std::size_t(width_) * 4);
            dirty_ = false;
        }
        gap();
    }
};
}
