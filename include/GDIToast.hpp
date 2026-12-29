#pragma once
#include <windows.h>
#include "GDITheme.hpp"
#include "GDIOsdModel.hpp"

namespace gdi_engine {
// Optional temporary OSD. UI-thread only; callback must not throw or destroy the OSD.
// No resident worker. The expiry timer exists only while the OSD is visible.
class TextToast final {
public:
    using IconPainter = void (*)(HDC, RECT, unsigned, int);

private:
    HWND hwnd_{};
    ULONGLONG deadline_{};
    int region_width_{}, region_height_{}, region_radius_{};
    IconPainter painter_{};
    int state_{};
    wchar_t battery_subtitle_[64]{};
    bool battery_source_active_ = false;
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    bool show_impl(HWND, const wchar_t *, unsigned, IconPainter, int) noexcept;

public:
    TextToast() = default;

    ~TextToast() {
        close();
    }

    TextToast(const TextToast &) = delete;
    TextToast &operator=(const TextToast &) = delete;
    // Null reference selects the primary monitor. Otherwise use the reference monitor.
    bool show(HWND reference, const wchar_t *message, unsigned duration_ms = 1000) noexcept;
    bool show_icon(HWND reference, const wchar_t *label, IconPainter painter, int state,
                   unsigned duration_ms = 1000) noexcept;
    // Caller supplies actual hardware state; no queries, polling or worker.
    bool show_osd(HWND reference, OsdState state, int percent = 0, unsigned duration_ms = 1500) noexcept;
    bool show_scroll_lock(HWND reference, bool enabled, unsigned duration_ms = 1500) noexcept;
    bool show_battery(HWND reference, int percent, bool charging, unsigned duration_ms = 1500) noexcept;
    // Source text is supplied by the host; the engine owns only presentation.
    bool show_battery_source(HWND reference, int percent, bool charging, const wchar_t *source,
                             unsigned duration_ms = 1500) noexcept;
    bool show_als(HWND reference, bool enabled, unsigned duration_ms = 1500) noexcept;
    void close() noexcept;

    bool visible() const noexcept {
        return hwnd_ && IsWindowVisible(hwnd_);
    }
};
enum class NoticePosition { BottomRight, TopRight, OwnerCenter, Anchored };

struct FloatingNoticeConfig {
    const wchar_t *title = L"Información";
    const wchar_t *message = L"";
    NoticeKind kind = NoticeKind::Info;
    NoticePosition position = NoticePosition::BottomRight;
    unsigned duration_ms = 4000; // zero = persistent
    int width = 340, height = 124, slot = 0,
        progress = -1; // caller assigns stacking slot, progress -1 hides bar
    const wchar_t *action = nullptr;
    void (*on_action)(void *) noexcept = nullptr;
    void *context = nullptr;
    HWND anchor = nullptr; // Anchored: borrowed same-thread button
    HICON icon = nullptr;  // optional borrowed application logo
    // Opt-in: measure the copied content with its actual fonts at show time.
    bool auto_width = false, auto_height = false;
};

// One transient window per instance. Copies strings; callback/context borrowed.
// No timer for persistent notices; caller can update progress explicitly.
class FloatingNotice final {
    HWND hwnd_{}, owner_{}, close_{}, action_{};
    FloatingNoticeConfig config_{};
    wchar_t title_[128]{}, message_[1024]{}, action_text_[64]{};
    GdiOwner<HFONT> font_, title_font_;
    unsigned dpi_ = 96;
    int arrow_x_ = 0;
    bool above_ = false, closing_ = false;
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    void layout() noexcept;
    void paint(HDC) noexcept;
    RECT progress_bounds() const noexcept;

public:
    FloatingNotice() = default;

    ~FloatingNotice() {
        close();
    }

    FloatingNotice(const FloatingNotice &) = delete;
    FloatingNotice &operator=(const FloatingNotice &) = delete;
    bool show(HWND owner, const FloatingNoticeConfig &) noexcept;

    HWND hwnd() const noexcept {
        return hwnd_;
    }

    void close() noexcept;

    bool visible() const noexcept {
        return hwnd_ && IsWindowVisible(hwnd_);
    }

    void set_progress(int percent) noexcept;
};
}
