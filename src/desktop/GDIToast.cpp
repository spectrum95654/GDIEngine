// Generalized from EliteHotkeys v0.2.40 Osd.cpp, by Abel Elias Ledo Amachi.
#include "GDIToast.hpp"
#include "detail/GDIPopupFrame.hpp"
#include "GDIResources.hpp"
#include "GDIOsdPosition.hpp"
#include "GDIOsd.hpp"
#include <algorithm>
#include <cwchar>
#include "detail/GDINoticeIcon.hpp"
#include "detail/GDITechnicalGeometry.hpp"
#include "GDISmoothControls.hpp"
#include "GDIDropdownModel.hpp"

namespace gdi_engine {
namespace {
constexpr wchar_t name[] = L"GDIEngine.TextToast.v1";
constexpr UINT_PTR expiry = 1;
}

LRESULT CALLBACK TextToast::proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_NCCREATE) {
        auto self = static_cast<TextToast *>(reinterpret_cast<CREATESTRUCTW *>(lp)->lpCreateParams);
        SetWindowLongPtrW(w, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = w;
    }
    auto self = reinterpret_cast<TextToast *>(GetWindowLongPtrW(w, GWLP_USERDATA));
    switch (m) {
    case WM_TIMER:
        if (self && wp == expiry) {
            const auto now = GetTickCount64();
            if (now >= self->deadline_)
                self->close();
            else if (!SetTimer(w, expiry, static_cast<UINT>(self->deadline_ - now), nullptr))
                self->close();
            return 0;
        }
        break;
    case WM_NCHITTEST:
        return HTTRANSPARENT;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope paint(w);
        if (!paint.dc())
            return 0;
        RECT r{};
        GetClientRect(w, &r);
        paint_frame(w, paint.dc(), [&](HDC dc) {
            if (self && self->battery_source_active_) {
                const auto state = static_cast<OsdState>(self->state_ & 31);
                const int percent = (self->state_ >> 5) & 127;
                paint_osd(dc, r, window_dpi(w), state, percent, (self->state_ & 0x1000) != 0,
                          self->battery_subtitle_);
                return;
            }
            if (self && self->painter_) {
                self->painter_(dc, r, window_dpi(w), self->state_);
                return;
            }
            auto dpi = window_dpi(w);
            auto t = effective_window_theme(self && self->state_ != 0);
            paint_rounded_frame(dc, r, scale(osd_radius, dpi), t.background, t.surface, t.border);
            GdiOwner<HFONT> font(create_font(dpi, osd_state_size));
            wchar_t text[256]{};
            GetWindowTextW(w, text, 256);
            InflateRect(&r, -scale(10, dpi), -scale(4, dpi));
            DrawContext(dc, dpi, t)
                .text(r, text, font.get(), t.text,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        });
        return 0;
    }
    case WM_NCDESTROY:
        KillTimer(w, expiry);
        if (self && self->hwnd_ == w) {
            self->hwnd_ = nullptr;
            self->region_width_ = self->region_height_ = self->region_radius_ = 0;
            self->battery_source_active_ = false;
            self->battery_subtitle_[0] = L'\0';
        }
        SetWindowLongPtrW(w, GWLP_USERDATA, 0);
        break;
    }
    return DefWindowProcW(w, m, wp, lp);
}

bool TextToast::show(HWND reference, const wchar_t *msg, unsigned duration) noexcept {
    const bool was_battery = battery_source_active_;
    battery_source_active_ = false;
    const bool shown = show_impl(reference, msg, duration, nullptr,
                                 inherited_dark(reference).value_or(false) ? 1 : 0);
    if (shown && was_battery)
        InvalidateRect(hwnd_, nullptr, FALSE);
    return shown;
}

bool TextToast::show_icon(HWND reference, const wchar_t *label, IconPainter painter, int state,
                          unsigned duration) noexcept {
    const bool was_battery = battery_source_active_;
    battery_source_active_ = false;
    const bool shown = painter && show_impl(reference, label, duration, painter, state);
    if (shown && was_battery)
        InvalidateRect(hwnd_, nullptr, FALSE);
    return shown;
}

