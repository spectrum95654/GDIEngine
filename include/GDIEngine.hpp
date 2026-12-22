#pragma once
// GlyphCanvas extracted from PredatorNative v0.5.85, apps/PredatorSettings/dark_ui.hpp.
// By Abel Elias Ledo Amachi. Native GDI, 4x coverage mask, no external renderer.
#include <windows.h>
#include "GDIResources.hpp"
#include "detail/GDIIconCache.hpp"
#include "detail/GDICoverageComposition.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <array>

namespace gdi_engine {
class DcState {
    HDC dc_;
    int saved_;

public:
    explicit DcState(HDC dc) noexcept : dc_(dc), saved_(dc ? SaveDC(dc) : 0) {}

    ~DcState() {
        if (saved_)
            RestoreDC(dc_, saved_);
    }

    DcState(const DcState &) = delete;
    DcState &operator=(const DcState &) = delete;

    explicit operator bool() const noexcept {
        return saved_ != 0;
    }
};

class GlyphCanvas {
    HDC target{}, dc{};
    int saved = 0, cx = 0, cy = 0, size = 0, side = 0, stride = 0;
    detail::PaintDibLease lease_;
    GdiOwner<HPEN> pen;
    std::uint32_t *bits{};
    COLORREF ink{}, paper{};
    std::uint8_t *coverage_out{};
    bool *complete{};
    static constexpr int samples = 4, max_size = 256;
    bool white_stroke = false;
    int coordinate_scale = 1;

    POINT scaled(POINT p) const noexcept {
        return {p.x * coordinate_scale, p.y * coordinate_scale};
    }

    template <class F> void scaled_points(std::initializer_list<POINT> points, F f) {
        if (coordinate_scale == 1) {
            f(points.begin(), points.size());
            return;
        }
        std::array<POINT, 128> a{};
        if (points.size() > a.size())
            return;
        std::transform(points.begin(), points.end(), a.begin(), [&](POINT p) { return scaled(p); });
        f(a.data(), points.size());
    }

public:
    // Scratch and coverage are optional; used by the common cached dispatcher.
    // Coverage buffer must have at least n*n bytes, with a distinct target DC.
    GlyphCanvas(HDC h, int x, int y, int n, COLORREF color, COLORREF background, int grid = 24,
                int stroke = 2, DibSurface *scratch = nullptr, std::uint8_t *coverage = nullptr,
                bool *success = nullptr, bool uniform_stroke = false)
        : target(h), cx(x), cy(y), size(n), ink(color), paper(background), coverage_out(coverage),
          complete(success) {
        if (complete)
            *complete = false;
        if (!h || n <= 0 || n > max_size || grid <= 0 || stroke <= 0)
            return;
        coordinate_scale = uniform_stroke ? detail::uniform_icon_scale : 1;
        if (uniform_stroke)
            stroke = grid;
        side = n * samples;
        auto *surface = scratch;
        if (surface) {
            if (!surface->ensure(h, side))
                return;
        } else {
            if (!lease_.acquire(detail::raster_dib_slot(), h, side, side, detail::raster_dib_budget))
                return;
            surface = &lease_.surface();
        }
        if (!GdiFlush())
            return;
        dc = surface->dc();
        bits = surface->bits();
        stride = surface->width();
        for (int row = 0; row < side; ++row)
            std::fill_n(bits + std::size_t(row) * stride, side, 0u);
        saved = SaveDC(dc);
        if (!saved)
            return;
        SetMapMode(dc, MM_ANISOTROPIC);
        SetWindowExtEx(dc, grid * coordinate_scale, grid * coordinate_scale, nullptr);
        SetViewportExtEx(dc, side, side, nullptr);
        SetViewportOrgEx(dc, 0, 0, nullptr);
        LOGBRUSH lb{BS_SOLID, RGB(255, 255, 255), 0};
        pen.reset(
            ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND, stroke, &lb, 0, nullptr));
        if (!pen) {
            RestoreDC(dc, saved);
            saved = 0;
            return;
        }
        const auto previous_pen = SelectObject(dc, pen.get());
        if (!previous_pen || previous_pen == HGDI_ERROR) {
            RestoreDC(dc, saved);
            saved = 0;
            return;
        }
        SelectObject(dc, GetStockObject(NULL_BRUSH));
    }

