#include "GDITheme.hpp"
#include "GDIScrollBar.hpp"
#include "GDIResources.hpp"
#include <windowsx.h>

namespace gdi_engine {
namespace {
constexpr wchar_t klass[] = L"GDIEngine.ScrollBar.053";

RECT as_rect(Box b, RECT origin) noexcept {
    return {origin.left + b.x, origin.top + b.y, origin.left + b.x + b.width, origin.top + b.y + b.height};
}

COLORREF mix(COLORREF a, COLORREF b, unsigned k) noexcept {
    return RGB((GetRValue(a) * (100 - k) + GetRValue(b) * k) / 100,
               (GetGValue(a) * (100 - k) + GetGValue(b) * k) / 100,
               (GetBValue(a) * (100 - k) + GetBValue(b) * k) / 100);
}
}

void paint_scrollbar(HDC dc, RECT r, const Theme &theme, Axis axis, unsigned dpi, ScrollThumb thumb, bool hot,
                     bool dragging, bool focused) noexcept {
    if (!dc || r.right <= r.left || r.bottom <= r.top || !RectVisible(dc, &r))
        return;
    DcState state(dc);
    if (!state)
        return;
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);
    fill(dc, r, theme.background);
    if (thumb.height <= 0)
        return;
    auto g = scroll_geometry(axis, r.right - r.left, r.bottom - r.top, dpi, hot || dragging, thumb);
    auto paint = [&](Box b, COLORREF c) {
        if (b.width > 0 && b.height > 0)
            rounded(dc, as_rect(b, r), std::min(b.width, b.height), c, c);
    };
    paint(g.track, mix(theme.background, theme.muted, 16));
    paint(g.thumb, mix(theme.muted, theme.text, dragging ? 55 : hot ? 30 : 0));
    if (focused && g.thumb.width > 0 && g.thumb.height > 0) {
        auto f = as_rect(g.thumb, r);
        paint_focus_frame(dc, f, dpi, std::min(g.thumb.width, g.thumb.height) / 2, theme,
                          mix(theme.muted, theme.text,
                              dragging ? 55
                              : hot    ? 30
                                       : 0),
                          theme.accent, true);
    }
}

int ScrollBar::length() const noexcept {
    RECT r{};
    if (hwnd_)
        GetClientRect(hwnd_, &r);
    return axis_ == Axis::Vertical ? r.bottom : r.right;
}

int ScrollBar::minimum() const noexcept {
    return std::min(std::max(1, length() - 1), std::max(1, scale(24, dpi_)));
}

bool ScrollBar::create(HWND parent, UINT id, Axis axis, const Theme &theme, bool keyboard_focus,
                       bool follow_theme) noexcept {
    if (hwnd_ || !parent || !id)
        return false;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = klass;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;
    axis_ = axis;
    theme_ = theme;
    follow_theme_ = follow_theme;
    keyboard_focus_ = keyboard_focus;
    if (follow_theme)
        if (auto mode = inherited_dark(parent))
            theme_ = theme_for_window(parent);
    dpi_ = window_dpi(parent);
    if (!dpi_)
        dpi_ = 96;
    return CreateWindowExW(0, klass,
                           axis == Axis::Vertical ? L"Vertical scroll bar" : L"Horizontal scroll bar",
                           WS_CHILD | (keyboard_focus ? WS_TABSTOP : 0), 0, 0, 0, 0, parent,
                           reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), wc.hInstance, this) != nullptr;
}

void ScrollBar::destroy() noexcept {
    if (hwnd_)
        DestroyWindow(hwnd_);
    hwnd_ = nullptr;
    hot_ = dragging_ = false;
}

void ScrollBar::cancel_drag() noexcept {
    dragging_ = false;
    if (hwnd_ && GetCapture() == hwnd_)
        ReleaseCapture();
}

void ScrollBar::refresh_visibility() noexcept {
    if (!hwnd_)
        return;
    const bool show = model_.visible() && length() > 0;
    if (!show) {
        cancel_drag();
        hot_ = false;
        if (GetFocus() == hwnd_)
            SetFocus(GetParent(hwnd_));
    }
    if (show != ((GetWindowLongPtrW(hwnd_, GWL_STYLE) & WS_VISIBLE) != 0))
        ShowWindow(hwnd_, show ? SW_SHOWNA : SW_HIDE);
}