bool TextToast::show_impl(HWND reference, const wchar_t *msg, unsigned duration, IconPainter painter,
                          int state) noexcept {
    if (!msg || !*msg || duration == 0 || duration > 60000)
        return false;
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    auto monitor = reference ? MonitorFromWindow(reference, MONITOR_DEFAULTTOPRIMARY)
                             : MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    if (!GetMonitorInfoW(monitor, &mi))
        return false;
    const auto dpi = reference ? GetDpiForWindow(reference) : GetDpiForSystem();
    const auto px = [&](int n) { return MulDiv(n, dpi ? dpi : 96, 96); };
    const bool graphical = painter || battery_source_active_;
    const auto bounds = osd_bounds(
        mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
        mi.rcMonitor.bottom - mi.rcMonitor.top, px(graphical ? osd_width : 240), px(graphical ? osd_height : 48));
    const auto x = bounds.x, y = bounds.y, width = bounds.width, height = bounds.height;
    if (width <= 0 || height <= 0)
        return false;
    const bool visual_change = painter_ != painter || state_ != state;
    painter_ = painter;
    state_ = state;
    wchar_t text[256]{};
    lstrcpynW(text, msg, 256);
    if (!hwnd_) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = name;
        if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return false;
        auto w = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_LAYERED, name,
            text, WS_POPUP, x, y, width, height, nullptr, nullptr, wc.hInstance, this);
        if (!w)
            return false;
        if (!SetLayeredWindowAttributes(w, 0, 245, LWA_ALPHA)) {
            close();
            return false;
        }
    } else {
        wchar_t current[256]{};
        GetWindowTextW(hwnd_, current, 256);
        if (std::wcscmp(current, text) != 0) {
            SetWindowTextW(hwnd_, text);
            InvalidateRect(hwnd_, nullptr, FALSE);
        } else if (visual_change)
            InvalidateRect(hwnd_, nullptr, FALSE);
    }
    RECT before{};
    if (GetWindowRect(hwnd_, &before) &&
        (before.left != x || before.top != y || before.right - before.left != width ||
         before.bottom - before.top != height))
        SetWindowPos(hwnd_, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
    // Update region only when dimensions differ or a new window has no region.
    const int radius = px(2 * osd_radius);
    if (region_width_ != width || region_height_ != height || region_radius_ != radius) {
        auto region = CreateRoundRectRgn(0, 0, width + 1, height + 1, radius, radius);
        if (region) {
            if (SetWindowRgn(hwnd_, region, FALSE)) {
                region_width_ = width;
                region_height_ = height;
                region_radius_ = radius;
            } else
                DeleteObject(region);
        }
    }
    deadline_ = GetTickCount64() + duration;
    if (!SetTimer(hwnd_, expiry, duration, nullptr)) {
        close();
        return false;
    }
    if (!IsWindowVisible(hwnd_))
        ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    return true;
}

namespace {
void common_osd(HDC dc, RECT r, unsigned dpi, int data) {
    const auto state = static_cast<OsdState>(data & 31);
    const int percent = (data >> 5) & 127;
    paint_osd(dc, r, dpi, state, percent, (data & 0x1000) != 0);
}
}

bool TextToast::show_osd(HWND reference, OsdState state, int percent, unsigned duration) noexcept {
    if (!valid_osd_value(state, percent))
        return false;
    const int data = static_cast<int>(state) | ((battery_osd_state(state) ? percent : 0) << 5) |
                     (inherited_dark(reference).value_or(false) ? 0x1000 : 0);
    return show_icon(reference, osd_presentation(state).name, common_osd, data, duration);
}

bool TextToast::show_battery(HWND reference, int percent, bool charging, unsigned duration) noexcept {
    return show_osd(reference, charging ? OsdState::BatteryCharging : OsdState::Battery, percent, duration);
}

bool TextToast::show_battery_source(HWND reference, int percent, bool charging, const wchar_t *source,
                                    unsigned duration) noexcept {
    const auto state = charging ? OsdState::BatteryCharging : OsdState::Battery;
    if (!source || !*source || !valid_osd_value(state, percent) || duration == 0 || duration > 60000)
        return false;
    lstrcpynW(battery_subtitle_, source,
              static_cast<int>(sizeof(battery_subtitle_) / sizeof(battery_subtitle_[0])));
    battery_source_active_ = true;
    const int data = static_cast<int>(state) | (percent << 5) |
                     (inherited_dark(reference).value_or(false) ? 0x1000 : 0);
    const bool shown = show_impl(reference, L"Batería", duration, nullptr, data);
    if (shown)
        InvalidateRect(hwnd_, nullptr, FALSE);
    else {
        battery_source_active_ = false;
        battery_subtitle_[0] = L'\0';
    }
    return shown;
}