    ~GlyphCanvas() {
        const bool painted = saved != 0;
        if (!painted)
            return;
        if (!RestoreDC(dc, saved) || !GdiFlush())
            return;
        const auto rgb = [](COLORREF c) {
            return (std::uint32_t(GetRValue(c)) << 16) | (std::uint32_t(GetGValue(c)) << 8) | GetBValue(c);
        };
        detail::CoveragePalette monochrome;
        const auto &palette = monochrome.get(rgb(ink), rgb(paper));
        std::array<std::uint8_t, max_size> mask{}, whites{};
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                unsigned coverage = 0, white = 0;
                const auto *base = bits + static_cast<std::size_t>(y * samples) * stride + x * samples;
                if (white_stroke) {
                    for (int j = 0; j < samples; ++j)
                        for (int i = 0; i < samples; ++i) {
                            const auto v = base[j * stride + i] & 0xFFFFFFu;
                            if (v == 0xFF0000u)
                                ++white;
                            else if (v)
                                ++coverage;
                        }
                } else {
                    for (int j = 0; j < samples; ++j) {
                        const auto *row = base + j * stride;
                        coverage += unsigned((row[0] & 0xffffffu) != 0) +
                                    unsigned((row[1] & 0xffffffu) != 0) +
                                    unsigned((row[2] & 0xffffffu) != 0) + unsigned((row[3] & 0xffffffu) != 0);
                    }
                }
                mask[x] = static_cast<std::uint8_t>(coverage);
                whites[x] = static_cast<std::uint8_t>(white);
                if (coverage_out)
                    coverage_out[y * size + x] = mask[x];
            }
            // All source samples for this row have been read; compose in place with SSE2.
            auto *out = bits + std::size_t(y) * stride;
            if (white_stroke)
                detail::compose_coverage_white_sse2(mask.data(), whites.data(), out, size, rgb(ink),
                                                    rgb(paper));
            else
                detail::compose_coverage_sse2(mask.data(), out, size, palette);
        }
        const BOOL sent = BitBlt(target, cx - size / 2, cy - size / 2, size, size, dc, 0, 0, SRCCOPY);
        if (complete)
            *complete = sent && static_cast<bool>(pen);
    }

    GlyphCanvas(const GlyphCanvas &) = delete;
    GlyphCanvas &operator=(const GlyphCanvas &) = delete;

    int size_pixels() const noexcept {
        return size;
    }

    void line(int x, int y, int a, int b) {
        if (saved) {
            MoveToEx(dc, x * coordinate_scale, y * coordinate_scale, nullptr);
            LineTo(dc, a * coordinate_scale, b * coordinate_scale);
        }
    }

    void path(std::initializer_list<POINT> p) {
        if (saved)
            scaled_points(p, [&](const POINT *a, size_t n) { Polyline(dc, a, static_cast<int>(n)); });
    }

    void curve(int x, int y, std::initializer_list<POINT> p) {
        if (saved) {
            MoveToEx(dc, x * coordinate_scale, y * coordinate_scale, nullptr);
            scaled_points(p, [&](const POINT *a, size_t n) { PolyBezierTo(dc, a, static_cast<DWORD>(n)); });
        }
    }

    void circle(int x, int y, int r) {
        if (saved)
            Ellipse(dc, (x - r) * coordinate_scale, (y - r) * coordinate_scale, (x + r) * coordinate_scale,
                    (y + r) * coordinate_scale);
    }

    void solid(std::initializer_list<POINT> p) {
        if (saved) {
            int s = SaveDC(dc);
            if (!s)
                return;
            SelectObject(dc, GetStockObject(NULL_PEN));
            SelectObject(dc, GetStockObject(DC_BRUSH));
            SetDCBrushColor(dc, RGB(255, 255, 255));
            scaled_points(p, [&](const POINT *a, size_t n) { Polygon(dc, a, static_cast<int>(n)); });
            RestoreDC(dc, s);
        }
    }

    void filled_circle(int x, int y, int r) {
        if (saved) {
            int s = SaveDC(dc);
            if (!s)
                return;
            SelectObject(dc, GetStockObject(NULL_PEN));
            SelectObject(dc, GetStockObject(DC_BRUSH));
            SetDCBrushColor(dc, RGB(255, 255, 255));
            Ellipse(dc, (x - r) * coordinate_scale, (y - r) * coordinate_scale, (x + r) * coordinate_scale,
                    (y + r) * coordinate_scale);
            RestoreDC(dc, s);
        }
    }

    // White foreground detail, only for transient (non-monochrome-cache) icons.
    void white_path(std::initializer_list<POINT> points) {
        if (!saved || coverage_out)
            return;
        DcState state(dc);
        if (!state)
            return;
        LOGBRUSH b{BS_SOLID, RGB(255, 0, 0), 0};
        GdiOwner<HPEN> p(ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
                                      2 * coordinate_scale, &b, 0, nullptr));
        if (p) {
            auto old = SelectObject(dc, p.get());
            if (old && old != HGDI_ERROR) {
                scaled_points(points,
                              [&](const POINT *a, size_t n) { Polyline(dc, a, static_cast<int>(n)); });
                SelectObject(dc, old);
                white_stroke = true;
            }
        }
    }

    void slash() {
        if (saved) {
            int s = SaveDC(dc);
            if (!s)
                return;
            LOGBRUSH b{BS_SOLID, RGB(0, 0, 0), 0};
            auto p = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
                                  8 * coordinate_scale, &b, 0, nullptr);
            if (p) {
                SelectObject(dc, p);
                line(4, 4, 44, 44);
            }
            RestoreDC(dc, s);
            if (p)
                DeleteObject(p);
            line(4, 4, 44, 44);
        }
    }

    void rounded(int l, int t, int r, int b, int rad) {
        if (saved)
            RoundRect(dc, l * coordinate_scale, t * coordinate_scale, r * coordinate_scale,
                      b * coordinate_scale, rad * coordinate_scale, rad * coordinate_scale);
    }
};
enum class Glyph {
    System,
    Memory,
    Graphics,
    Report,
    Refresh,
    Save,
    Search,
    Filter,
    Copy,
    Paste,
    Add,
    Remove,
    Delete,
    Edit,
    Folder,
    FolderOpen,
    File,
    FileAdd,
    Wifi,
    Bluetooth,
    Ethernet,
    Usb,
    Drive,
    Mouse,
    BarChart,
    HistoryChart,
    CurveEditor,
    Activity,
    Temperature,
    Warning,
    Error,
    Success,
    Pause,
    Lock,
    Unlock,
    Terminal,
    Tree,
    Crosshair,
    LiftOff,
    Radio,
    Layers,
    Palette,
    Eraser,
    Undo,
    Redo,
    Film,
    Record,
    Play,
    Power,
    ChevronLeft,
    ChevronRight,
    ArrowUp,
    ArrowDown,
    Volume,
    VolumeMute,
    Microphone,
    MicrophoneMute,
    PreviousTrack,
    NextTrack,
    Image,
    Gamepad,
    RotateRight,
    FlipHorizontal,
    FlipVertical,
    Crop,
    SSD,
    Server,
    Printer,
    Headphones,
    Camera,
    Webcam,
    Smartphone,
    MemoryCard,
    Shield,
    ShieldCheck,
    ShieldAlert,
    Package,
    PackageCheck,
    User,
    Users,
    Wrench,
    Brush,
    Eyedropper,
    Fill,
    Rectangle,
    Ellipse,
    Text,
    Move,
    Selection,
    Home,
    Menu,
    More,
    Grid,
    List,
    Maximize,
    Minimize,
    ExternalLink,
    GitBranch,
    GitCommit,
    GitMerge,
    PullRequest,
    Code,
    Bug,
    Tag,
    Archive,
    Humidity,
    Wind,
    Rain,
    Compass,
    Gauge,
    Satellite,
    Database,
    Globe,
    WifiOff,
    BluetoothOff,
    Taskbar,
    TaskbarHide,
    Airplane,
    EthernetOff,
    MonitorOff,
    DualMonitor,
    Screenshot,
    CameraOff,
    Bell,
    BellOff,
    Pin,
    PinOff,
    NightLight,
    Leaf,
    Count,
    Monitor = System,
    Ram = Memory
};
enum class GlyphCategory { Hardware, Actions, Navigation, Connectivity, Peripherals, Charts, States };
const wchar_t *glyph_name(Glyph) noexcept;
GlyphCategory glyph_category(Glyph) noexcept;
// Optional explicit workspace or shared UI-thread cache. Color-independent masks,
// allocated on demand. No large supersampling DIB retained after a large miss.
class IconWorkspace;

