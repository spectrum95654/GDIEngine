#pragma once
#include <windows.h>
#include <utility>
#include <cstdint>
#include <cstddef>
#include <initializer_list>

namespace gdi_engine {
// Only for owned handles, never stock objects or borrowed resources.
template <class T> class GdiOwner {
    T value_{};

public:
    GdiOwner() noexcept = default;

    explicit GdiOwner(T h) noexcept : value_(h) {}

    ~GdiOwner() {
        reset();
    }

    GdiOwner(const GdiOwner &) = delete;
    GdiOwner &operator=(const GdiOwner &) = delete;

    GdiOwner(GdiOwner &&o) noexcept : value_(o.release()) {}

    GdiOwner &operator=(GdiOwner &&o) noexcept {
        if (this != &o)
            reset(o.release());
        return *this;
    }

    T get() const noexcept {
        return value_;
    }

    explicit operator bool() const noexcept {
        return value_ != nullptr;
    }

    T release() noexcept {
        return std::exchange(value_, nullptr);
    }

    void reset(T h = nullptr) noexcept {
        if (h == value_)
            return;
        if (value_)
            DeleteObject(value_);
        value_ = h;
    }
};

// Owned HICON (e.g. CopyIcon or SHGetFileInfoW with SHGFI_ICON). Never adopt LR_SHARED
// or an icon borrowed from another HWND. Independent of GdiOwner/DeleteObject.
class IconOwner {
    HICON value_{};

public:
    IconOwner() noexcept = default;

    explicit IconOwner(HICON icon) noexcept : value_(icon) {}

    ~IconOwner() {
        reset();
    }

    IconOwner(const IconOwner &) = delete;
    IconOwner &operator=(const IconOwner &) = delete;

    IconOwner(IconOwner &&other) noexcept : value_(other.release()) {}

    IconOwner &operator=(IconOwner &&other) noexcept {
        if (this != &other)
            reset(other.release());
        return *this;
    }

    HICON get() const noexcept {
        return value_;
    }

    explicit operator bool() const noexcept {
        return value_ != nullptr;
    }

    HICON release() noexcept {
        return std::exchange(value_, nullptr);
    }

    void reset(HICON icon = nullptr) noexcept {
        if (icon == value_)
            return;
        if (value_)
            DestroyIcon(value_);
        value_ = icon;
    }
};

// Borrowed native icon; compose into the caller's existing buffered DIB.
inline bool paint_native_icon(HDC dc, RECT bounds, HICON icon) noexcept {
    if (!dc || !icon || bounds.right <= bounds.left || bounds.bottom <= bounds.top)
        return false;
    if (!RectVisible(dc, &bounds))
        return true;
    return DrawIconEx(dc, bounds.left, bounds.top, icon, bounds.right - bounds.left,
                      bounds.bottom - bounds.top, 0, nullptr, DI_NORMAL) != FALSE;
}

class PaintScope {
    HWND hwnd_;
    PAINTSTRUCT ps_{};
    HDC dc_;

public:
    explicit PaintScope(HWND w) noexcept : hwnd_(w), dc_(BeginPaint(w, &ps_)) {}

    ~PaintScope() {
        if (dc_)
            EndPaint(hwnd_, &ps_);
    }

    PaintScope(const PaintScope &) = delete;
    PaintScope &operator=(const PaintScope &) = delete;

    HDC dc() const noexcept {
        return dc_;
    }

    RECT dirty() const noexcept {
        return ps_.rcPaint;
    }
};

// Shared 32-bit, top-down BI_RGB surface. The original square glyph API
// remains exact; rectangular clients use their own stride (width()).
class DibSurface {
    HDC dc_{};
    HBITMAP bitmap_{};
    HGDIOBJ previous_{};
    std::uint32_t *bits_{};
    int width_{}, height_{};

public:
    DibSurface() noexcept = default;

    ~DibSurface() {
        reset();
    }

    DibSurface(const DibSurface &) = delete;
    DibSurface &operator=(const DibSurface &) = delete;

    // Check destruction results; retain ownership if a deletion fails.
    bool reset_checked() noexcept {
        bits_ = nullptr;
        width_ = height_ = 0;
        if (dc_) {
            GdiFlush();
            if (previous_)
                SelectObject(dc_, previous_);
            if (!DeleteDC(dc_))
                return false;
            dc_ = nullptr;
            previous_ = nullptr;
        }
        if (bitmap_) {
            if (!DeleteObject(bitmap_))
                return false;
            bitmap_ = nullptr;
        }
        previous_ = nullptr;
        return true;
    }

    void reset() noexcept {
        (void)reset_checked();
    }