bool TextToast::show_als(HWND reference, bool enabled, unsigned duration) noexcept {
    return show_osd(reference, enabled ? OsdState::AlsOn : OsdState::AlsOff, 0, duration);
}

bool TextToast::show_scroll_lock(HWND reference, bool enabled, unsigned duration) noexcept {
    return show_osd(reference, enabled ? OsdState::ScrollOn : OsdState::ScrollOff, 0, duration);
}

void TextToast::close() noexcept {
    if (hwnd_)
        DestroyWindow(hwnd_);
}

namespace {
constexpr wchar_t notice_name[] = L"GDIEngine.FloatingNotice";

// Match the fonts, flags and insets used by paint(). No persistent DC or timer.
bool measure_notice(HWND owner, HFONT titleFont, HFONT bodyFont, const wchar_t *title, const wchar_t *message,
                    const FloatingNoticeConfig &cfg, unsigned dpi, int availableWidth, int availableHeight,
                    int &width, int &height) noexcept {
    auto dc = GetDC(owner);
    if (!dc)
        return false;
    const int saved = SaveDC(dc);
    if (!saved) {
        ReleaseDC(owner, dc);
        return false;
    }
    auto p = [&](int n) { return scale(n, dpi); };
    auto measure = [&](HFONT font, const wchar_t *text, int limit, UINT flags) {
        SelectObject(dc, font);
        RECT r{0, 0, limit, 0};
        DrawTextW(dc, text, -1, &r, flags | DT_CALCRECT | DT_NOPREFIX);
        return r;
    };
    if (cfg.auto_width) {
        const auto t = measure(titleFont, title, 0, DT_SINGLELINE);
        // A wide rectangle finds the longest explicit line, then the monitor cap
        // determines wrapping during the second measurement pass.
        const auto m = measure(bodyFont, message, 32767, DT_WORDBREAK);
        const int desired =
            std::max({p(220), int(t.right) + p(44) + p(42) + p(2), int(m.right) + 2 * p(14) + p(2)});
        width = std::min({desired, p(800), availableWidth});
    }
    if (cfg.auto_height) {
        const auto m = measure(bodyFont, message, std::max(1, width - 2 * p(14)), DT_WORDBREAK);
        const int desired =
            p(40) + int(m.bottom) + (cfg.action ? p(42) : p(12)) + (cfg.progress >= 0 ? p(12) : 0) + p(2);
        height = std::min({std::max(p(cfg.action ? 132 : 88), desired), p(600), availableHeight});
    }
    RestoreDC(dc, saved);
    ReleaseDC(owner, dc);
    return width > 0 && height > 0;
}
}

void FloatingNotice::layout() noexcept {
    if (!hwnd_)
        return;
    RECT r{};
    GetClientRect(hwnd_, &r);
    auto p = [&](int n) { return scale(n, dpi_); };
    const bool anchored = config_.position == NoticePosition::Anchored;
    int tip = anchored ? p(7) : 0, top = above_ ? 0 : tip, bottom = r.bottom - (above_ ? tip : 0);
    place(close_, r.right - p(34), top + p(4), p(30), p(28));
    if (action_)
        place(action_, r.right - p(126), bottom - p(36), p(116), p(28));
    auto region = detail::popup_region(r.right, bottom - top, dpi_);
    if (region)
        OffsetRgn(region, 0, top);
    if (region && anchored) {
        POINT pts[] = {{arrow_x_ - p(6), above_ ? bottom - 1 : top},
                       {arrow_x_, above_ ? r.bottom - 1 : 0},
                       {arrow_x_ + p(6), above_ ? bottom - 1 : top}};
        GdiOwner<HRGN> arrow(CreatePolygonRgn(pts, 3, WINDING));
        if (arrow)
            CombineRgn(region, region, arrow.get(), RGN_OR);
    }
    if (region && !SetWindowRgn(hwnd_, region, FALSE))
        DeleteObject(region);
}

