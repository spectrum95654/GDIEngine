#include "GDIPopup.hpp"
#include "GDIWindow.hpp"
#include "GDITheme.hpp"
#include "GDICaptionGlyph.hpp"
#include "detail/GDINoticeIcon.hpp"
#include <dwmapi.h>
#include <windowsx.h>

namespace gdi_engine {
namespace {
thread_local unsigned gui_count = 0;
constexpr UINT_PTR gui_subclass_id = 0x4744494c;

LRESULT CALLBACK gui_lifetime_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (m != WM_NCDESTROY)
        return DefSubclassProc(h, m, w, l);
    RemoveWindowSubclass(h, gui_lifetime_proc, id);
    const auto result = DefSubclassProc(h, m, w, l);
    if (gui_count && !--gui_count) {
        release_paint_surfaces();
        shared_icon_workspace().clear();
    }
    return result;
}

constexpr wchar_t header_class[] = L"GDIEngine.WindowHeader.052";

struct Palette {
    COLORREF bg, paper, border, text, muted, hover, pressed, focus;
};

Palette palette(HWND header, bool dark) noexcept {
    const auto t = window_theme(dark);
    // Respect the explicitly painted container background; the control faces stay themed.
    return {control_background(header, t.background),
            t.surface,
            t.border,
            t.text,
            t.muted,
            dark ? RGB(48, 48, 48) : RGB(235, 235, 235),
            dark ? RGB(57, 57, 57) : RGB(222, 222, 222),
            t.accent};
}

RECT rect(Box b) noexcept {
    return {b.x, b.y, b.x + b.width, b.y + b.height};
}

int frame_hit_code(HWND h, POINT p) noexcept {
    if (!(GetWindowLongPtrW(h, GWL_STYLE) & WS_THICKFRAME) || IsZoomed(h))
        return HTCLIENT;
    RECT r{};
    if (!GetWindowRect(h, &r))
        return HTCLIENT;
    switch (frame_hit(p.x - r.left, p.y - r.top, r.right - r.left, r.bottom - r.top,
                      std::max(1, scale(5, window_dpi(h))))) {
    case FrameHit::Left:
        return HTLEFT;
    case FrameHit::Right:
        return HTRIGHT;
    case FrameHit::Top:
        return HTTOP;
    case FrameHit::Bottom:
        return HTBOTTOM;
    case FrameHit::TopLeft:
        return HTTOPLEFT;
    case FrameHit::TopRight:
        return HTTOPRIGHT;
    case FrameHit::BottomLeft:
        return HTBOTTOMLEFT;
    case FrameHit::BottomRight:
        return HTBOTTOMRIGHT;
    default:
        return HTCLIENT;
    }
}
}

void WindowHeader::fonts(unsigned dpi) noexcept {
    dpi = std::clamp(dpi ? dpi : 96u, 48u, 768u);
    if (dpi == dpi_ && title_font_ && credits_font_)
        return;
    dpi_ = dpi;
    title_font_.reset(create_font(dpi_));
    credits_font_.reset(create_font(dpi_, font_credit));
}

