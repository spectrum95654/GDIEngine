#include "GDICurve.hpp"
#include "GDIStroke.hpp"
#include <cwchar>

namespace gdi_engine {
CurvePlot thermal_plot(RECT r, unsigned dpi) noexcept {
    return thermal_chart_layout(r.left, r.top, r.right, r.bottom, dpi);
}

void draw_thermal_curves(HDC dc, RECT rc, unsigned dpi, HFONT font, const Theme &theme,
                         const ThermalCurve &cpu, const ThermalCurve &gpu, bool gpu_selected, unsigned mask,
                         const std::array<CurveMarker, 3> &markers, StrokeStyle active,
                         StrokeStyle inactive) noexcept {
    if (!dc || !RectVisible(dc, &rc))
        return;
    DcState state(dc);
    if (!state)
        return;
    IntersectClipRect(dc, rc.left, rc.top, rc.right, rc.bottom);
    fill(dc, rc, theme.surface);
    auto p = thermal_plot(rc, dpi);
    if (!p.valid())
        return;
    auto px = [dpi](int n) { return scale(n, dpi); };
    if (font)
        SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, theme.muted);
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCPenColor(dc, theme.border);
    wchar_t text[96]{};
    for (unsigned v = 0; v <= 100; v += 20) {
        int yy = p.y(v);
        MoveToEx(dc, p.left, yy, nullptr);
        LineTo(dc, p.right, yy);
        swprintf_s(text, 96, L"%u%%", v);
        RECT axis{rc.left, yy - px(8), p.left - px(3), yy + px(8)};
        DrawTextW(dc, text, -1, &axis, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    for (unsigned t = 30; t <= 100; t += 10) {
        int xx = p.x(t);
        MoveToEx(dc, xx, p.bottom, nullptr);
        LineTo(dc, xx, p.top);
        swprintf_s(text, 96, L"%u°", t);
        TextOutW(dc, xx - px(10), p.bottom + px(3), text, lstrlenW(text));
    }
    auto coord = [&](unsigned t, unsigned v) {
        return StrokePoint{p.left + (double(p.right) - p.left) * (std::clamp(t, 30u, 100u) - 30) / 70.0,
                           p.bottom - (double(p.bottom) - p.top) * std::min(v, 100u) / 100.0};
    };
    auto curve = [&](const ThermalCurve &c, COLORREF col, bool selected) {
        if (!c.valid())
            return;
        {
            SmoothStroke stroke(dc, rc, dpi, col, selected ? active : inactive);
            for (std::size_t i = 0; i < c.count; ++i)
                stroke.point(coord(c.points[i].t, c.points[i].v));
        }
        if (selected) {
            SmoothStroke dots(dc, rc, dpi, col, {8, active.antialias});
            for (std::size_t i = 0; i < c.count; ++i)
                dots.dot(coord(c.points[i].t, c.points[i].v));
        }
    };
    const COLORREF orange = (mask & 1) ? thermal_curve_palette.cpu : RGB(194, 168, 151),
                   blue = (mask & 2) ? thermal_curve_palette.gpu : RGB(159, 181, 202);
    curve(gpu_selected ? cpu : gpu, gpu_selected ? orange : blue, false);
    curve(gpu_selected ? gpu : cpu, gpu_selected ? blue : orange, true);
    for (std::size_t i = 0; i < markers.size(); ++i) {
        const auto &m = markers[i];
        if (!m.label)
            continue;
        SetTextColor(dc, m.color);
        const auto cell = thermal_legend_cell(p, rc.top, dpi, static_cast<unsigned>(i));
        RECT label{cell.left, cell.top, cell.right, cell.bottom};
        if (m.temperature)
            swprintf_s(text, 96, L"%.70ls: %u °C", m.label, m.temperature);
        else
            swprintf_s(text, 96, L"%.70ls: —", m.label);
        DrawTextW(dc, text, -1, &label,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (!m.temperature)
            continue;
        const int xx = p.x(m.temperature);
        GdiOwner<HPEN> dash(CreatePen(PS_DOT, 1, m.color));
        {
            DcState guard(dc);
            if (guard && dash) {
                SelectObject(dc, dash.get());
                MoveToEx(dc, xx, p.top, nullptr);
                LineTo(dc, xx, p.bottom);
            }
        }
        if (m.accepted <= 100 || m.preview <= 100) {
            int y = p.y(m.accepted <= 100 ? m.accepted : m.preview);
            {
                SmoothStroke dot(dc, rc, dpi, m.color, {10, active.antialias});
                dot.dot({double(xx), double(y)});
            }
            if (m.accepted > 100) {
                SmoothStroke inner(dc, rc, dpi, theme.surface, {7, active.antialias});
                inner.dot({double(xx), double(y)});
            }
            if (m.accepted <= 100) {
                swprintf_s(text, 96, L"%u %%", m.accepted);
                TextOutW(dc, xx + px(54) > rc.right ? xx - px(48) : xx + px(9), y - px(8), text,
                         lstrlenW(text));
            }
        }
    }
}
}

#include "GDITheme.hpp"
#include <commctrl.h>
#include <windowsx.h>
#include <new>

namespace gdi_engine {
namespace {
constexpr UINT_PTR curve_id = 0x6A5;

struct Editor {
    ThermalCurve first, second, before;
    bool gpu = false, changed = false, editable = true;
    std::array<CurveMarker, 3> markers{};
    wchar_t labels[3][71]{};
    unsigned mask = 3;
    int drag = -1, selected = -1;
    HFONT font = nullptr;
    CurveAlternatePainter alternate = nullptr;
    void *context = nullptr;
};

LRESULT CALLBACK curve_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

Editor *editor(HWND h) {
    DWORD_PTR p = 0;
    return h && GetWindowThreadProcessId(h, nullptr) == GetCurrentThreadId() &&
                   GetWindowSubclass(h, curve_proc, curve_id, &p)
               ? reinterpret_cast<Editor *>(p)
               : nullptr;
}

ThermalCurve &active(Editor &s) {
    return s.gpu ? s.second : s.first;
}

CurvePlot plot(HWND h) {
    RECT r{};
    GetClientRect(h, &r);
    return thermal_plot(r, window_dpi(h));
}

void notify(HWND h) {
    SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), GDI_ENGINE_CURVE_CHANGED),
                 reinterpret_cast<LPARAM>(h));
}

void paint_editor(HWND h, HDC dc, Editor &s) {
    if (!dc)
        return;
    RECT r{};
    GetClientRect(h, &r);
    auto t = theme_for_window(h);
    if (s.alternate) {
        s.alternate(dc, r, window_dpi(h), s.font, t, s.context);
        return;
    }
    auto markers = s.markers;
    for (auto &m : markers)
        if (m.preview_curve >= 0 && m.preview_curve < 2)
            m.preview = (s.mask & (1u << m.preview_curve))
                            ? (m.preview_curve ? s.second : s.first).interpolate(m.temperature)
                            : 127;
    draw_thermal_curves(dc, r, window_dpi(h), s.font, t, s.first, s.second, s.gpu, s.mask, markers);
    if (s.editable && keyboard_focus_visible(h) && s.selected >= 0 &&
        static_cast<std::size_t>(s.selected) < active(s).count) {
        auto p = plot(h);
        auto point = active(s).points[s.selected];
        if (p.valid()) {
            int n = scale(7, window_dpi(h)), x = p.x(point.t), y = p.y(point.v);
            RECT f{x - n, y - n, x + n, y + n};
            paint_focus_outline(dc, f, window_dpi(h), t.accent);
        }
    }
}

void move_drag(HWND h, Editor &s, int x, int y) {
    auto p = plot(h);
    if (s.drag < 0 || !p.valid())
        return;
    auto &c = active(s);
    auto old = c.points[s.drag];
    if (c.move(s.drag, p.temp(x), p.value(y)) &&
        (old.t != c.points[s.drag].t || old.v != c.points[s.drag].v)) {
        s.changed = true;
        InvalidateRect(h, nullptr, FALSE);
    }
}

void cancel_drag(HWND h, Editor &s) {
    if (s.drag >= 0) {
        active(s) = s.before;
        s.drag = -1;
        s.changed = false;
        InvalidateRect(h, nullptr, FALSE);
    }
    if (GetCapture() == h)
        ReleaseCapture();
}

LRESULT CALLBACK curve_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    auto &s = *reinterpret_cast<Editor *>(data);
    switch (m) {
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, curve_proc, id);
        delete &s;
        return DefSubclassProc(h, m, w, l);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PaintScope p(h);
        paint_frame(h, p.dc(), [&](HDC dc) { paint_editor(h, dc, s); });
        return 0;
    }
    case WM_PRINTCLIENT:
        paint_frame(h, reinterpret_cast<HDC>(w), [&](HDC dc) { paint_editor(h, dc, s); });
        return 0;
    case WM_GETFONT:
        return reinterpret_cast<LRESULT>(s.font);
    case WM_SETFONT:
        s.font = reinterpret_cast<HFONT>(w);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
    case WM_LBUTTONDOWN:
        if (!s.alternate && s.editable && IsWindowEnabled(h)) {
            SetFocus(h);
            if (editor(h) != &s)
                return 0;
            auto p = plot(h);
            int hit = p.hit(active(s), GET_X_LPARAM(l), GET_Y_LPARAM(l), scale(12, window_dpi(h)));
            s.selected = hit;
            if (hit >= 0) {
                SetCapture(h);
                if (GetCapture() == h) {
                    s.before = active(s);
                    s.drag = hit;
                    s.changed = false;
                }
            }
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSEMOVE:
        if (s.drag >= 0 && GetCapture() == h)
            move_drag(h, s, GET_X_LPARAM(l), GET_Y_LPARAM(l));
        return 0;
    case WM_LBUTTONUP:
        if (s.drag >= 0 && GetCapture() == h) {
            move_drag(h, s, GET_X_LPARAM(l), GET_Y_LPARAM(l));
            bool changed = s.changed;
            s.drag = -1;
            s.changed = false;
            ReleaseCapture();
            if (changed && editor(h) == &s)
                notify(h);
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (s.drag >= 0) {
            active(s) = s.before;
            s.drag = -1;
            s.changed = false;
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    case WM_CANCELMODE:
        cancel_drag(h, s);
        return 0;
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONUP:
        if (!s.alternate && s.editable && IsWindowEnabled(h) && s.drag < 0) {
            auto p = plot(h);
            int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
            if (!p.valid() || x < p.left || x > p.right || y < p.top || y > p.bottom)
                return 0;
            int hit = p.hit(active(s), x, y, scale(12, window_dpi(h)));
            bool changed = m == WM_LBUTTONDBLCLK ? hit < 0 && active(s).add(p.temp(x), p.value(y))
                                                 : hit >= 0 && active(s).remove(hit);
            if (changed) {
                s.selected = -1;
                InvalidateRect(h, nullptr, FALSE);
                notify(h);
            }
        }
        return 0;
    case WM_KEYDOWN:
        if (w == VK_ESCAPE && s.drag >= 0) {
            cancel_drag(h, s);
            return 0;
        }
        if (!s.alternate && s.editable && IsWindowEnabled(h) && s.drag < 0) {
            auto &c = active(s);
            if (w == VK_LEFT || w == VK_RIGHT) {
                s.selected =
                    std::clamp(s.selected + (w == VK_RIGHT ? 1 : -1), 0, static_cast<int>(c.count) - 1);
                InvalidateRect(h, nullptr, FALSE);
                return 0;
            }
            if (s.selected >= 0) {
                auto i = static_cast<std::size_t>(s.selected);
                auto point = c.points[i];
                bool changed = false;
                if (w == VK_UP || w == VK_DOWN) {
                    c.move(i, point.t, w == VK_UP ? std::min(100u, point.v + 1) : point.v ? point.v - 1 : 0);
                    changed = point.v != c.points[i].v;
                } else if (w == VK_DELETE) {
                    changed = c.remove(i);
                    if (changed)
                        s.selected = -1;
                }
                if (changed) {
                    InvalidateRect(h, nullptr, FALSE);
                    notify(h);
                    return 0;
                }
            }
        }
        break;
    case WM_ENABLE:
        if (!w) {
            cancel_drag(h, s);
            if (editor(h) != &s)
                return 0;
        }
        [[fallthrough]];
    case WM_SIZE:
    case WM_DPICHANGED_AFTERPARENT:
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_SETTINGCHANGE:
    case WM_SYSCOLORCHANGE:
    case WM_THEMECHANGED:
        InvalidateRect(h, nullptr, FALSE);
        break;
    default:
        if (m == gdi_engine_theme_changed())
            InvalidateRect(h, nullptr, FALSE);
        break;
    }
    return DefSubclassProc(h, m, w, l);
}
}

