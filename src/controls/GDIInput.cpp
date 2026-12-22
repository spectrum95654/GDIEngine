#include "GDIInput.hpp"
#include "detail/GDINoticeIcon.hpp"
#include <commctrl.h>
#include <windowsx.h>
#include "GDINumericModel.hpp"
#include "GDIInteractionModel.hpp"
#include <cwchar>
#include <cerrno>
#include <new>
#include <climits>

namespace gdi_engine {
namespace {
struct Input {
    HWND edit, parent;
    GdiOwner<HBRUSH> brush{};
    HWND spin = nullptr;
    int minimum = 0, maximum = 0, step = 1;
    unsigned digits = 0;
    InputIconPainter icon = nullptr;
    COLORREF brush_color = CLR_INVALID;
    int held = 0, hot = 0;
    bool repeating = false;
    InputValidation validation = InputValidation::None;
};

NoticeKind validation_kind(InputValidation v) {
    return v == InputValidation::Valid     ? NoticeKind::Success
           : v == InputValidation::Warning ? NoticeKind::Warning
                                           : NoticeKind::Error;
}

constexpr UINT_PTR input_id = 0x571;
constexpr UINT_PTR spin_subclass_id = 0x572;

int px(HWND h, int n) {
    return scale(n, window_dpi(h));
}

bool read_value(Input &s, int lo, int hi, int &v) {
    return s.digits ? read_decimal_input(s.edit, s.digits, lo, hi, v) : read_numeric_input(s.edit, lo, hi, v);
}

bool can_step(const Input &s) {
    return IsWindowEnabled(s.edit) && !(GetWindowLongPtrW(s.edit, GWL_STYLE) & ES_READONLY);
}

void step_input(Input &s, int direction) {
    if (!direction || !can_step(s))
        return;
    int v = 0;
    const bool valid = read_value(s, INT_MIN, INT_MAX, v);
    if (!valid)
        v = std::clamp(0, s.minimum, s.maximum);
    const int next = stepped_value(v, s.minimum, s.maximum, s.step, direction);
    if (next != v || !valid) {
        if (s.digits)
            set_decimal_input(s.edit, s.digits, next);
        else
            set_numeric_input(s.edit, next);
    } // EN_CHANGE can destroy both HWNDs.
}

constexpr UINT_PTR repeat_timer = 1;

int hit_step(HWND h, POINT p) {
    RECT r{};
    GetClientRect(h, &r);
    return PtInRect(&r, p) ? (p.y < r.bottom / 2 ? 1 : -1) : 0;
}

void stop_step(HWND h, Input &s) {
    KillTimer(h, repeat_timer);
    s.held = 0;
    s.repeating = false;
    InvalidateRect(h, nullptr, FALSE);
    if (GetCapture() == h)
        ReleaseCapture();
}

void paint_step(HWND h, HDC dc, const Input &s) {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto t = control_theme_for_window(h);
    const bool enabled = can_step(s) && IsWindowEnabled(h);
    auto paper = enabled ? t.surface : t.disabled;
    paint_rounded_frame(dc, r, px(h, 5), t.background, paper, t.border);
    int x = r.right / 2, y = r.bottom / 2;
    const int n = std::min({px(h, 4), x - 3, y / 2 - 2});
    if (n <= 0)
        return;
    if (enabled && s.hot) {
        RECT hot{2, s.hot > 0 ? 2 : y + 1, r.right - 2, s.hot > 0 ? y : r.bottom - 2};
        if (hot.right > hot.left && hot.bottom > hot.top)
            rounded(dc, hot, px(h, 5), s.held == s.hot ? t.selected : t.background, t.border);
    }
    fill(dc, {2, y, r.right - 2, y + 1}, t.border);
    DcState guard(dc);
    if (!guard)
        return;
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCPenColor(dc, enabled ? t.text : t.muted);
    for (int i = 0; i < 2; ++i) {
        const int cy = i ? (y + r.bottom) / 2 : y / 2;
        const int dir = i ? 1 : -1;
        POINT pts[] = {{x - n, cy - dir * n / 2}, {x, cy + dir * n / 2}, {x + n, cy - dir * n / 2}};
        Polyline(dc, pts, 3);
    }
}

LRESULT CALLBACK spin_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<Input *>(ref);
    if (m == WM_NCDESTROY) {
        KillTimer(h, repeat_timer);
        s->spin = nullptr;
        s->held = 0;
        s->hot = 0;
        s->repeating = false;
        RemoveWindowSubclass(h, spin_proc, id);
        return DefSubclassProc(h, m, w, l);
    }
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_NCHITTEST)
        return HTCLIENT;
    if (m == WM_PAINT) {
        PaintScope paint(h);
        paint_frame(h, paint.dc(), [&](HDC dc) { paint_step(h, dc, *s); });
        return 0;
    }
    if (m == WM_PRINTCLIENT) {
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { paint_step(h, dc, *s); });
        return 0;
    }
    if (m == WM_MOUSEMOVE) {
        int hot = hit_step(h, {GET_X_LPARAM(l), GET_Y_LPARAM(l)});
        if (hot != s->hot) {
            if (hot && !s->hot) {
                TRACKMOUSEEVENT tr{sizeof(tr), TME_LEAVE, h, 0};
                TrackMouseEvent(&tr);
            }
            s->hot = hot;
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    }
    if (m == WM_MOUSELEAVE) {
        s->hot = 0;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    if (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK) {
        int dir = hit_step(h, {GET_X_LPARAM(l), GET_Y_LPARAM(l)});
        if (!dir || !can_step(*s))
            return 0;
        SetFocus(s->edit);
        DWORD_PTR data = 0;
        if (!GetWindowSubclass(h, spin_proc, id, &data))
            return 0;
        s = reinterpret_cast<Input *>(data);
        SetCapture(h);
        if (GetCapture() != h)
            return 0;
        s->held = s->hot = dir;
        s->repeating = false;
        SetTimer(h, repeat_timer, 400, nullptr);
        InvalidateRect(h, nullptr, FALSE);
        step_input(*s, dir);
        return 0;
    }
    if (m == WM_TIMER && w == repeat_timer) {
        if (!s->held || GetCapture() != h || !can_step(*s)) {
            stop_step(h, *s);
            return 0;
        }
        if (!s->repeating) {
            s->repeating = true;
            SetTimer(h, repeat_timer, 80, nullptr);
        }
        POINT p{};
        GetCursorPos(&p);
        ScreenToClient(h, &p);
        if (hit_step(h, p) == s->held)
            step_input(*s, s->held);
        return 0;
    }
    if (m == WM_LBUTTONUP || m == WM_CANCELMODE || m == WM_CAPTURECHANGED) {
        stop_step(h, *s);
        return 0;
    }
    if ((m == WM_ENABLE && !w) || (m == WM_SHOWWINDOW && !w)) {
        stop_step(h, *s);
        if (!IsWindow(h))
            return 0;
        return DefSubclassProc(h, m, w, l);
    }
    if (m == BM_CLICK) {
        step_input(*s, 1);
        return 0;
    }
    if (m == gdi_engine_theme_changed() || m == WM_ENABLE || m == WM_DPICHANGED_AFTERPARENT ||
        m == WM_SYSCOLORCHANGE || m == WM_SETTINGCHANGE)
        InvalidateRect(h, nullptr, FALSE);
    return DefSubclassProc(h, m, w, l);
}

LRESULT CALLBACK parent_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<Input *>(ref);
    if ((m == WM_CTLCOLOREDIT || m == WM_CTLCOLORSTATIC) && reinterpret_cast<HWND>(l) == s->edit) {
        auto dc = reinterpret_cast<HDC>(w);
        auto t = theme_for_window(s->edit);
        auto paper = IsWindowEnabled(s->edit) ? t.surface : t.disabled;
        SetTextColor(dc, IsWindowEnabled(s->edit) ? t.text : t.muted);
        SetBkColor(dc, paper);
        SetBkMode(dc, OPAQUE);
        if (s->brush)
            return reinterpret_cast<LRESULT>(s->brush.get());
        SetDCBrushColor(dc, paper);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, parent_proc, id);
        s->parent = nullptr;
    }
    return DefSubclassProc(h, m, w, l);
}