bool WindowHeader::create(HWND parent, const HeaderConfig &c) noexcept {
    if (hwnd_ || !parent || c.count > header_max_buttons || (c.count && !c.buttons))
        return false;
    for (std::size_t i = 0; i < c.count; ++i) {
        const auto &b = c.buttons[i];
        if (!b.label || !*b.label)
            return false;
        if (b.command == HeaderCommand::Action) {
            if (!b.id || b.id > 65535 || (!b.paint_icon && !b.show_text))
                return false;
            for (std::size_t j = 0; j < i; ++j)
                if (c.buttons[j].command == HeaderCommand::Action && c.buttons[j].id == b.id)
                    return false;
        }
        // Close is the rightmost action, so it is the last to be hidden on narrow windows.
        if (b.command == HeaderCommand::Close && i + 1 != c.count)
            return false;
    }
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.style = CS_DBLCLKS;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = header_class;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;
    INITCOMMONCONTROLSEX ic{sizeof(ic), ICC_WIN95_CLASSES};
    if (!InitCommonControlsEx(&ic))
        return false;
    if (GetAncestor(parent, GA_ROOTOWNER) == parent && !inherited_dark(parent) &&
        !set_window_theme(parent, c.dark))
        return false;
    logical_height_ = std::clamp(c.logical_height, header_height, 96);
    tooltips_ = c.tooltips;
    parent_ = parent;
    title_ = c.title ? c.title : L"";
    credits_ = c.credits ? c.credits : L"";
    icon_ = c.icon;
    dark_ = inherited_dark(parent).value_or(c.dark);
    count_ = c.count;
    for (std::size_t i = 0; i < count_; ++i)
        buttons_[i] = c.buttons[i];
    fonts(window_dpi(parent));
    RECT rc{};
    GetClientRect(parent, &rc);
    auto h = CreateWindowExW(WS_EX_CONTROLPARENT, header_class, L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0,
                             rc.right, height(), parent, nullptr, wc.hInstance, this);
    if (!h) {
        destroy();
        return false;
    }
    for (std::size_t i = 0; i < count_; ++i) {
        const auto &b = buttons_[i];
        auto child =
            CreateWindowExW(0, L"BUTTON", b.label, WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 1, 1, h,
                            reinterpret_cast<HMENU>(static_cast<INT_PTR>(i + 1)), wc.hInstance, nullptr);
        if (!child) {
            destroy();
            return false;
        }
        children_[i] = child;
        if (!SetWindowSubclass(child, button_proc, 1, reinterpret_cast<DWORD_PTR>(this))) {
            destroy();
            return false;
        }
        if (tooltips_ && !set_gdi_engine_tooltip_theme(child, b.label, dark_)) {
            destroy();
            return false;
        }
        EnableWindow(child, b.enabled);
    }
    relayout();
    ShowWindow(h, SW_SHOWNA);
    if (GetAncestor(parent, GA_ROOT) == parent)
        track_gui_lifetime(parent);
    return true;
}

void WindowHeader::destroy() noexcept {
    if (hwnd_)
        DestroyWindow(hwnd_);
    hwnd_ = nullptr;
    parent_ = nullptr;
    hot_ = nullptr;
    count_ = 0;
    children_.fill(nullptr);
    title_font_.reset();
    credits_font_.reset();
    status_text_.fill(0);
    right_text_.fill(0);
    right_text_logical_width_ = 0;
}

void WindowHeader::place(int width, unsigned dpi) noexcept {
    if (!hwnd_)
        return;
    const unsigned previous = dpi_;
    fonts(dpi);
    RECT rc{};
    GetClientRect(hwnd_, &rc);
    const int w = std::max(0, width);
    if (rc.right != w || rc.bottom != height())
        SetWindowPos(hwnd_, nullptr, 0, 0, w, height(), SWP_NOZORDER | SWP_NOACTIVATE);
    else if (previous != dpi_)
        relayout();
}