    bool ensure_rect(HDC target, int w, int h) noexcept {
        if (w <= 0 || h <= 0 || w > 8192 || h > 8192 || static_cast<long long>(w) * h > 16777216)
            return false;
        if (dc_ && width_ == w && height_ == h)
            return true;
        if (!reset_checked())
            return false;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        dc_ = CreateCompatibleDC(target);
        if (!dc_)
            return false;
        void *pixels = nullptr;
        bitmap_ = CreateDIBSection(target, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
        if (!bitmap_ || !pixels) {
            reset();
            return false;
        }
        auto old = SelectObject(dc_, bitmap_);
        if (!old || old == HGDI_ERROR) {
            reset();
            return false;
        }
        previous_ = old;
        bits_ = static_cast<std::uint32_t *>(pixels);
        width_ = w;
        height_ = h;
        return true;
    }

    bool ensure_rect_capacity(HDC target, int w, int h) noexcept {
        if (w <= 0 || h <= 0 || w > 8192 || h > 8192 || static_cast<long long>(w) * h > 16777216)
            return false;
        return (dc_ && width_ >= w && height_ >= h) || ensure_rect(target, w, h);
    }

    bool ensure(HDC target, int side) noexcept {
        return side > 0 && side <= 1024 && ensure_rect(target, side, side);
    }

    bool ensure_capacity(HDC target, int side) noexcept {
        return side > 0 && side <= 1024 &&
               ((dc_ && width_ == height_ && width_ >= side) || ensure(target, side));
    }

    int side() const noexcept {
        return width_;
    }

    int width() const noexcept {
        return width_;
    }

    int height() const noexcept {
        return height_;
    }

    std::size_t bytes() const noexcept {
        return static_cast<std::size_t>(width_) * height_ * 4;
    }

    HDC dc() const noexcept {
        return dc_;
    }

    std::uint32_t *bits() const noexcept {
        return bits_;
    }
};

namespace detail {
// Studio-only effective DPI for one preview subtree on the UI thread. No
// per-HWND storage, no overrides in ordinary consuming applications.
struct PreviewDpi {
    HWND root{};
    unsigned dpi = 0;
};

inline PreviewDpi &preview_dpi() noexcept {
    thread_local PreviewDpi state;
    return state;
}

inline void set_preview_dpi(HWND root, unsigned dpi) noexcept {
    preview_dpi() = {root, dpi};
}

inline void clear_preview_dpi(HWND root) noexcept {
    if (preview_dpi().root == root)
        preview_dpi() = {};
}

inline unsigned render_dpi(HWND h) noexcept {
    const auto state = preview_dpi();
    if (state.root && state.dpi && (h == state.root || IsChild(state.root, h)))
        return state.dpi;
    const auto d = GetDpiForWindow(h);
    return d ? d : 96u;
}

// One bounded scratch surface per role and UI thread, not per HWND. A nested
// paint gets a transient surface rather than overwriting its caller's pixels.
struct PaintDibSlot {
    DibSurface surface;
    bool busy = false, trim_pending = false, trim_failed = false;
    std::size_t limit = static_cast<std::size_t>(-1);

    void trim() noexcept {
        if (busy)
            trim_pending = true;
        else {
            trim_failed = !surface.reset_checked();
            trim_pending = trim_failed;
        }
    }

    void relinquish() noexcept {
        busy = false;
        if (trim_pending)
            trim();
    }
};

inline PaintDibSlot &frame_dib_slot() noexcept {
    thread_local PaintDibSlot slot;
    return slot;
}

inline PaintDibSlot &raster_dib_slot() noexcept {
    thread_local PaintDibSlot slot;
    return slot;
}

inline PaintDibSlot &stroke_dib_slot() noexcept {
    thread_local PaintDibSlot slot;
    return slot;
}

inline constexpr std::size_t frame_dib_budget = 4u * 1024 * 1024;
inline constexpr std::size_t raster_dib_budget = 256u * 1024;
inline constexpr std::size_t stroke_dib_budget = 512u * 1024;

class PaintDibLease {
    DibSurface local_;
    PaintDibSlot *slot_{};
    DibSurface *surface_{};

public:
    PaintDibLease() noexcept = default;

    ~PaintDibLease() {
        if (slot_)
            slot_->relinquish();
    }

    PaintDibLease(const PaintDibLease &) = delete;
    PaintDibLease &operator=(const PaintDibLease &) = delete;

    bool acquire(PaintDibSlot &slot, HDC dc, int w, int h, std::size_t budget) noexcept {
        if (surface_ || w <= 0 || h <= 0 || w > 8192 || h > 8192 || static_cast<long long>(w) * h > 16777216)
            return false;
        const auto bytes = static_cast<std::size_t>(w) * h * 4;
        budget = budget < slot.limit ? budget : slot.limit;
        if (!slot.busy && slot.trim_pending)
            slot.trim();
        if (!slot.busy && !slot.trim_failed && bytes <= budget &&
            GetDeviceCaps(dc, TECHNOLOGY) == DT_RASDISPLAY) {
            slot.busy = true;
            slot_ = &slot;
            // Grow independently when combined footprint fits the budget.
            const int cw = slot.surface.width() > w ? slot.surface.width() : w;
            const int ch = slot.surface.height() > h ? slot.surface.height() : h;
            const bool fits = static_cast<std::size_t>(cw) * ch * 4 <= budget;
            if ((slot.surface.bytes() <= budget || slot.surface.reset_checked()) &&
                slot.surface.ensure_rect_capacity(dc, fits ? cw : w, fits ? ch : h)) {
                surface_ = &slot.surface;
                return true;
            }
            slot.relinquish();
            slot_ = nullptr;
        }
        if (!local_.ensure_rect(dc, w, h))
            return false;
        surface_ = &local_;
        return true;
    }

