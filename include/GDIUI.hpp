#pragma once
#include "GDIEngine.hpp"
#include "GDILayout.hpp"
#include "GDIVisualMetrics.hpp"
#include "GDIProgressModel.hpp"
#include "GDIExtraModel.hpp"
#include "GDIActionModel.hpp"

namespace gdi_engine {
enum class ColorButtonStyle;
enum class FocusStyle { Reinforced, Outer };

struct Theme {
    COLORREF background = RGB(255, 255, 255), surface = RGB(248, 249, 250), border = RGB(220, 225, 230),
             text = RGB(35, 35, 35), muted = RGB(100, 108, 118), accent = RGB(0, 113, 197),
             selected = RGB(232, 242, 251), disabled = RGB(247, 247, 247), selected_text = CLR_INVALID;
    FocusStyle focus_style = FocusStyle::Reinforced;
};

constexpr Theme light_theme() noexcept {
    return {};
}

constexpr Theme dark_theme() noexcept {
    return {RGB(27, 29, 32),    RGB(37, 40, 44),   RGB(64, 70, 77), RGB(241, 242, 244),
            RGB(169, 177, 185), RGB(81, 168, 237), RGB(38, 67, 91), RGB(32, 34, 37)};
}

// Shared semantic palette. selected_text is set by the high-contrast theme.
struct ControlVisual {
    bool disabled = false, hot = false, pressed = false, focused = false, selected = false;
};

struct ControlColors {
    COLORREF paper, border, ink;
};

inline constexpr int control_radius = standard_visual_metrics.button_radius, control_padding = 10;

constexpr COLORREF mix_color(COLORREF a, COLORREF b, unsigned weight) noexcept {
    weight = std::min(weight, 100u);
    auto mix = [weight](unsigned x, unsigned y) { return (x * (100 - weight) + y * weight + 50) / 100; };
    return RGB(mix(GetRValue(a), GetRValue(b)), mix(GetGValue(a), GetGValue(b)),
               mix(GetBValue(a), GetBValue(b)));
}

constexpr ControlColors control_colors(const Theme &t, ControlVisual s) noexcept {
    if (s.disabled)
        return {t.disabled, t.border, t.muted};
    const bool marked = s.hot || s.pressed || s.selected;
    const bool hc = t.selected_text != CLR_INVALID;
    return {hc && marked ? t.selected
            : s.pressed  ? mix_color(t.selected, t.accent, 18)
            : s.selected ? t.selected
            : s.hot      ? mix_color(t.surface, t.text, 6)
                         : t.surface,
            s.focused || s.selected ? t.accent
            : s.hot && !hc          ? mix_color(t.border, t.text, 12)
                                    : t.border,
            marked && hc ? t.selected_text : t.text};
}
// Read-only values are not disabled editors: they have a distinct semantic role.
enum class ReadonlyValueKind { Neutral, Dynamic, Preset };

constexpr ControlColors readonly_value_colors(const Theme &t, bool dark, ReadonlyValueKind kind) noexcept {
    if (t.selected_text != CLR_INVALID || kind == ReadonlyValueKind::Neutral)
        return {t.surface, t.border, t.text};
    const bool live = kind == ReadonlyValueKind::Dynamic;
    const COLORREF ink =
        live ? (dark ? RGB(242, 191, 97) : RGB(135, 82, 0)) : (dark ? RGB(142, 193, 239) : RGB(38, 95, 151));
    const COLORREF paper =
        live ? (dark ? RGB(58, 48, 33) : RGB(255, 245, 220)) : (dark ? RGB(35, 48, 62) : RGB(232, 242, 252));
    return {paper, mix_color(paper, ink, 35), ink};
}

// Shared thermal/telemetry roles. Preserve the existing curve and compact card palettes.
struct TelemetryPalette {
    COLORREF cpu, gpu, system;
};

inline constexpr TelemetryPalette thermal_curve_palette{RGB(190, 91, 37), RGB(42, 117, 189),
                                                        RGB(39, 149, 107)};
inline constexpr TelemetryPalette thermal_icon_palette{RGB(190, 110, 61), RGB(65, 126, 176),
                                                       RGB(62, 151, 126)};

inline constexpr TelemetryPalette thermal_label_palette(bool dark) noexcept {
    return dark ? TelemetryPalette{RGB(216, 160, 120), RGB(138, 194, 231), RGB(119, 195, 169)}
                : TelemetryPalette{RGB(181, 104, 47), RGB(57, 120, 176), RGB(56, 138, 112)};
}

 
// Semantic hardware colors for dashboards and device cards. The palette is
// intentionally independent from application branding; hosts choose where to
// apply each role. Each role carries foreground, surface and border colors.
struct SemanticColor {
    COLORREF ink, paper, border;
};

struct HardwarePalette {
    SemanticColor cpu, gpu, memory, storage, network, battery, cooling, performance, system;
};

constexpr HardwarePalette hardware_palette(bool dark) noexcept {
    return dark
        ? HardwarePalette{
              {RGB(242, 166, 126), RGB(63, 43, 35), RGB(105, 68, 53)},   // CPU
              {RGB(137, 193, 242), RGB(35, 51, 68), RGB(64, 94, 122)},   // GPU
              {RGB(196, 165, 245), RGB(52, 42, 68), RGB(91, 70, 119)},  // Memory
              {RGB(120, 205, 190), RGB(34, 57, 54), RGB(59, 99, 91)},   // Storage
              {RGB(123, 197, 226), RGB(34, 52, 64), RGB(58, 91, 112)},  // Network
              {RGB(139, 218, 153), RGB(35, 57, 40), RGB(62, 105, 70)},  // Battery
              {RGB(117, 211, 205), RGB(31, 57, 57), RGB(54, 101, 100)},// Cooling
              {RGB(202, 169, 245), RGB(52, 42, 68), RGB(91, 70, 119)}, // Performance
              {RGB(184, 193, 203), RGB(45, 49, 55), RGB(76, 84, 94)}} // System
        : HardwarePalette{
              {RGB(161, 75, 30), RGB(255, 239, 229), RGB(237, 196, 174)}, // CPU
              {RGB(35, 101, 162), RGB(230, 242, 255), RGB(185, 212, 239)}, // GPU
              {RGB(105, 68, 153), RGB(244, 237, 255), RGB(213, 197, 239)}, // Memory
              {RGB(27, 112, 99), RGB(230, 248, 244), RGB(183, 224, 215)}, // Storage
              {RGB(26, 104, 139), RGB(230, 246, 252), RGB(184, 222, 236)}, // Network
              {RGB(35, 119, 58), RGB(232, 248, 236), RGB(188, 226, 196)}, // Battery
              {RGB(20, 112, 108), RGB(228, 247, 246), RGB(177, 224, 222)}, // Cooling
              {RGB(105, 68, 153), RGB(244, 237, 255), RGB(213, 197, 239)}, // Performance
              {RGB(77, 88, 101), RGB(239, 242, 246), RGB(207, 214, 222)}}; // System
}

// High-contrast users receive the system theme rather than decorative colors.
inline HardwarePalette hardware_palette(const Theme &theme, bool dark) noexcept {
    if (theme.selected_text == CLR_INVALID)
        return hardware_palette(dark);
    const SemanticColor neutral{theme.text, theme.surface, theme.border};
    return {neutral, neutral, neutral, neutral, neutral, neutral, neutral, neutral, neutral};
}

inline constexpr COLORREF battery_status_ink(bool dark) noexcept {
    return dark ? RGB(101, 199, 124) : RGB(42, 144, 76);
}

// Use the system palette in high contrast; status never depends on color alone.
inline COLORREF progress_ink(const Theme &t, ProgressStatus status, bool enabled = true) noexcept {
    if (!enabled)
        return t.muted;
    if (t.selected_text != CLR_INVALID)
        return t.accent;
    switch (status) {
    case ProgressStatus::Success:
        return RGB(36, 138, 78);
    case ProgressStatus::Error:
        return RGB(205, 55, 62);
    case ProgressStatus::Paused:
    case ProgressStatus::Warning:
        return RGB(178, 118, 20);
    default:
        return t.accent;
    }
}

inline COLORREF notice_ink(const Theme &t, NoticeKind kind) noexcept {
    if (t.selected_text != CLR_INVALID)
        return kind == NoticeKind::Inactive ? t.muted : t.text;
    switch (kind) {
    case NoticeKind::Success:
        return RGB(36, 138, 78);
    case NoticeKind::Warning:
        return RGB(178, 118, 20);
    case NoticeKind::Error:
        return RGB(205, 55, 62);
    case NoticeKind::Inactive:
        return t.muted;
    default:
        return t.accent;
    }
}

inline COLORREF progress_contrast(COLORREF c) noexcept {
    return 299u * GetRValue(c) + 587u * GetGValue(c) + 114u * GetBValue(c) >= 145000u ? RGB(0, 0, 0)
                                                                                      : RGB(255, 255, 255);
}

inline unsigned window_dpi(HWND h) noexcept {
    return detail::render_dpi(h);
}

HFONT create_font(unsigned dpi, int logical_size = standard_visual_metrics.text_size,
                  const wchar_t *face = default_font_face, int weight = font_regular_weight) noexcept;
void place(HWND control, int x, int y, int width, int height) noexcept;

// Use only while processing interactive WM_SIZE. Positions remain synchronous;
// painting is left to the normal update queue rather than MoveWindow's immediate
// UpdateWindow. Nested layouts inherit the scope on the UI thread.
class LiveLayoutScope final {
    bool active_;

public:
    explicit LiveLayoutScope(bool active = true) noexcept;
    ~LiveLayoutScope();
    LiveLayoutScope(const LiveLayoutScope &) = delete;
    LiveLayoutScope &operator=(const LiveLayoutScope &) = delete;
};

// Independent siblings only: the caller must commit before reading their new
// bounds. No redraw suppression; newly exposed areas retain normal invalidation.
class ChildLayoutBatch final {
    struct Entry {
        HWND hwnd{};
        int x{}, y{}, width{}, height{};
        UINT flags{};
    };