void WindowHeader::relayout() noexcept {
    if (!hwnd_)
        return;
    RECT rc{};
    GetClientRect(hwnd_, &rc);
    std::array<int, header_max_buttons> widths{};
    for (std::size_t i = 0; i < count_; ++i)
        widths[i] = buttons_[i].logical_width;
    int status_width = 0;
    if (status_text_[0]) {
        SIZE extent{};
        if (auto dc = GetDC(hwnd_)) {
            {
                DcState guard(dc);
                if (guard) {
                    if (title_font_)
                        SelectObject(dc, title_font_.get());
                    GetTextExtentPoint32W(dc, status_text_.data(), lstrlenW(status_text_.data()), &extent);
                }
            }
            ReleaseDC(hwnd_, dc);
        }
        status_width = std::clamp(int(extent.cx) + scale(24, dpi_), scale(66, dpi_), scale(240, dpi_));
    }
    int right_width = 0;
    if (right_text_[0]) {
        SIZE extent{};
        if (auto dc = GetDC(hwnd_)) {
            {
                DcState guard(dc);
                if (guard) {
                    if (title_font_)
                        SelectObject(dc, title_font_.get());
                    GetTextExtentPoint32W(dc, right_text_.data(), lstrlenW(right_text_.data()), &extent);
                }
            }
            ReleaseDC(hwnd_, dc);
        }
        right_width = std::clamp(int(extent.cx) + scale(8, dpi_), scale(40, dpi_), scale(160, dpi_));
        if (right_text_logical_width_)
            right_width = scale(right_text_logical_width_, dpi_);
    }
    layout_ = header_layout(rc.right, dpi_, widths.data(), count_, icon_ != nullptr, logical_height_,
                            status_width, right_width);
    ChildLayoutBatch batch(hwnd_);
    for (std::size_t i = 0; i < count_; ++i) {
        if (!children_[i])
            continue;
        auto b = layout_.buttons[i];
        if (!b.width) {
            if (hot_ == children_[i])
                hover(nullptr);
            if (GetFocus() == children_[i])
                SetFocus(parent_);
            batch.hide(children_[i]);
            continue;
        }
        batch.set(children_[i], b.x, b.y, b.width, b.height);
    }
    batch.commit();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void WindowHeader::set_dark(bool dark) noexcept {
    if (dark_ == dark)
        return;
    dark_ = dark;
    if (hwnd_) {
        InvalidateRect(hwnd_, nullptr, FALSE);
        for (std::size_t i = 0; i < count_; ++i) {
            if (tooltips_ && children_[i])
                set_gdi_engine_tooltip_theme(children_[i], buttons_[i].label, dark_);
            invalidate_button(i);
        }
    }
}

void WindowHeader::set_enabled(std::size_t i, bool enabled) noexcept {
    if (i < count_) {
        buttons_[i].enabled = enabled;
        if (children_[i])
            EnableWindow(children_[i], enabled);
        invalidate_button(i);
    }
}

void WindowHeader::invalidate_button(std::size_t i) noexcept {
    if (auto h = button(i))
        InvalidateRect(h, nullptr, FALSE);
}

void WindowHeader::set_status(NoticeKind kind, const wchar_t *text) noexcept {
    if (!hwnd_)
        return;
    std::array<wchar_t, 128> next{};
    if (text)
        for (std::size_t i = 0; i + 1 < next.size() && text[i]; ++i)
            next[i] = text[i];
    if (next == status_text_ && kind == status_kind_)
        return;
    status_text_ = next;
    status_kind_ = kind;
    relayout();
}

void WindowHeader::set_right_text(const wchar_t *text, int logical_width) noexcept {
    if (!hwnd_)
        return;
    std::array<wchar_t, 64> next{};
    if (text)
        for (std::size_t i = 0; i + 1 < next.size() && text[i]; ++i)
            next[i] = text[i];
    logical_width = logical_width ? std::clamp(logical_width, 28, 160) : 0;
    if (next == right_text_ && logical_width == right_text_logical_width_)
        return;
    const bool fixed =
        logical_width && logical_width == right_text_logical_width_ && right_text_[0] && next[0];
    right_text_ = next;
    right_text_logical_width_ = logical_width;
    if (fixed) {
        auto r = rect(layout_.right_text);
        if (layout_.right_text.width)
            InvalidateRect(hwnd_, &r, FALSE);
    } else
        relayout();
}

void WindowHeader::hover(HWND child) noexcept {
    if (hot_ == child)
        return;
    const auto prev = hot_;
    hot_ = child;
    invalidate_transition(prev, hot_);
}

LRESULT CALLBACK WindowHeader::button_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    auto *s = reinterpret_cast<WindowHeader *>(data);
    if (m == WM_MOUSEMOVE && s->hot_ != h && IsWindowEnabled(h)) {
        TRACKMOUSEEVENT t{sizeof(t), TME_LEAVE, h, HOVER_DEFAULT};
        if (TrackMouseEvent(&t))
            s->hover(h);
    } else if (m == WM_MOUSELEAVE || (m == WM_ENABLE && !w)) {
        if (s->hot_ == h)
            s->hover(nullptr);
    } else if (m == WM_NCDESTROY) {
        if (s->hot_ == h)
            s->hover(nullptr);
        RemoveWindowSubclass(h, button_proc, id);
    }
    return DefSubclassProc(h, m, w, l);
}