void refresh(Input &s) {
    auto t = theme_for_window(s.edit);
    auto paper = IsWindowEnabled(s.edit) ? t.surface : t.disabled;
    if (!s.brush || s.brush_color != paper) {
        s.brush.reset(CreateSolidBrush(paper));
        s.brush_color = paper;
    }
    if (s.spin)
        InvalidateRect(s.spin, nullptr, FALSE);
    RedrawWindow(s.edit, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_ERASE);
}

LRESULT CALLBACK edit_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    auto s = reinterpret_cast<Input *>(ref);
    if (m == gdi_engine_theme_changed() && m) {
        refresh(*s);
        return 0;
    }
    switch (m) {
    case WM_NCDESTROY:
        RemovePropW(h, L"GDI.Password");
        if (s->spin)
            DestroyWindow(s->spin);
        if (s->parent)
            RemoveWindowSubclass(s->parent, parent_proc, reinterpret_cast<UINT_PTR>(h));
        RemoveWindowSubclass(h, edit_proc, id);
        delete s;
        return DefSubclassProc(h, m, w, l);
    case WM_NCCALCSIZE:
        if (l) {
            auto r = w ? &reinterpret_cast<NCCALCSIZE_PARAMS *>(l)->rgrc[0] : reinterpret_cast<RECT *>(l);
            int x = std::min<int>(px(h, 6), std::max<int>(0, (r->right - r->left - 1) / 2)),
                y = std::min<int>(px(h, 3), std::max<int>(0, (r->bottom - r->top - 1) / 2));
            const int height = r->bottom - r->top;
            int top = y, bottom = y;
            if (auto dc = GetDC(h)) {
                auto font = reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0));
                auto old =
                    SelectObject(dc, font ? font : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT)));
                TEXTMETRICW tm{};
                if (GetTextMetricsW(dc, &tm)) {
                    int room = std::max(0, height - static_cast<int>(tm.tmHeight));
                    top = room / 2;
                    bottom = room - top;
                }
                if (old && old != HGDI_ERROR)
                    SelectObject(dc, old);
                ReleaseDC(h, dc);
            }
            r->left += x;
            r->right -= x;
            r->top += top;
            r->bottom -= bottom;
            if (s->icon)
                r->left += std::min<LONG>(px(h, 20), std::max<LONG>(0, r->right - r->left - 1));
            if (s->validation != InputValidation::None)
                r->right -= std::min<LONG>(px(h, 20), std::max<LONG>(0, r->right - r->left - 1));
            return 0;
        }
        break;
    case WM_NCPAINT: {
        auto dc = GetWindowDC(h);
        if (dc) {
            RECT r{}, c{};
            GetWindowRect(h, &r);
            GetClientRect(h, &c);
            POINT p{};
            ClientToScreen(h, &p);
            OffsetRect(&c, p.x - r.left, p.y - r.top);
            OffsetRect(&r, -r.left, -r.top);
            ExcludeClipRect(dc, c.left, c.top, c.right, c.bottom);
            paint_region(dc, r, [&](HDC dc) {
                auto t = control_theme_for_window(h);
                paint_rounded_frame(
                    dc, r, px(h, 8), t.background, IsWindowEnabled(h) ? t.surface : t.disabled,
                    (!IsWindowEnabled(h) || s->validation == InputValidation::None)
                        ? (GetFocus() == h ? t.accent : t.border)
                        : notice_ink(t, validation_kind(s->validation)),
                    keyboard_focus_visible(h) ? std::max(2, px(h, 2)) : std::max(1, px(h, 1)));
                if (s->icon) {
                    int size = std::min<int>(px(h, 16), r.bottom - 4);
                    if (size > 0 && c.left >= size + 2) {
                        int x = px(h, 6), y = (r.bottom - size) / 2;
                        try {
                            s->icon(dc, {x, y, x + size, y + size}, IsWindowEnabled(h) ? t.text : t.muted,
                                    IsWindowEnabled(h) ? t.surface : t.disabled);
                        } catch (...) {}
                    }
                }
                if (s->validation != InputValidation::None) {
                    int n = std::min<int>(px(h, 16), r.bottom - 4);
                    if (n > 0 && r.right - c.right >= n + 2) {
                        int x = r.right - px(h, 6) - n / 2, y = r.bottom / 2;
                        auto color =
                            IsWindowEnabled(h) ? notice_ink(t, validation_kind(s->validation)) : t.muted;
                        detail::notice_icon(dc, {x - n / 2, y - n / 2, x - n / 2 + n, y - n / 2 + n},
                                            validation_kind(s->validation), color,
                                            IsWindowEnabled(h) ? t.surface : t.disabled);
                    }
                }
            });
            ReleaseDC(h, dc);
        }
        return 0;
    }
    case WM_SETFONT: {
        auto result = DefSubclassProc(h, m, w, l);
        if (IsWindow(h))
            SetWindowPos(h, nullptr, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        return result;
    }
    case WM_GETDLGCODE:
        if (s->spin)
            return DefSubclassProc(h, m, w, l) | DLGC_WANTARROWS;
        break;
    case WM_KEYDOWN:
        if (s->spin && (w == VK_UP || w == VK_DOWN)) {
            step_input(*s, w == VK_UP ? 1 : -1);
            return 0;
        }
        break;
    case WM_SHOWWINDOW:
        if (s->spin)
            ShowWindow(s->spin, w ? SW_SHOWNA : SW_HIDE);
        break;
    case WM_ENABLE:
        if (s->spin)
            EnableWindow(s->spin, w != 0);
        [[fallthrough]];
    case EM_SETREADONLY:
    case WM_SYSCOLORCHANGE:
    case WM_SETTINGCHANGE:
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_UPDATEUISTATE:
    case WM_DPICHANGED_AFTERPARENT: {
        auto result = DefSubclassProc(h, m, w, l);
        if (IsWindow(h)) {
            DWORD_PTR data = 0;
            if (GetWindowSubclass(h, edit_proc, id, &data))
                refresh(*reinterpret_cast<Input *>(data));
        }
        return result;
    }
    }
    return DefSubclassProc(h, m, w, l);
}
}