HWND create_curve_editor(HWND parent, int id, const ThermalCurve &first,
                         const ThermalCurve &second) noexcept {
    if (!parent || id < 1 || id > 65535 || GetDlgItem(parent, id) ||
        GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId() || !first.valid() ||
        !second.valid())
        return nullptr;
    auto s = new (std::nothrow) Editor;
    if (!s)
        return nullptr;
    s->first = first;
    s->second = second;
    auto h = CreateWindowExW(0, L"STATIC", L"Curvas", WS_CHILD | WS_VISIBLE | WS_TABSTOP | SS_NOTIFY, 0, 0, 1,
                             1, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             GetModuleHandleW(nullptr), nullptr);
    if (!h || !SetWindowSubclass(h, curve_proc, curve_id, reinterpret_cast<DWORD_PTR>(s))) {
        if (h)
            DestroyWindow(h);
        delete s;
        return nullptr;
    }
    s->font = reinterpret_cast<HFONT>(SendMessageW(parent, WM_GETFONT, 0, 0));
    if (!s->font)
        s->font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    return h;
}

bool set_curve_editor(HWND h, const ThermalCurve &a, const ThermalCurve &b, bool second,
                      unsigned mask) noexcept {
    auto s = editor(h);
    if (!s || !a.valid() || !b.valid())
        return false;
    cancel_drag(h, *s);
    if (editor(h) != s)
        return false;
    s->first = a;
    s->second = b;
    s->gpu = second;
    s->mask = mask & 3;
    s->selected = -1;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool get_curve_editor(HWND h, ThermalCurve &a, ThermalCurve &b) noexcept {
    auto s = editor(h);
    if (!s)
        return false;
    a = s->first;
    b = s->second;
    return true;
}

bool set_curve_editor_markers(HWND h, const std::array<CurveMarker, 3> &m) noexcept {
    auto s = editor(h);
    if (!s)
        return false;
    for (std::size_t i = 0; i < m.size(); ++i) {
        s->markers[i] = m[i];
        if (m[i].label) {
            wcsncpy_s(s->labels[i], 71, m[i].label, _TRUNCATE);
            s->markers[i].label = s->labels[i];
        }
    }
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool set_curve_editor_alternate(HWND h, CurveAlternatePainter painter, void *context) noexcept {
    auto s = editor(h);
    if (!s)
        return false;
    cancel_drag(h, *s);
    if (editor(h) != s)
        return false;
    s->alternate = painter;
    s->context = painter ? context : nullptr;
    s->selected = -1;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}

bool set_curve_editor_editable(HWND h, bool editable) noexcept {
    auto s = editor(h);
    if (!s)
        return false;
    if (!editable) {
        cancel_drag(h, *s);
        if (editor(h) != s)
            return false;
        s->selected = -1;
    }
    s->editable = editable;
    InvalidateRect(h, nullptr, FALSE);
    return true;
}
}