void WindowHeader::paint_button(const DRAWITEMSTRUCT &d) noexcept {
    if (d.CtlID == 0 || d.CtlID > count_)
        return;
    const auto &b = buttons_[d.CtlID - 1];
    auto p = palette(hwnd_, dark_);
    const bool disabled = (d.itemState & ODS_DISABLED) != 0, down = (d.itemState & ODS_SELECTED) != 0,
               hot = d.hwndItem == hot_;
    auto shared = control_colors(effective_window_theme(dark_),
                                 {disabled, hot, down, keyboard_focus_visible(d), false});
    auto ink = shared.ink, paper = shared.paper, border = shared.border;
    if (b.command == HeaderCommand::Close && !disabled && (hot || down)) {
        ink = border = RGB(209, 52, 56);
        paper = down ? RGB(249, 201, 205) : RGB(253, 232, 234);
    }
    const auto r = d.rcItem;
    const bool has_icon = b.paint_icon || b.command != HeaderCommand::Action;

    struct IconContext {
        const HeaderButton *button;
        HWND parent;
    };

    IconContext context{&b, parent_};
    auto paint_icon = +[](HDC dc, RECT a, COLORREF fg, COLORREF bg, const void *ptr) noexcept {
        const auto &c = *static_cast<const IconContext *>(ptr);
        const auto &button = *c.button;
        if (button.paint_icon) {
            try {
                button.paint_icon(dc, a, fg, bg, button.context);
            } catch (...) {}
            return;
        }
        int n = a.right - a.left;
        const bool restore = button.command == HeaderCommand::MaximizeRestore && IsZoomed(c.parent);
        detail::cached_geometry(dc, a.left + n / 2, a.top + n / 2, n,
                                {detail::IconFamily::Caption,
                                 static_cast<unsigned>(button.command) * 2u + unsigned(restore), 20, 2},
                                fg, bg, [&](GlyphCanvas &g) {
                                    switch (button.command) {
                                    case HeaderCommand::Close:
                                        caption_close_glyph(g, 2, 20);
                                        break;
                                    case HeaderCommand::Minimize:
                                        g.line(3, 10, 17, 10);
                                        break;
                                    case HeaderCommand::MaximizeRestore:
                                        if (restore) {
                                            g.path({{7, 5}, {7, 2}, {18, 2}, {18, 13}, {15, 13}});
                                            g.path({{3, 6}, {15, 6}, {15, 18}, {3, 18}, {3, 6}});
                                        } else
                                            g.path({{3, 3}, {17, 3}, {17, 17}, {3, 17}, {3, 3}});
                                        break;
                                    default:
                                        break;
                                    }
                                });
    };
    ActionLayout layout;
    layout.icon_size = header_action_icon_size;
    layout.padding = b.show_text ? 4 : 1;
    layout.vertical_padding = 1;
    layout.gap = header_gap;
    layout.radius = header_button_radius;
    auto t = effective_window_theme(dark_);
    ControlColors colors{paper, border, ink};
    if (t.selected_text != CLR_INVALID)
        colors = control_colors(t, {disabled, hot, down, false, false});
    else
        t.background = p.bg;
    paint_button_surface(d.hDC, r, dpi_, t, title_font_.get(), b.show_text ? b.label : nullptr, layout,
                         colors, colors.ink, keyboard_focus_visible(d), has_icon ? paint_icon : nullptr,
                         &context);
}

void WindowHeader::activate(std::size_t i) noexcept {
    if (i >= count_ || !buttons_[i].enabled)
        return;
    const auto b = buttons_[i];
    auto parent = parent_;
    switch (b.command) {
    case HeaderCommand::Close:
        PostMessageW(parent, WM_SYSCOMMAND, SC_CLOSE, 0);
        break;
    case HeaderCommand::Minimize:
        PostMessageW(parent, WM_SYSCOMMAND, SC_MINIMIZE, 0);
        break;
    case HeaderCommand::MaximizeRestore:
        PostMessageW(parent, WM_SYSCOMMAND, IsZoomed(parent) ? SC_RESTORE : SC_MAXIMIZE, 0);
        break;
    case HeaderCommand::Action:
        SendMessageW(parent, WM_COMMAND, MAKEWPARAM(b.id, BN_CLICKED),
                     reinterpret_cast<LPARAM>(children_[i]));
        break;
    }
}