bool style_input(HWND h) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId() || !GetParent(h) ||
        (GetWindowLongPtrW(h, GWL_STYLE) & ES_MULTILINE))
        return false;
    wchar_t cls[16]{};
    GetClassNameW(h, cls, 16);
    if (lstrcmpiW(cls, L"Edit"))
        return false;
    DWORD_PTR data = 0;
    if (GetWindowSubclass(h, edit_proc, input_id, &data))
        return true;
    auto s = new (std::nothrow) Input{h, GetParent(h)};
    if (!s)
        return false;
    if (!SetWindowSubclass(s->parent, parent_proc, reinterpret_cast<UINT_PTR>(h),
                           reinterpret_cast<DWORD_PTR>(s))) {
        delete s;
        return false;
    }
    if (!SetWindowSubclass(h, edit_proc, input_id, reinterpret_cast<DWORD_PTR>(s))) {
        RemoveWindowSubclass(s->parent, parent_proc, reinterpret_cast<UINT_PTR>(h));
        delete s;
        return false;
    }
    SetWindowLongPtrW(h, GWL_EXSTYLE, GetWindowLongPtrW(h, GWL_EXSTYLE) & ~WS_EX_CLIENTEDGE);
    SetWindowLongPtrW(h, GWL_STYLE, GetWindowLongPtrW(h, GWL_STYLE) & ~WS_BORDER);
    SetWindowPos(h, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    refresh(*s);
    return true;
}