RECT FloatingNotice::progress_bounds() const noexcept {
    RECT r{};
    if (!hwnd_ || !GetClientRect(hwnd_, &r))
        return r;
    auto p = [&](int n) { return scale(n, dpi_); };
    const int tip = config_.position == NoticePosition::Anchored ? p(7) : 0;
    const int bottom = r.bottom - (above_ ? tip : 0) - p(action_ ? 42 : 12) - p(12);
    return {p(14), bottom + p(3), r.right - p(14), bottom + p(9)};
}

void FloatingNotice::paint(HDC dc) noexcept {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(hwnd_, &r);
    auto t = theme_for_window(owner_);
    auto p = [&](int n) { return scale(n, dpi_); };
    DrawContext c(dc, dpi_, t);
    const bool anchored = config_.position == NoticePosition::Anchored;
    int tip = anchored ? p(7) : 0, top = above_ ? 0 : tip, bottom_edge = r.bottom - (above_ ? tip : 0);
    RECT body{0, top, r.right, bottom_edge};
    c.background(r);
    detail::paint_popup_surface(dc, body, dpi_, t);
    if (anchored) {
        DcState guard(dc);
        if (guard) {
            SelectObject(dc, GetStockObject(DC_BRUSH));
            SelectObject(dc, GetStockObject(DC_PEN));
            SetDCBrushColor(dc, t.surface);
            SetDCPenColor(dc, detail::popup_edge_color(t));
            int y = above_ ? bottom_edge - 1 : top;
            POINT pts[] = {{arrow_x_ - p(6), y}, {arrow_x_, above_ ? r.bottom - 1 : 0}, {arrow_x_ + p(6), y}};
            Polygon(dc, pts, 3);
            fill(dc, {arrow_x_ - p(6) + 1, y, arrow_x_ + p(6), y + 1}, t.surface);
        }
    }
    auto ink = notice_ink(t, config_.kind);
    if (config_.icon)
        paint_native_icon(dc, {p(10), top + p(7), p(10) + p(26), top + p(7) + p(26)}, config_.icon);
    else
        detail::notice_icon(dc, {p(12), top + p(13), p(34), top + p(35)}, config_.kind, ink, t.surface);
    c.text({p(44), top + p(7), r.right - p(42), top + p(36)}, title_, title_font_.get(), t.text);
    int bottom = bottom_edge - p(action_ ? 42 : 12);
    if (config_.progress >= 0)
        bottom -= p(12);
    c.text({p(14), top + p(40), r.right - p(14), bottom}, message_, font_.get(), t.text,
           DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_END_ELLIPSIS);
    if (config_.progress >= 0) {
        auto color = t;
        color.background = t.surface;
        DrawContext bar(dc, dpi_, color);
        bar.progress(progress_bounds(), config_.progress, 0, 100);
    }
}

