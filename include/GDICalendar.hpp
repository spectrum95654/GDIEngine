#pragma once
#include "GDIDateTime.hpp"
#include "GDIResources.hpp"
#include <windowsx.h>

namespace gdi_engine {
inline constexpr unsigned GDI_ENGINE_CALENDAR_CHANGED = 0x7109, GDI_ENGINE_DATE_RANGE_CHANGED = 0x7108;

namespace calendar_detail {
inline constexpr wchar_t cls[] = L"GDI.Calendar.Month";

struct State {
    CalendarDate date{};
    HFONT font{};
    bool range = false, drag = false;
    CalendarDate anchor{}, old_date{};
    CalendarInterval interval{}, old_interval{};
};

inline RECT cell(RECT r, int col, int row) {
    int w = std::max(0, int(r.right - r.left)), ht = std::max(0, int(r.bottom - r.top));
    return {r.left + col * w / 7, r.top + row * ht / 8, r.left + (col + 1) * w / 7,
            r.top + (row + 1) * ht / 8};
}

inline void change(HWND h, State &s, CalendarDate date, bool notify) {
    if (!valid_date(date) || compare_date(date, s.date) == 0)
        return;
    s.date = date;
    InvalidateRect(h, nullptr, FALSE);
    if (notify)
        SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), GDI_ENGINE_CALENDAR_CHANGED),
                     reinterpret_cast<LPARAM>(h));
}

inline bool hit_date(HWND h, State &s, LPARAM l, CalendarDate &date) {
    RECT r{};
    GetClientRect(h, &r);
    POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
    for (int row = 2; row < 8; ++row)
        for (int col = 0; col < 7; ++col) {
            auto b = cell(r, col, row);
            if (PtInRect(&b, p)) {
                date = {s.date.year, s.date.month,
                        (row - 2) * 7 + col - calendar_weekday({s.date.year, s.date.month, 1}) + 1};
                return valid_date(date);
            }
        }
    return false;
}

inline void range_notify(HWND h) {
    SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), GDI_ENGINE_DATE_RANGE_CHANGED),
                 reinterpret_cast<LPARAM>(h));
}

inline void range_update(HWND h, State &s, CalendarDate date) {
    s.date = date;
    s.interval = calendar_interval(s.anchor, date);
    InvalidateRect(h, nullptr, FALSE);
}

inline void range_cancel(HWND h, State &s) {
    if (!s.drag)
        return;
    s.drag = false;
    s.interval = s.old_interval;
    s.date = s.old_date;
    s.anchor = s.interval.first;
    if (GetCapture() == h)
        ReleaseCapture();
    InvalidateRect(h, nullptr, FALSE);
}

inline void range_key(HWND h, State &s, CalendarDate date) {
    auto old = s.interval;
    if (GetKeyState(VK_SHIFT) >= 0)
        s.anchor = date;
    range_update(h, s, date);
    if (!calendar_interval_equal(old, s.interval))
        range_notify(h);
}