namespace detail {
using GeometryPainter = void (*)(GlyphCanvas &, const void *);
void draw_geometry(HDC, int, int, int, IconKey, COLORREF, COLORREF, GeometryPainter, const void *,
                   IconWorkspace *);
}

class IconWorkspace {
    using Cache = detail::IconCache<detail::IconKey, 32>;

public:
    static constexpr int max_icon = Cache::max_icon, slots = Cache::slots;
    static constexpr std::size_t default_budget = Cache::default_budget;

    struct Stats {
        std::uint64_t hits = 0, misses = 0;
        std::size_t coverage_bytes = 0, composition_bytes = 0;
    };

private:
    DibSurface scratch_, composition_;
    Cache cache_;
    Stats stats_{};
    detail::CoveragePalette palette_;
    bool retain_scratch_ = true;
    friend void detail::draw_geometry(HDC, int, int, int, detail::IconKey, COLORREF, COLORREF,
                                      detail::GeometryPainter, const void *, IconWorkspace *);

public:
    explicit IconWorkspace(std::size_t budget = default_budget, bool retain_scratch = true) noexcept
        : cache_(budget), retain_scratch_(retain_scratch) {}

    void clear() noexcept {
        release_scratch();
        cache_.clear();
        palette_.clear();
        stats_ = {};
    }