LRESULT CALLBACK FloatingNotice::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<FloatingNotice *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<FloatingNotice *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        s->hwnd_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope paint(h);
        const auto dirty = paint.dirty(), bar = s->progress_bounds();
        const bool only_bar = s->config_.progress >= 0 && dirty.right > dirty.left &&
                              dirty.bottom > dirty.top && dirty.left >= bar.left && dirty.top >= bar.top &&
                              dirty.right <= bar.right && dirty.bottom <= bar.bottom;
        paint_frame(h, paint.dc(), [&](HDC dc) {
            if (only_bar) {
                auto t = theme_for_window(s->owner_);
                t.background = t.surface;
                DrawContext c(dc, s->dpi_, t);
                c.progress(bar, s->config_.progress, 0, 100);
            } else
                s->paint(dc);
        });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { s->paint(dc); });
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE && !s->closing_ && s->config_.position == NoticePosition::Anchored) {
            POINT pt{};
            RECT anchor{};
            GetCursorPos(&pt);
            if (!GetWindowRect(s->config_.anchor, &anchor) || !PtInRect(&anchor, pt) ||
                !(GetKeyState(VK_LBUTTON) & 0x8000))
                s->close();
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (w == VK_ESCAPE && s->config_.position == NoticePosition::Anchored) {
            auto a = s->config_.anchor;
            s->close();
            if (IsWindow(a))
                SetFocus(a);
            return 0;
        }
        break;
    case WM_TIMER:
        if (w == 1)
            s->close();
        return 0;
    case WM_CLOSE:
        s->close();
        return 0;
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED) {
            if (LOWORD(w) == 1)
                s->close();
            else if (LOWORD(w) == 2) {
                auto action = s->config_.on_action;
                auto context = s->config_.context;
                s->close();
                if (action)
                    action(context);
            }
            return 0;
        }
        break;
    case WM_DRAWITEM:
        if (l) {
            auto item = *reinterpret_cast<DRAWITEMSTRUCT *>(l);
            paint_region(item.hDC, item.rcItem, [&](HDC dc) {
                item.hDC = dc;
                auto t = theme_for_window(s->owner_);
                auto r = item.rcItem;
                auto d = s->dpi_;
                bool down = (item.itemState & ODS_SELECTED) != 0, focus = keyboard_focus_visible(item);
                auto colors = control_colors(t, {(item.itemState & ODS_DISABLED) != 0,
                                                 (item.itemState & ODS_HOTLIGHT) != 0, down, focus, false});
                fill(item.hDC, r, t.surface);
                paint_focus_frame(item.hDC, r, d, scale(8, d), t, colors.paper, colors.border, focus);
                DrawContext c(item.hDC, d, t);
                if (item.CtlID == 1) {
                    detail::cached_geometry(item.hDC, (r.left + r.right) / 2, (r.top + r.bottom) / 2,
                                            scale(16, d), {detail::IconFamily::UiDetail, 8}, colors.ink,
                                            colors.paper, [](GlyphCanvas &glyph) {
                                                glyph.line(7, 7, 17, 17);
                                                glyph.line(7, 17, 17, 7);
                                            });
                } else
                    c.text(r, s->action_text_, s->font_.get(), colors.ink,
                           DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            });
            return TRUE;
        }
        break;
    case WM_NCDESTROY:
        KillTimer(h, 1);
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        s->hwnd_ = s->close_ = s->action_ = nullptr;
        s->font_.reset();
        s->title_font_.reset();
        s->owner_ = nullptr;
        break;
    default:
        if (m == gdi_engine_theme_changed() && m) {
            InvalidateRect(h, nullptr, FALSE);
            if (s->close_)
                InvalidateRect(s->close_, nullptr, FALSE);
            if (s->action_)
                InvalidateRect(s->action_, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

bool FloatingNotice::show(HWND owner, const FloatingNoticeConfig &cfg) noexcept {
    if (!owner || !IsWindow(owner) || GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId() ||
        !cfg.title || !cfg.message || (!cfg.auto_width && (cfg.width < 180 || cfg.width > 800)) ||
        (!cfg.auto_height && (cfg.height < (cfg.action ? 132 : 88) || cfg.height > 600)) || cfg.slot < 0 ||
        cfg.slot > 32 || cfg.duration_ms > 3600000 || (cfg.action && !cfg.on_action))
        return false;
    if (cfg.position == NoticePosition::Anchored &&
        (!IsWindow(cfg.anchor) || GetWindowThreadProcessId(cfg.anchor, nullptr) != GetCurrentThreadId() ||
         GetAncestor(cfg.anchor, GA_ROOT) != GetAncestor(owner, GA_ROOT)))
        return false;
    close();
    above_ = false;
    arrow_x_ = 0;
    owner_ = GetAncestor(owner, GA_ROOT);
    if (!owner_)
        owner_ = owner;
    config_ = cfg;
    lstrcpynW(title_, cfg.title, 128);
    lstrcpynW(message_, cfg.message, 1024);
    lstrcpynW(action_text_, cfg.action ? cfg.action : L"", 64);
    dpi_ = GetDpiForWindow(owner_);
    if (!dpi_)
        dpi_ = 96;
    font_.reset(create_font(dpi_));
    title_font_.reset(create_font(dpi_, font_title));
    if (!font_ || !title_font_) {
        close();
        return false;
    }
    auto p = [&](int n) { return scale(n, dpi_); };
    MONITORINFO mi{sizeof(mi)};
    if (!GetMonitorInfoW(MonitorFromWindow(owner_, MONITOR_DEFAULTTONEAREST), &mi)) {
        close();
        return false;
    }
    auto work = mi.rcWork;
    const int availableWidth = work.right - work.left, availableHeight = work.bottom - work.top;
    int width = std::min<int>(p(cfg.width), availableWidth),
        height = std::min<int>(p(cfg.height), availableHeight);
    if (cfg.auto_width || cfg.auto_height) {
        const int bodyHeight = availableHeight - (cfg.position == NoticePosition::Anchored ? p(7) : 0);
        if (!measure_notice(owner_, title_font_.get(), font_.get(), title_, message_, cfg, dpi_,
                            availableWidth, bodyHeight, width, height)) {
            close();
            return false;
        }
    }
    if (width <= 0 || height <= 0) {
        close();
        return false;
    }
    int x = work.right - width - p(12), y = cfg.position == NoticePosition::TopRight
                                                ? work.top + p(12) + cfg.slot * (height + p(8))
                                                : work.bottom - height - p(12) - cfg.slot * (height + p(8));
    if (cfg.position == NoticePosition::OwnerCenter) {
        RECT owner_rect{};
        GetWindowRect(owner_, &owner_rect);
        x = (owner_rect.left + owner_rect.right - width) / 2;
        y = (owner_rect.top + owner_rect.bottom - height) / 2;
    }
    if (cfg.position == NoticePosition::Anchored) {
        RECT a{};
        if (!GetWindowRect(cfg.anchor, &a)) {
            close();
            return false;
        }
        auto placed = anchored_popup(
            {int(work.left), int(work.top), int(work.right - work.left), int(work.bottom - work.top)},
            {int(a.left), int(a.top), int(a.right - a.left), int(a.bottom - a.top)}, width, height + p(7),
            p(16));
        x = placed.bounds.x;
        y = placed.bounds.y;
        width = placed.bounds.width;
        height = placed.bounds.height;
        above_ = placed.above;
        arrow_x_ = placed.arrow_x;
        if (width <= 0 || height <= 0) {
            close();
            return false;
        }
    }
    x = std::clamp<int>(x, work.left, work.right - width);
    y = std::clamp<int>(y, work.top, work.bottom - height);
    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = notice_name;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        close();
        return false;
    }
    DWORD ex = WS_EX_TOOLWINDOW |
               ((cfg.position == NoticePosition::OwnerCenter || cfg.position == NoticePosition::Anchored)
                    ? 0
                    : WS_EX_TOPMOST | WS_EX_NOACTIVATE);
    auto h = CreateWindowExW(ex, notice_name, title_, WS_POPUP | WS_CLIPCHILDREN, x, y, width, height, owner_,
                             nullptr, wc.hInstance, this);
    if (!h) {
        close();
        return false;
    }
    close_ = CreateWindowW(L"BUTTON", L"Cerrar", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 1,
                           1, h, reinterpret_cast<HMENU>(1), wc.hInstance, nullptr);
    if (cfg.action)
        action_ = CreateWindowW(L"BUTTON", action_text_, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
                                0, 1, 1, h, reinterpret_cast<HMENU>(2), wc.hInstance, nullptr);
    if (!close_ || (cfg.action && !action_)) {
        close();
        return false;
    }
    layout();
    if (cfg.duration_ms && !SetTimer(h, 1, cfg.duration_ms, nullptr)) {
        close();
        return false;
    }
    ShowWindow(h, (cfg.position == NoticePosition::OwnerCenter || cfg.position == NoticePosition::Anchored)
                      ? SW_SHOW
                      : SW_SHOWNOACTIVATE);
    if (cfg.position == NoticePosition::Anchored && IsWindow(h))
        SetFocus(h);
    return hwnd_ != nullptr;
}

void FloatingNotice::close() noexcept {
    if (closing_)
        return;
    closing_ = true;
    if (hwnd_)
        DestroyWindow(hwnd_);
    font_.reset();
    title_font_.reset();
    owner_ = nullptr;
    closing_ = false;
}

void FloatingNotice::set_progress(int value) noexcept {
    value = std::clamp(value, -1, 100);
    if (config_.progress == value)
        return;
    const bool visibility_changed = (config_.progress < 0) != (value < 0);
    config_.progress = value;
    if (hwnd_) {
        if (visibility_changed)
            InvalidateRect(hwnd_, nullptr, FALSE);
        else {
            auto r = progress_bounds();
            if (r.right > r.left && r.bottom > r.top)
                InvalidateRect(hwnd_, &r, FALSE);
        }
    }
}
}