inline LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = new (std::nothrow)
            State(*static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams));
        if (!s)
            return FALSE;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_ERASEBKGND:
        return 1;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_SIZE:
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto t = theme_for_window(h);
            auto d = window_dpi(h);
            fill(dc, r, t.background);
            GdiOwner<HFONT> f(s->font ? nullptr : create_font(d));
            auto font = s->font ? s->font : f.get();
            DrawContext c(dc, d, t);
            auto label = [&](RECT b, const wchar_t *text, COLORREF ink) {
                c.text(b, text, font, ink, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            };
            auto prev = cell(r, 0, 0), next = cell(r, 6, 0);
            label(prev, L"‹", t.accent);
            label(next, L"›", t.accent);
            wchar_t title[32]{};
            swprintf_s(title, 32, L"%02d / %04d", s->date.month, s->date.year);
            label({prev.right, r.top, next.left, prev.bottom}, title, t.text);
            const wchar_t *weekdays[] = {L"L", L"M", L"X", L"J", L"V", L"S", L"D"};
            for (int col = 0; col < 7; ++col)
                label(cell(r, col, 1), weekdays[col], t.muted);
            int first = calendar_weekday({s->date.year, s->date.month, 1}),
                n = days_in_month(s->date.year, s->date.month);
            for (int day = 1; day <= n; ++day) {
                int k = first + day - 1;
                auto b = cell(r, k % 7, k / 7 + 2);
                if (s->range ? calendar_interval_contains(s->interval, {s->date.year, s->date.month, day})
                             : day == s->date.day)
                    paint_rounded_frame(dc, b, scale(4, d), t.background, t.selected,
                                        GetFocus() == h ? t.accent : t.border);
                wchar_t text[8]{};
                swprintf_s(text, 8, L"%d", day);
                label(b, text, t.text);
            }
        });
        return 0;
    }
    case WM_LBUTTONDOWN: {
        if (!IsWindowEnabled(h))
            return 0;
        SetFocus(h);
        if (!IsWindow(h))
            return 0;
        RECT r{};
        GetClientRect(h, &r);
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        if (PtInRect(&r, p)) {
            int col = -1, row = -1;
            for (int a = 0; a < 8 && row < 0; ++a)
                for (int b = 0; b < 7; ++b) {
                    auto q = cell(r, b, a);
                    if (PtInRect(&q, p)) {
                        row = a;
                        col = b;
                        break;
                    }
                }
            if (row < 0)
                return 0;
            if (row == 0 && (col == 0 || col == 6)) {
                change(h, *s, calendar_shift_month(s->date, col == 0 ? -1 : 1), !s->range);
                return 0;
            }
            if (row >= 2) {
                int day = (row - 2) * 7 + col - calendar_weekday({s->date.year, s->date.month, 1}) + 1;
                CalendarDate date{s->date.year, s->date.month, day};
                if (valid_date(date)) {
                    if (s->range) {
                        s->old_interval = s->interval;
                        s->old_date = s->date;
                        s->anchor = date;
                        SetCapture(h);
                        s->drag = GetCapture() == h;
                        if (s->drag)
                            range_update(h, *s, date);
                    } else
                        change(h, *s, date, true);
                }
            }
        }
        return 0;
    }
    case WM_MOUSEMOVE:
        if (s->range && s->drag && GetCapture() == h) {
            CalendarDate d;
            if (hit_date(h, *s, l, d) && compare_date(d, s->date) != 0)
                range_update(h, *s, d);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (s->range && s->drag) {
            CalendarDate d;
            if (hit_date(h, *s, l, d))
                range_update(h, *s, d);
            bool changed = !calendar_interval_equal(s->interval, s->old_interval);
            s->drag = false;
            if (GetCapture() == h)
                ReleaseCapture();
            if (changed && IsWindow(h))
                range_notify(h);
            return 0;
        }
        break;
    case WM_CANCELMODE:
    case WM_CAPTURECHANGED:
        range_cancel(h, *s);
        return 0;
    case WM_KEYDOWN:
        if (!IsWindowEnabled(h))
            return 0;
        if (w == VK_ESCAPE && s->drag) {
            range_cancel(h, *s);
            return 0;
        }
        if (w == VK_PRIOR || w == VK_NEXT) {
            auto d = calendar_shift_month(s->date, w == VK_PRIOR ? -1 : 1);
            if (s->range && GetKeyState(VK_SHIFT) < 0)
                range_key(h, *s, d);
            else
                change(h, *s, d, !s->range);
            return 0;
        }
        if (w == VK_LEFT || w == VK_RIGHT || w == VK_UP || w == VK_DOWN) {
            auto d = calendar_shift_day(s->date, w == VK_LEFT ? -1 : w == VK_RIGHT ? 1 : w == VK_UP ? -7 : 7);
            if (s->range)
                range_key(h, *s, d);
            else
                change(h, *s, d, true);
            return 0;
        }
        break;
    case WM_NCDESTROY:
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        delete s;
        return DefWindowProcW(h, m, w, l);
    default:
        if (m == gdi_engine_theme_changed()) {
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

inline State *checked(HWND h) {
    wchar_t name[64]{};
    return GetClassNameW(h, name, 64) && wcscmp(name, cls) == 0
               ? reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA))
               : nullptr;
}
}

inline HWND create_calendar(HWND p, int id, CalendarDate date = {}) noexcept {
    if (!valid_date(date))
        return nullptr;
    calendar_detail::State s{date};
    WNDCLASSW wc{};
    wc.lpfnWndProc = calendar_detail::proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = calendar_detail::cls;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;
    return CreateWindowExW(0, wc.lpszClassName, L"Calendario mensual", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0,
                           0, 1, 1, p, reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, &s);
}

inline bool calendar_value(HWND h, CalendarDate &d) noexcept {
    auto s = calendar_detail::checked(h);
    if (!s)
        return false;
    d = s->date;
    return true;
}

inline bool set_calendar(HWND h, CalendarDate d) noexcept {
    auto s = calendar_detail::checked(h);
    if (!s || s->range || !valid_date(d))
        return false;
    calendar_detail::change(h, *s, d, false);
    return true;
}