HWND create_input(HWND parent, int id, const wchar_t *text, bool numeric) noexcept {
    return create_input(parent, id, text, numeric, InputAlignment::Left);
}

HWND create_input(HWND parent, int id, const wchar_t *text, bool numeric, InputAlignment alignment) noexcept {
    if (!parent || id <= 0 || id > 65535 || GetDlgItem(parent, id) ||
        GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId())
        return nullptr;
    auto h = CreateWindowExW(0, L"EDIT", text ? text : L"",
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | (numeric ? ES_NUMBER : 0) |
                                 (alignment == InputAlignment::Center  ? ES_CENTER
                                  : alignment == InputAlignment::Right ? ES_RIGHT
                                                                       : ES_LEFT),
                             0, 0, 1, 1, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             GetModuleHandleW(nullptr), nullptr);
    if (h && !style_input(h)) {
        DestroyWindow(h);
        return nullptr;
    }
    return h;
}

namespace {
void search_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    int n = std::min<int>(r.right - r.left, r.bottom - r.top);
    detail::cached_geometry(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, n,
                            {detail::IconFamily::UiDetail, 2}, ink, paper, [](GlyphCanvas &c) {
                                c.circle(10, 10, 6);
                                c.line(14, 14, 20, 20);
                            });
}
}