    void release_scratch() noexcept {
        scratch_.reset();
        composition_.reset();
    }

    void set_cache_budget(std::size_t bytes) noexcept {
        cache_.set_budget(bytes);
        release_scratch();
    }

    std::size_t cache_budget() const noexcept {
        return cache_.budget();
    }

    std::size_t coverage_bytes() const noexcept {
        return cache_.bytes();
    }

    std::size_t composition_bytes() const noexcept {
        return static_cast<std::size_t>(composition_.side()) * composition_.side() * sizeof(std::uint32_t);
    }

    bool can_cache(int size) const noexcept {
        return cache_.can_cache(size);
    }

    Stats stats() const noexcept {
        return {stats_.hits, stats_.misses, coverage_bytes(), composition_bytes()};
    }
};

// Lazily initialized on first GUI draw, shared by all monochrome icon families
// on this thread. One lazy composition DC/DIB; coverage bounded by cache_budget().
IconWorkspace &shared_icon_workspace() noexcept;

namespace detail {
template <class Painter>
void cached_geometry(HDC dc, int cx, int cy, int size, IconKey key, COLORREF ink, COLORREF paper,
                     const Painter &painter, IconWorkspace *workspace = nullptr) {
    draw_geometry(
        dc, cx, cy, size, key, ink, paper,
        [](GlyphCanvas &c, const void *p) { (*static_cast<const Painter *>(p))(c); }, &painter,
        workspace ? workspace : &shared_icon_workspace());
}
}

bool basic_glyph_available(Glyph glyph) noexcept;
void draw(HDC dc, int cx, int cy, int size, Glyph glyph, COLORREF ink, COLORREF paper,
          IconWorkspace *workspace = nullptr);

// Explicit draw(...,nullptr) remains uncached for benchmarks and callers.
inline void draw_ui_glyph(HDC dc, int cx, int cy, int size, Glyph glyph, COLORREF ink, COLORREF paper,
                          IconWorkspace *workspace = nullptr) {
    draw(dc, cx, cy, size, glyph, ink, paper, workspace ? workspace : &shared_icon_workspace());
}

void fill(HDC dc, RECT r, COLORREF color);
void rounded(HDC dc, RECT r, int diameter, COLORREF paper, COLORREF outline);
}