// Optional single month interval calendar; existing dual DatePicker is unchanged.
inline HWND create_range_calendar(HWND parent, int id, CalendarDate first, CalendarDate last) noexcept {
    if (!valid_date(first) || !valid_date(last) || compare_date(first, last) > 0)
        return nullptr;
    auto h = create_calendar(parent, id, first);
    auto s = calendar_detail::checked(h);
    if (s) {
        s->range = true;
        s->anchor = first;
        s->interval = {first, last};
        SetWindowTextW(h, L"Calendario de intervalo");
        InvalidateRect(h, nullptr, FALSE);
    }
    return h;
}

inline bool range_calendar_value(HWND h, CalendarInterval &value) noexcept {
    auto s = calendar_detail::checked(h);
    if (!s || !s->range)
        return false;
    value = s->interval;
    return true;
}

inline bool set_range_calendar(HWND h, CalendarInterval value) noexcept {
    auto s = calendar_detail::checked(h);
    if (!s || !s->range || s->drag || !valid_date(value.first) || !valid_date(value.last) ||
        compare_date(value.first, value.last) > 0)
        return false;
    s->interval = value;
    s->date = s->anchor = value.first;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

namespace range_date_detail {
inline constexpr wchar_t cls[] = L"GDI.Calendar.Range";

struct State {
    CalendarDate first{}, last{};
    HWND a{}, b{};
    HFONT font{};
};

inline LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        s = new (std::nothrow)
            State(*static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams));
        if (!s)
            return FALSE;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE:
        s->a = create_date_picker(h, 1, s->first);
        s->b = create_date_picker(h, 2, s->last);
        return s->a && s->b ? 0 : -1;
    case WM_SIZE:
    case WM_DPICHANGED_AFTERPARENT: {
        RECT r{};
        GetClientRect(h, &r);
        auto d = window_dpi(h);
        int x = scale(45, d), gap = scale(4, d), ht = std::max(1, (int(r.bottom) - gap) / 2);
        ChildLayoutBatch batch(h);
        batch.set(s->a, x, 0, std::max(1, int(r.right) - x), ht);
        batch.set(s->b, x, ht + gap, std::max(1, int(r.right) - x), ht);
        batch.commit();
        return 0;
    }
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        for (auto a : {s->a, s->b})
            if (a)
                SendMessageW(a, m, w, l);
        return 0;
    case WM_COMMAND:
        if (HIWORD(w) == GDI_ENGINE_DATE_CHANGED) {
            CalendarDate a, b;
            if (date_picker_value(s->a, a) && date_picker_value(s->b, b)) {
                if (compare_date(a, b) > 0) {
                    if (LOWORD(w) == 1) {
                        if (!set_date_picker(s->b, a)) {
                            set_date_picker(s->a, s->first);
                            return 0;
                        }
                        b = a;
                    } else {
                        if (!set_date_picker(s->a, b)) {
                            set_date_picker(s->b, s->last);
                            return 0;
                        }
                        a = b;
                    }
                }
                s->first = a;
                s->last = b;
                SendMessageW(GetParent(h), WM_COMMAND,
                             MAKEWPARAM(GetDlgCtrlID(h), GDI_ENGINE_DATE_RANGE_CHANGED),
                             reinterpret_cast<LPARAM>(h));
            }
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            auto t = theme_for_window(h);
            auto d = window_dpi(h);
            fill(dc, r, t.background);
            DrawContext c(dc, d, t);
            int mid = (r.bottom - scale(4, d)) / 2;
            c.text({0, 0, scale(45, d), mid}, L"Desde", s->font, t.text);
            c.text({0, mid + scale(4, d), scale(45, d), r.bottom}, L"Hasta", s->font, t.text);
        });
        return 0;
    }
    case WM_NCDESTROY:
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        delete s;
        return DefWindowProcW(h, m, w, l);
    default:
        if (m == gdi_engine_theme_changed()) {
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}
}

inline HWND create_date_range(HWND p, int id, CalendarDate first, CalendarDate last) noexcept {
    if (!valid_date(first) || !valid_date(last) || compare_date(first, last) > 0)
        return nullptr;
    range_date_detail::State s{first, last};
    WNDCLASSW wc{};
    wc.lpfnWndProc = range_date_detail::proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = range_date_detail::cls;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;
    return CreateWindowExW(WS_EX_CONTROLPARENT, wc.lpszClassName, L"Intervalo de fechas",
                           WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 1, 1, p,
                           reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, &s);
}

inline bool date_range_value(HWND h, CalendarDate &first, CalendarDate &last) noexcept {
    wchar_t cls[64]{};
    if (!GetClassNameW(h, cls, 64) || wcscmp(cls, range_date_detail::cls) != 0)
        return false;
    auto s = reinterpret_cast<range_date_detail::State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (!s)
        return false;
    first = s->first;
    last = s->last;
    return true;
}
}
