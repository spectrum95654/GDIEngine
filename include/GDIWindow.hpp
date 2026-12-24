#pragma once
#include "GDIUI.hpp"
#include "GDIWindowLayout.hpp"
#include <commctrl.h>

namespace gdi_engine {
enum class HeaderCommand { Action, Minimize, MaximizeRestore, Close };
// Caller-supplied geometry uses existing selective catalogues; callback/context and
// strings are borrowed and must remain valid until the header is destroyed.
using HeaderIconPainter = void (*)(HDC, RECT, COLORREF ink, COLORREF paper, void *context);

struct HeaderButton {
    unsigned id = 0; // Action: unique nonzero WM_COMMAND ID <= 65535; system commands ignore it.
    const wchar_t *label = nullptr; // accessible name and tooltip
    HeaderCommand command = HeaderCommand::Action;
    HeaderIconPainter paint_icon = nullptr;
    void *context = nullptr;
    bool show_text = false;
    int logical_width = header_button_width;
    bool enabled = true;
};

struct HeaderConfig {
    const wchar_t *title = L"";
    const wchar_t *credits = L"";
    HICON icon = nullptr; // borrowed; falls back to no icon
    bool dark = false;
    const HeaderButton *buttons = nullptr;
    std::size_t count = 0;
    int logical_height = header_height;
    bool tooltips = false; // Explicit opt-in; labels remain accessible.
};

// One instance per visible top-level window, UI thread only. The owning instance
// must outlive its HWND. Native child BUTTONs retain focus, Tab, Space and BN_CLICKED.
class WindowHeader final {
    HWND hwnd_{}, parent_{}, hot_{};
    std::array<HWND, header_max_buttons> children_{};
    std::array<HeaderButton, header_max_buttons> buttons_{};
    std::size_t count_ = 0;
    const wchar_t *title_ = L"";
    const wchar_t *credits_ = L"";
    HICON icon_{};
    bool dark_ = false, tooltips_ = false;
    unsigned dpi_ = 96;
    int logical_height_ = header_height;
    HeaderLayout layout_{};
    std::array<wchar_t, 64> right_text_{};
    int right_text_logical_width_ = 0;
    std::array<wchar_t, 128> status_text_{};
    NoticeKind status_kind_ = NoticeKind::Info;
    GdiOwner<HFONT> title_font_, credits_font_;
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK button_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    void fonts(unsigned dpi) noexcept;
    void relayout() noexcept;
    void paint_button(const DRAWITEMSTRUCT &) noexcept;
    void activate(std::size_t index) noexcept;
    void hover(HWND child) noexcept;

public:
    WindowHeader() = default;

    ~WindowHeader() {
        destroy();
    }

    WindowHeader(const WindowHeader &) = delete;
    WindowHeader &operator=(const WindowHeader &) = delete;
    bool create(HWND parent, const HeaderConfig &config) noexcept;
    void destroy() noexcept;

    HWND hwnd() const noexcept {
        return hwnd_;
    }

    HWND button(std::size_t index) const noexcept {
        return index < count_ ? children_[index] : nullptr;
    }

    void place(int client_width, unsigned dpi) noexcept;
    // Local header paint only; use set_window_theme(parent, dark) to update the owner tree.
    void set_dark(bool dark) noexcept;
    void set_enabled(std::size_t index, bool enabled) noexcept;
    void invalidate_button(std::size_t index) noexcept;
    // Optional non-interactive notice. The text is copied; nullptr/empty removes it.
    // Updates only the header, without timers, child HWNDs or changing the caption buttons.
    void set_status(NoticeKind kind, const wchar_t *text) noexcept;
    // Optional independent right-aligned text, copied and painted without a child HWND.
    void set_right_text(const wchar_t *text, int logical_width = 0) noexcept;

    int height() const noexcept {
        return scale(logical_height_, dpi_);
    }

    int content_top() const noexcept {
        return header_content_top(dpi_, logical_height_);
    }
};

// Optional top-level frame integration. Use WS_OVERLAPPEDWINDOW or selected
// standard system styles; call first from WndProc, after state creation.
// No Snap Layout popup emulation; system menu/Alt+F4 remain Win32 functions.
bool window_frame_message(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, LRESULT &result) noexcept;
void apply_window_frame(HWND hwnd, bool dark) noexcept;
// Register an independent top-level GUI on its UI thread (idempotent).
// The final registered window releases the thread's retained paint surfaces.
// Header/frame users are registered automatically; other hosts may opt in.
// Caller-owned IconWorkspace / ScientificGeometry caches remain caller-owned.
bool track_gui_lifetime(HWND root) noexcept;
unsigned tracked_gui_count() noexcept;
}