LRESULT CALLBACK WindowHeader::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto *s = reinterpret_cast<WindowHeader *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = static_cast<WindowHeader *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        if (!s)
            return FALSE;
        s->hwnd_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    if (m == gdi_engine_theme_changed() && m) {
        s->set_dark(w != 0);
        apply_window_frame(s->parent_, w != 0);
        return 0;
    }
    switch (m) {
    case WM_SIZE:
        s->relayout();
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope paint(h);
        if (!paint.dc())
            return 0;
        paint_frame(h, paint.dc(), [&](HDC dc) {
            const auto p = palette(h, s->dark_);
            fill(dc, paint.dirty(), p.bg);
            const auto theme = s->dark_ ? dark_theme() : light_theme();
            DrawContext c(dc, s->dpi_, theme);
            const auto &r = s->layout_;
            const RECT ir = rect(r.icon);
            if (s->icon_ && r.icon.width && RectVisible(dc, &ir))
                paint_native_icon(dc, ir, s->icon_);
            c.text(rect(r.title), s->title_, s->title_font_.get(), p.text);
            if (r.right_text.width && s->right_text_[0])
                c.text(rect(r.right_text), s->right_text_.data(), s->title_font_.get(), p.text,
                       DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
            if (r.status.width && s->status_text_[0]) {
                auto tr = rect(r.status);
                const int n = scale(16, s->dpi_), y = (tr.top + tr.bottom - n) / 2;
                auto t = effective_window_theme(s->dark_);
                auto ink = notice_ink(t, s->status_kind_);
                detail::notice_icon(dc, {tr.left, y, tr.left + n, y + n}, s->status_kind_, ink, p.bg);
                tr.left += n + scale(5, s->dpi_);
                c.text(tr, s->status_text_.data(), s->title_font_.get(), p.text);
            }
        });
        return 0;
    }
    case WM_DRAWITEM:
        if (l) {
            auto item = *reinterpret_cast<const DRAWITEMSTRUCT *>(l);
            paint_region(item.hDC, item.rcItem, [&](HDC dc) {
                item.hDC = dc;
                s->paint_button(item);
            });
            return TRUE;
        }
        break;
    case WM_COMMAND:
        if (HIWORD(w) == BN_CLICKED && LOWORD(w) > 0 && LOWORD(w) <= s->count_ &&
            reinterpret_cast<HWND>(l) == s->children_[LOWORD(w) - 1]) {
            s->activate(LOWORD(w) - 1);
            return 0;
        }
        break;
    case WM_NCHITTEST:
        if (frame_hit_code(s->parent_, {GET_X_LPARAM(l), GET_Y_LPARAM(l)}) != HTCLIENT)
            return HTTRANSPARENT;
        break;
    case WM_LBUTTONDOWN: {
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ClientToScreen(h, &p);
        ReleaseCapture();
        SendMessageW(s->parent_, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(p.x, p.y));
        return 0;
    }
    case WM_LBUTTONDBLCLK:
        if (GetWindowLongPtrW(s->parent_, GWL_STYLE) & WS_MAXIMIZEBOX) {
            PostMessageW(s->parent_, WM_SYSCOMMAND, IsZoomed(s->parent_) ? SC_RESTORE : SC_MAXIMIZE, 0);
            return 0;
        }
        break;
    case WM_RBUTTONUP: {
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ClientToScreen(h, &p);
        auto parent = s->parent_;
        if (auto menu = GetSystemMenu(parent, FALSE)) {
            auto cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, parent, nullptr);
            if (cmd)
                PostMessageW(parent, WM_SYSCOMMAND, cmd, 0);
        }
        return 0;
    }

    case WM_NCDESTROY:
        if (!gui_count) {
            release_paint_surfaces();
            shared_icon_workspace().clear();
        }
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        s->hwnd_ = nullptr;
        s->parent_ = nullptr;
        s->hot_ = nullptr;
        s->children_.fill(nullptr);
        s->count_ = 0;
        s->title_font_.reset();
        s->credits_font_.reset();
        s->status_text_.fill(0);
        s->right_text_.fill(0);
        s->right_text_logical_width_ = 0;
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

bool window_frame_message(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, LRESULT &result) noexcept {
    if (msg == WM_NCCALCSIZE && lp) {
        auto *r = wp ? &reinterpret_cast<NCCALCSIZE_PARAMS *>(lp)->rgrc[0] : reinterpret_cast<RECT *>(lp);
        if (IsZoomed(hwnd)) {
            MONITORINFO mi{};
            mi.cbSize = sizeof(mi);
            auto mon = MonitorFromRect(r, MONITOR_DEFAULTTONEAREST);
            if (GetMonitorInfoW(mon, &mi))
                *r = mi.rcWork;
        }
        result = 0;
        return true;
    }
    if (msg == WM_NCHITTEST) {
        result = frame_hit_code(hwnd, {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)});
        return true;
    }
    return false;
}

bool track_gui_lifetime(HWND h) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId() || GetAncestor(h, GA_ROOT) != h ||
        (GetWindowLongPtrW(h, GWL_STYLE) & WS_CHILD))
        return false;
    DWORD_PTR data = 0;
    if (GetWindowSubclass(h, gui_lifetime_proc, gui_subclass_id, &data))
        return true;
    if (!SetWindowSubclass(h, gui_lifetime_proc, gui_subclass_id, 0))
        return false;
    ++gui_count;
    return true;
}

unsigned tracked_gui_count() noexcept {
    return gui_count;
}

void apply_window_frame(HWND h, bool dark) noexcept {
    if (!h)
        return;
    track_gui_lifetime(h);
    constexpr DWORD immersive = 20, corner = 33;
    BOOL mode = dark;
    DWORD round = 2;
    DwmSetWindowAttribute(h, immersive, &mode, sizeof(mode));
    DwmSetWindowAttribute(h, corner, &round, sizeof(round));
}
}