void ScrollBar::place(int x, int y, int len, unsigned dpi) noexcept {
    if (!hwnd_)
        return;
    const unsigned previous = dpi_;
    dpi_ = std::clamp(dpi ? dpi : 96u, 48u, 768u);
    len = std::max(0, len);
    int cross = scale(14, dpi_);
    const int width = axis_ == Axis::Vertical ? cross : len, height = axis_ == Axis::Vertical ? len : cross;
    RECT old{};
    GetWindowRect(hwnd_, &old);
    MapWindowPoints(nullptr, GetParent(hwnd_), reinterpret_cast<POINT *>(&old), 2);
    const bool resized = old.right - old.left != width || old.bottom - old.top != height;
    if (resized || old.left != x || old.top != y)
        SetWindowPos(hwnd_, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
    refresh_visibility();
    if (resized || previous != dpi_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

void ScrollBar::set_theme(const Theme &theme) noexcept {
    theme_ = theme;
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

int ScrollBar::set_range(int content, int viewport, int line) noexcept {
    content = std::max(0, content);
    viewport = std::max(0, viewport);
    line = std::max(1, line);
    if (content == model_.content() && viewport == model_.viewport() && line == line_)
        return position();
    cancel_drag();
    line_ = line;
    model_.range(content, viewport, line);
    refresh_visibility();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    return position();
}

int ScrollBar::set_position(int position) noexcept {
    if (model_.set(position) && hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    return this->position();
}

void ScrollBar::changed(bool change) noexcept {
    if (!change || !hwnd_)
        return;
    auto h = hwnd_;
    InvalidateRect(h, nullptr, FALSE);
    ScrollNotification n{
        {h, static_cast<UINT_PTR>(GetDlgCtrlID(h)), GDI_ENGINE_SCROLL_CHANGED}, position(), axis_};
    // Host may destroy this control in response. Do not access members after SendMessage.
    SendMessageW(GetParent(h), WM_NOTIFY, n.hdr.idFrom, reinterpret_cast<LPARAM>(&n));
}

bool ScrollBar::wheel(int delta, bool horizontal_message) noexcept {
    if (!hwnd_ || !model_.visible() || (!IsWindowEnabled(hwnd_)))
        return false;
    if (horizontal_message && axis_ != Axis::Horizontal)
        return false;
    UINT units = 3;
    SystemParametersInfoW(axis_ == Axis::Horizontal ? SPI_GETWHEELSCROLLCHARS : SPI_GETWHEELSCROLLLINES, 0,
                          &units, 0);
    auto directed = horizontal_message ? delta
                                       : static_cast<int>(std::clamp<std::int64_t>(
                                             -static_cast<std::int64_t>(delta), INT32_MIN, INT32_MAX));
    changed(model_.wheel(directed, units, units == WHEEL_PAGESCROLL));
    return true;
}

LRESULT CALLBACK ScrollBar::proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    auto *self = reinterpret_cast<ScrollBar *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        self = static_cast<ScrollBar *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = h;
        return TRUE;
    }
    if (!self)
        return DefWindowProcW(h, msg, w, l);
    if (msg == gdi_engine_theme_changed() && msg) {
        if (self->follow_theme_)
            self->set_theme(theme_for_window(h));
        return 0;
    }
    auto point = [&]() { return self->axis_ == Axis::Vertical ? GET_Y_LPARAM(l) : GET_X_LPARAM(l); };
    switch (msg) {
    case WM_NCDESTROY:
        self->hwnd_ = nullptr;
        self->hot_ = self->dragging_ = false;
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        RECT r{};
        GetClientRect(h, &r);
        paint_frame(h, p.dc(), [&](HDC dc) {
            paint_scrollbar(dc, r, self->theme_, self->axis_, self->dpi_,
                            self->model_.thumb(self->length(), self->minimum()), self->hot_, self->dragging_,
                            keyboard_focus_visible(h));
        });
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!self->hot_) {
            self->hot_ = true;
            TRACKMOUSEEVENT t{sizeof(t), TME_LEAVE, h, 0};
            TrackMouseEvent(&t);
            InvalidateRect(h, nullptr, FALSE);
        }
        if (self->dragging_)
            self->changed(self->model_.drag(point() - self->grab_, self->length(), self->minimum()));
        return 0;
    }
    case WM_MOUSELEAVE:
        self->hot_ = false;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN: {
        if (!IsWindowEnabled(h) || !self->model_.visible())
            return 0;
        if (self->keyboard_focus_)
            SetFocus(h);
        const auto t = self->model_.thumb(self->length(), self->minimum());
        const int p = point();
        if (p >= t.top && p < t.top + t.height) {
            self->grab_ = p - t.top;
            SetCapture(h);
            self->dragging_ = GetCapture() == h;
            InvalidateRect(h, nullptr, FALSE);
        } else
            self->changed(self->model_.page(p < t.top ? -1 : 1));
        return 0;
    }
    case WM_LBUTTONUP:
        self->cancel_drag();
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_CAPTURECHANGED:
        self->dragging_ = false;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_CANCELMODE:
        self->cancel_drag();
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_ENABLE:
        if (!w)
            self->cancel_drag();
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_GETDLGCODE:
        if (l) {
            const auto *m = reinterpret_cast<const MSG *>(l);
            if (m->message == WM_KEYDOWN && (m->wParam == VK_HOME || m->wParam == VK_END ||
                                             m->wParam == VK_PRIOR || m->wParam == VK_NEXT))
                return DLGC_WANTMESSAGE;
        }
        return DLGC_WANTARROWS;
    case WM_KEYDOWN: {
        bool c = false;
        switch (w) {
        case VK_HOME:
            c = self->model_.set(0);
            break;
        case VK_END:
            c = self->model_.set(self->maximum());
            break;
        case VK_PRIOR:
            c = self->model_.page(-1);
            break;
        case VK_NEXT:
            c = self->model_.page(1);
            break;
        case VK_UP:
        case VK_LEFT:
            c = self->model_.line(-1);
            break;
        case VK_DOWN:
        case VK_RIGHT:
            c = self->model_.line(1);
            break;
        default:
            return DefWindowProcW(h, msg, w, l);
        }
        self->changed(c);
        return 0;
    }
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
        if (self->wheel(GET_WHEEL_DELTA_WPARAM(w), msg == WM_MOUSEHWHEEL))
            return 0;
        break;
    }
    return DefWindowProcW(h, msg, w, l);
}
}