    HWND parent_{};
    Entry entries_[32]{};
    unsigned count_{};
    void push(Entry entry) noexcept;

public:
    explicit ChildLayoutBatch(HWND parent) noexcept : parent_(parent) {}

    ~ChildLayoutBatch() {
        commit();
    }

    ChildLayoutBatch(const ChildLayoutBatch &) = delete;
    ChildLayoutBatch &operator=(const ChildLayoutBatch &) = delete;
    void set(HWND child, int x, int y, int width, int height, bool visible = true) noexcept;
    void hide(HWND child) noexcept;
    void commit() noexcept;
};

// Invalidates only the two changed child HWNDs, never the entire parent.
inline void invalidate_transition(HWND previous, HWND current) noexcept {
    if (previous == current)
        return;
    if (previous)
        InvalidateRect(previous, nullptr, FALSE);
    if (current)
        InvalidateRect(current, nullptr, FALSE);
}

// Paint the exterior, edge and face together; background is the actual host color.
// Radius is in physical pixels (not diameter).
void paint_rounded_frame(HDC, RECT, int radius, COLORREF background, COLORREF face, COLORREF edge,
                         int stroke = 1) noexcept;

inline bool keyboard_focus_visible(HWND h) noexcept {
    return h && IsWindowEnabled(h) && GetFocus() == h &&
           !(SendMessageW(h, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS);
}

inline bool keyboard_focus_visible(const DRAWITEMSTRUCT &d) noexcept {
    return !(d.itemState & (ODS_DISABLED | ODS_NOFOCUSRECT)) && (d.itemState & ODS_FOCUS) &&
           (!d.hwndItem || !(SendMessageW(d.hwndItem, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS));
}

// Call before IsDialogMessage/DispatchMessage for mouse/keyboard input modality.
void update_focus_input(const MSG &) noexcept;
void paint_focus_frame(HDC, RECT, unsigned, int radius, const Theme &, COLORREF face, COLORREF edge,
                       bool focused) noexcept;
void paint_focus_outline(HDC, RECT, unsigned, COLORREF) noexcept;
using ButtonIconPainter = void (*)(HDC, RECT, COLORREF, COLORREF, const void *) noexcept;
void paint_button_surface(HDC, RECT, unsigned, const Theme &, HFONT, const wchar_t *, const ActionLayout &,
                          ControlColors, COLORREF, bool, ButtonIconPainter, const void *,
                          const RECT *content_bounds = nullptr) noexcept;
// Generic color selector: exact RGB, selectable marker and four layouts, no extra HWND.
void paint_colored_button(HDC, RECT, unsigned, const Theme &, HFONT, const wchar_t *, const ActionLayout &,
                          COLORREF, ColorButtonStyle, ControlVisual) noexcept;

// Borrowed HDC, font and label. All drawing is synchronous; caller owns input and state.
class DrawContext {
    HDC dc_;
    unsigned dpi_;
    const Theme &theme_;
    IconWorkspace *workspace_;

    int px(int n) const noexcept {
        return scale(n, dpi_);
    }

public:
    DrawContext(HDC dc, unsigned dpi, const Theme &theme, IconWorkspace *workspace = nullptr) noexcept
        : dc_(dc), dpi_(dpi), theme_(theme), workspace_(workspace) {}

    void background(RECT r) const;
    void panel(RECT r, int radius = 10) const;
    void text(RECT r, const wchar_t *label, HFONT font, COLORREF color,
              UINT flags = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS) const;
    void button(RECT r, const wchar_t *label, HFONT font, Glyph glyph, ButtonState state) const;
    // Paint-only primitives for future controls. Native HWND handles interaction and accessibility.
    void toggle(RECT r, bool on, bool enabled = true) const;
    void slider(RECT r, int value, int low, int high, bool enabled = true) const;
    void progress(RECT r, int value, int low, int high) const;
    void progress(RECT r, const ProgressModel &model, unsigned phase = 0, HFONT font = nullptr,
                  bool enabled = true) const;
};
}