    DibSurface &surface() const noexcept {
        return *surface_;
    }

    void discard_on_release() noexcept {
        if (slot_)
            slot_->trim();
    }
};
}

// Optional explicit trim for a resident app after its GUI is destroyed.
// Active surfaces are released when their outer lease ends.
inline void release_paint_surfaces() noexcept {
    for (auto *slot : {&detail::frame_dib_slot(), &detail::raster_dib_slot(), &detail::stroke_dib_slot()})
        slot->trim();
}

// Per UI thread retained-memory limits. Zero disables retention for that role;
// transient surfaces remain available to preserve buffered rendering.
struct PaintCacheLimits {
    std::size_t frame = detail::frame_dib_budget, raster = detail::raster_dib_budget,
                stroke = detail::stroke_dib_budget;
};

struct PaintCacheStats {
    std::size_t frame = 0, raster = 0, stroke = 0;
    PaintCacheLimits limits{};
    unsigned busy = 0;
};

inline PaintCacheStats paint_cache_stats() noexcept {
    auto &f = detail::frame_dib_slot();
    auto &r = detail::raster_dib_slot();
    auto &s = detail::stroke_dib_slot();
    return {f.surface.bytes(),
            r.surface.bytes(),
            s.surface.bytes(),
            {f.limit < detail::frame_dib_budget ? f.limit : detail::frame_dib_budget,
             r.limit < detail::raster_dib_budget ? r.limit : detail::raster_dib_budget,
             s.limit < detail::stroke_dib_budget ? s.limit : detail::stroke_dib_budget},
            unsigned(f.busy) + unsigned(r.busy) + unsigned(s.busy)};
}

inline void set_paint_cache_limits(PaintCacheLimits limits) noexcept {
    auto set = [](detail::PaintDibSlot &slot, std::size_t limit, std::size_t maximum) {
        slot.limit = limit < maximum ? limit : maximum;
        if (slot.surface.bytes() > slot.limit)
            slot.trim();
    };
    set(detail::frame_dib_slot(), limits.frame, detail::frame_dib_budget);
    set(detail::raster_dib_slot(), limits.raster, detail::raster_dib_budget);
    set(detail::stroke_dib_slot(), limits.stroke, detail::stroke_dib_budget);
}

// Buffered display paint only. Oversized or unsupported DCs and resource
// failures return false instead of switching to an unbuffered renderer.
// The caller may retry in a later paint; explicit HDC drawing primitives are
// separate and can be used to compose into a caller-owned DIB.
template <class Painter> bool paint_region(HDC dc, RECT r, Painter painter) noexcept {
    if (!dc)
        return false;
    RECT dirty{};
    const int region = GetClipBox(dc, &dirty);
    if (region == NULLREGION)
        return true;
    if (region == ERROR)
        return false;
    if (!IntersectRect(&dirty, &dirty, &r))
        return true;
    if (GetMapMode(dc) != MM_TEXT || GetDeviceCaps(dc, TECHNOLOGY) != DT_RASDISPLAY)
        return false;
    const int w = dirty.right - dirty.left, h = dirty.bottom - dirty.top;
    detail::PaintDibLease lease;
    if (!lease.acquire(detail::frame_dib_slot(), dc, w, h, detail::frame_dib_budget))
        return false;
    auto mem = lease.surface().dc();
    const int saved = SaveDC(mem);
    if (!saved) {
        lease.discard_on_release();
        return false;
    }
    if (!SetViewportOrgEx(mem, -dirty.left, -dirty.top, nullptr) ||
        IntersectClipRect(mem, dirty.left, dirty.top, dirty.right, dirty.bottom) == ERROR ||
        !BitBlt(mem, dirty.left, dirty.top, w, h, dc, dirty.left, dirty.top, SRCCOPY)) {
        if (!RestoreDC(mem, saved))
            lease.discard_on_release();
        return false;
    }
    painter(mem);
    const auto transferred = BitBlt(dc, dirty.left, dirty.top, w, h, mem, dirty.left, dirty.top, SRCCOPY);
    if (!RestoreDC(mem, saved))
        lease.discard_on_release();
    return transferred != FALSE;
}

template <class Painter> bool paint_frame(HWND h, HDC dc, Painter painter) noexcept {
    RECT r{};
    return dc && GetClientRect(h, &r) && paint_region(dc, r, painter);
}

class MenuOwner {
    HMENU value_;

public:
    explicit MenuOwner(HMENU h) noexcept : value_(h) {}

    ~MenuOwner() {
        if (value_)
            DestroyMenu(value_);
    }

    MenuOwner(const MenuOwner &) = delete;
    MenuOwner &operator=(const MenuOwner &) = delete;

    HMENU get() const noexcept {
        return value_;
    }

    explicit operator bool() const noexcept {
        return value_ != nullptr;
    }
};
}