HWND create_search_input(HWND parent, int id, const wchar_t *text) noexcept {
    auto h = create_input(parent, id, text, false);
    if (h && !set_input_icon(h, search_icon)) {
        DestroyWindow(h);
        return nullptr;
    }
    return h;
}

bool read_numeric_input(HWND h, int lo, int hi, int &value) noexcept {
    if (!h || lo > hi || GetWindowTextLengthW(h) > 31)
        return false;
    wchar_t text[32]{}, *end = nullptr;
    if (!GetWindowTextW(h, text, 32))
        return false;
    errno = 0;
    long n = wcstol(text, &end, 10);
    if (errno == ERANGE || end == text || *end || n < lo || n > hi)
        return false;
    value = static_cast<int>(n);
    return true;
}

void set_numeric_input(HWND h, int v) noexcept {
    wchar_t text[32]{};
    swprintf(text, 32, L"%d", v);
    if (h)
        SetWindowTextW(h, text);
}

bool read_decimal_input(HWND h, unsigned digits, int lo, int hi, int &units) noexcept {
    if (!h || lo > hi || GetWindowTextLengthW(h) > 31)
        return false;
    wchar_t text[32]{};
    int v = 0;
    if (!GetWindowTextW(h, text, 32) || !parse_fixed(text, digits, v) || v < lo || v > hi)
        return false;
    units = v;
    return true;
}

bool set_decimal_input(HWND h, unsigned digits, int units) noexcept {
    wchar_t text[32]{};
    return h && format_fixed(units, digits, text) && SetWindowTextW(h, text) != FALSE;
}

bool set_input_icon(HWND h, InputIconPainter painter) noexcept {
    if (!style_input(h))
        return false;
    DWORD_PTR ref = 0;
    if (!GetWindowSubclass(h, edit_proc, input_id, &ref))
        return false;
    reinterpret_cast<Input *>(ref)->icon = painter;
    return SetWindowPos(h, nullptr, 0, 0, 0, 0,
                        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED) != FALSE;
}

bool is_gdi_stepper(HWND h) noexcept {
    DWORD_PTR ref = 0;
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId() ||
        !GetWindowSubclass(h, spin_proc, spin_subclass_id, &ref) || !ref)
        return false;
    return reinterpret_cast<Input *>(ref)->spin == h;
}

