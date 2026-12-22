#pragma once
#include "GDIControls.hpp"
#include "GDITheme.hpp"
#include "GDITechnicalModel.hpp"
#include <array>
#include <cwchar>
#include <new>

namespace gdi_engine {
inline constexpr unsigned GDI_ENGINE_DATE_CHANGED = 0x7105, GDI_ENGINE_TIME_CHANGED = 0x7106;

namespace date_time_detail {
inline constexpr wchar_t class_name[] = L"GDI.DateTime";

struct State {
    bool time = false;
    CalendarDate date{};
    ClockTime clock{};
    std::array<HWND, 3> fields{};
    HFONT font{};
};

inline State *state(HWND h) noexcept {
    return reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
}

// Bounded stack storage; the dropdown copies the strings before returning.
inline HWND number_field(HWND parent, int id, int first, int count, int selected) noexcept {
    std::array<std::array<wchar_t, 8>, 201> labels{};
    std::array<const wchar_t *, 201> pointers{};
    if (count < 1 || count > 201)
        return nullptr;
    for (int i = 0; i < count; ++i) {
        swprintf_s(labels[i].data(), labels[i].size(), L"%02d", first + i);
        pointers[i] = labels[i].data();
    }
    return create_dropdown(parent, id, pointers.data(), count, selected);
}

inline bool day_field(State &s, CalendarDate d) noexcept {
    std::array<std::array<wchar_t, 4>, 31> labels{};
    std::array<const wchar_t *, 31> pointers{};
    int count = days_in_month(d.year, d.month);
    for (int i = 0; i < count; ++i) {
        swprintf_s(labels[i].data(), labels[i].size(), L"%02d", i + 1);
        pointers[i] = labels[i].data();
    }
    return replace_dropdown_items(s.fields[2], pointers.data(), count, d.day - 1);
}

inline bool update_date(State &s, CalendarDate d) noexcept {
    if (!valid_date(d) || !day_field(s, d))
        return false;
    set_dropdown(s.fields[0], d.year - 1900);
    set_dropdown(s.fields[1], d.month - 1);
    s.date = d;
    return true;
}

inline void layout(HWND h, State &s) noexcept {
    RECT r{};
    GetClientRect(h, &r);
    int n = s.time ? 2 : 3;
    LayoutItem items[3] = {{0, s.time ? 1u : 2u}, {0, 1}, {0, 1}};
    Box boxes[3]{};
    if (!stack_layout({0, 0, int(r.right), int(r.bottom)}, Axis::Horizontal, window_dpi(h), 4, items, boxes,
                      n))
        return;
    LiveLayoutScope scope;
    ChildLayoutBatch batch(h);
    for (int i = 0; i < n; ++i)
        batch.set(s.fields[i], boxes[i].x, boxes[i].y, boxes[i].width, boxes[i].height);
    batch.commit();
}

inline LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = state(h);
    if (m == WM_NCCREATE) {
        auto cfg = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
        s = new (std::nothrow) State(*cfg);
        if (!s)
            return FALSE;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE:
        if (s->time) {
            s->fields[0] = number_field(h, 1, 0, 24, s->clock.hour);
            s->fields[1] = number_field(h, 2, 0, 60, s->clock.minute);
            if (!s->fields[0] || !s->fields[1])
                return -1;
        } else {
            s->fields[0] = number_field(h, 1, 1900, 201, s->date.year - 1900);
            s->fields[1] = number_field(h, 2, 1, 12, s->date.month - 1);
            s->fields[2] = number_field(h, 3, 1, days_in_month(s->date.year, s->date.month), s->date.day - 1);
            if (!s->fields[0] || !s->fields[1] || !s->fields[2])
                return -1;
        }
        return 0;
    case WM_SIZE:
    case WM_DPICHANGED_AFTERPARENT:
        layout(h, *s);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        for (auto f : s->fields)
            if (f)
                SendMessageW(f, m, w, l);
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s->font);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) {
            RECT r{};
            GetClientRect(h, &r);
            fill(dc, r, control_background(h, theme_for_window(h).background));
        });
        return 0;
    }
    case WM_COMMAND:
        if (HIWORD(w) == CBN_SELCHANGE && LOWORD(w) >= 1 && LOWORD(w) <= (s->time ? 2 : 3)) {
            bool changed = false;
            unsigned code = s->time ? GDI_ENGINE_TIME_CHANGED : GDI_ENGINE_DATE_CHANGED;
            if (s->time) {
                ClockTime t{dropdown_value(s->fields[0]), dropdown_value(s->fields[1])};
                if (valid_time(t)) {
                    changed = t.hour != s->clock.hour || t.minute != s->clock.minute;
                    s->clock = t;
                }
            } else {
                CalendarDate d =
                    clamp_date({1900 + dropdown_value(s->fields[0]), 1 + dropdown_value(s->fields[1]),
                                1 + dropdown_value(s->fields[2])});
                changed = d.year != s->date.year || d.month != s->date.month || d.day != s->date.day;
                if (changed && !update_date(*s, d)) {
                    set_dropdown(s->fields[0], s->date.year - 1900);
                    set_dropdown(s->fields[1], s->date.month - 1);
                    set_dropdown(s->fields[2], s->date.day - 1);
                    changed = false;
                }
            }
            if (changed) {
                auto parent = GetParent(h);
                if (parent)
                    SendMessageW(parent, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), code),
                                 reinterpret_cast<LPARAM>(h));
            }
            return 0;
        }
        break;
    case WM_ENABLE:
        for (auto f : s->fields)
            if (f)
                EnableWindow(f, w != 0);
        return 0;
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