HWND attach_numeric_stepper(HWND edit, int spin_id, int minimum, int maximum, int step) noexcept {
    return attach_decimal_stepper(edit, spin_id, 0, minimum, maximum, step);
}

HWND attach_decimal_stepper(HWND edit, int spin_id, unsigned digits, int minimum, int maximum,
                            int step) noexcept {
    if (!numeric_scale(digits) || !edit || spin_id <= 0 || spin_id > 65535 || minimum > maximum ||
        step <= 0 || !style_input(edit))
        return nullptr;
    DWORD_PTR ref = 0;
    if (!GetWindowSubclass(edit, edit_proc, input_id, &ref))
        return nullptr;
    auto s = reinterpret_cast<Input *>(ref);
    if (!s->parent || s->spin || GetDlgItem(s->parent, spin_id))
        return nullptr;
    auto spin = CreateWindowExW(0, L"BUTTON", L"Incrementar o disminuir (flechas arriba y abajo)",
                                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 1, 1, s->parent,
                                reinterpret_cast<HMENU>(static_cast<INT_PTR>(spin_id)),
                                GetModuleHandleW(nullptr), nullptr);
    if (!spin)
        return nullptr;
    if (!SetWindowSubclass(spin, spin_proc, spin_subclass_id, ref)) {
        DestroyWindow(spin);
        return nullptr;
    }
    s->spin = spin;
    s->minimum = minimum;
    s->maximum = maximum;
    s->step = step;
    s->digits = digits;
    if (minimum < 0 || digits)
        SetWindowLongPtrW(edit, GWL_STYLE, GetWindowLongPtrW(edit, GWL_STYLE) & ~ES_NUMBER);
    EnableWindow(spin, IsWindowEnabled(edit));
    if (!(GetWindowLongPtrW(edit, GWL_STYLE) & WS_VISIBLE))
        ShowWindow(spin, SW_HIDE);
    return spin;
}

bool place_numeric_stepper(HWND edit, RECT bounds) noexcept {
    DWORD_PTR ref = 0;
    if (!edit || !GetWindowSubclass(edit, edit_proc, input_id, &ref))
        return false;
    auto s = reinterpret_cast<Input *>(ref);
    if (!s->spin)
        return false;
    const int width = bounds.right - bounds.left, height = bounds.bottom - bounds.top, arrow = px(edit, 22),
              gap = px(edit, 2);
    if (width <= arrow + gap || height <= 0)
        return false;
    auto spin = s->spin;
    place(edit, bounds.left, bounds.top, width - arrow - gap, height);
    if (!IsWindow(spin))
        return false;
    place(spin, bounds.right - arrow, bounds.top, arrow, height);
    return true;
}

bool set_input_validation(HWND h, InputValidation v) noexcept {
    if (v < InputValidation::None || v > InputValidation::Error || !style_input(h))
        return false;
    DWORD_PTR ref = 0;
    if (!GetWindowSubclass(h, edit_proc, input_id, &ref))
        return false;
    auto s = reinterpret_cast<Input *>(ref);
    if (s->validation != v) {
        bool geometry = (s->validation == InputValidation::None) != (v == InputValidation::None);
        s->validation = v;
        if (geometry)
            SetWindowPos(h, nullptr, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        if (IsWindow(h))
            RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
    }
    return true;
}

InputValidation input_validation(HWND h) noexcept {
    DWORD_PTR ref = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, edit_proc, input_id, &ref)
               ? reinterpret_cast<Input *>(ref)->validation
               : InputValidation::None;
}

void paint_validation_message(HDC dc, RECT r, unsigned dpi, const Theme &t, HFONT font, InputValidation v,
                              const wchar_t *text) noexcept {
    if (!dc || v == InputValidation::None || !text)
        return;
    DrawContext c(dc, dpi, t);
    c.text(r, text, font, notice_ink(t, validation_kind(v)));
}

}