inline HWND create(HWND parent, int id, State cfg, const wchar_t *text) noexcept {
    if (!parent || id < 1 || id > 65535 || GetDlgItem(parent, id) ||
        GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId())
        return nullptr;
    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = class_name;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;
    return CreateWindowExW(WS_EX_CONTROLPARENT, class_name, text, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0,
                           0, 1, 1, parent, reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, &cfg);
}

inline State *checked(HWND h) noexcept {
    wchar_t name[32]{};
    return GetClassNameW(h, name, 32) && !wcscmp(name, class_name) ? state(h) : nullptr;
}
}

inline HWND create_date_picker(HWND parent, int id, CalendarDate date = {}) noexcept {
    if (!valid_date(date))
        return nullptr;
    date_time_detail::State s{};
    s.date = date;
    return date_time_detail::create(parent, id, s, L"Fecha (año, mes, día)");
}

inline HWND create_time_picker(HWND parent, int id, ClockTime time = {}) noexcept {
    if (!valid_time(time))
        return nullptr;
    date_time_detail::State s{};
    s.time = true;
    s.clock = time;
    return date_time_detail::create(parent, id, s, L"Hora (HH:MM)");
}

inline bool date_picker_value(HWND h, CalendarDate &value) noexcept {
    auto s = date_time_detail::checked(h);
    if (!s || s->time)
        return false;
    value = s->date;
    return true;
}

inline bool time_picker_value(HWND h, ClockTime &value) noexcept {
    auto s = date_time_detail::checked(h);
    if (!s || !s->time)
        return false;
    value = s->clock;
    return true;
}

inline bool set_date_picker(HWND h, CalendarDate date) noexcept {
    auto s = date_time_detail::checked(h);
    return s && !s->time && date_time_detail::update_date(*s, date);
}

inline bool set_time_picker(HWND h, ClockTime time) noexcept {
    auto s = date_time_detail::checked(h);
    if (!s || !s->time || !valid_time(time))
        return false;
    set_dropdown(s->fields[0], time.hour);
    set_dropdown(s->fields[1], time.minute);
    s->clock = time;
    return true;
}
}
