#pragma once
// Optional composite adapters built entirely from existing GDIEngine controls.
// A parent owns the host; child content HWNDs remain valid until host destruction.
#include "GDIWidgets.hpp"
#include "GDIScrollBar.hpp"
#include "GDIControls.hpp"
#include "GDIResources.hpp"
#include <array>
#include <vector>
#include <memory>
#include <new>
#include <windowsx.h>

namespace gdi_engine {
enum class StudioContainer { Group, Split, Scroll, Accordion };

namespace studio_container_detail {
inline constexpr wchar_t host_class[] = L"GDI.Studio.Container",
                         panel_class[] = L"GDI.Studio.Container.Panel";

struct State {
    StudioContainer type;
    std::wstring label;
    std::array<HWND, 2> panels{}, toggles{};
    HWND splitter{}, viewport{};
    ScrollBar vertical;
    HFONT font{};
    int content_height = 260;
};

struct AnchorChild {
    int id;
    Box bounds, base;
    unsigned anchors;
};

struct PanelState {
    std::vector<AnchorChild> anchors;
};

inline void layout_anchors(HWND h, PanelState &state) {
    RECT r{};
    GetClientRect(h, &r);
    auto d = window_dpi(h);
    LiveLayoutScope live;
    ChildLayoutBatch batch(h);
    for (auto &entry : state.anchors)
        if (auto child = GetDlgItem(h, entry.id)) {
            auto p = [d](int v) { return scale(v, d); };
            auto b = entry.bounds;
            auto a = anchored_layout({p(b.x), p(b.y), p(b.width), p(b.height)},
                                     {0, 0, p(entry.base.width), p(entry.base.height)},
                                     {0, 0, int(r.right), int(r.bottom)}, entry.anchors);
            batch.set(child, a.x, a.y, a.width, a.height);
        }
    batch.commit();
}

inline LRESULT CALLBACK panel_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_NCDESTROY) {
        delete reinterpret_cast<PanelState *>(GetWindowLongPtrW(h, GWLP_USERDATA));
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        return DefWindowProcW(h, m, w, l);
    }
    if (m == WM_SIZE || m == WM_DPICHANGED_AFTERPARENT) {
        if (auto state = reinterpret_cast<PanelState *>(GetWindowLongPtrW(h, GWLP_USERDATA)))
            layout_anchors(h, *state);
        return 0;
    }
    if (m == WM_COMMAND || m == WM_NOTIFY || m == WM_HSCROLL || m == WM_VSCROLL)
        return SendMessageW(GetParent(h), m, w, l);
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_PAINT) {
        PaintScope p(h);
        if (p.dc())
            fill(p.dc(), p.dirty(), theme_for_window(h).surface);
        return 0;
    }
    if (m == WM_CTLCOLORSTATIC) {
        auto dc = reinterpret_cast<HDC>(w);
        auto t = theme_for_window(h);
        SetTextColor(dc, t.text);
        SetBkColor(dc, t.surface);
        SetDCBrushColor(dc, t.surface);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    if (m == WM_MOUSEWHEEL) {
        return SendMessageW(GetParent(h), m, w, l);
    }
    if (m == gdi_engine_theme_changed()) {
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

inline HWND panel(HWND parent, int id) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = panel_proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = panel_class;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return nullptr;
    return CreateWindowExW(WS_EX_CONTROLPARENT, panel_class, L"",
                           WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 1, 1, parent,
                           reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, nullptr);
}

inline void layout(HWND h, State &s) {
    RECT r{};
    GetClientRect(h, &r);
    auto d = window_dpi(h);
    auto p = [d](int v) { return scale(v, d); };
    int w = std::max(1, int(r.right)), ht = std::max(1, int(r.bottom)), g = p(4);
    LiveLayoutScope live;
    switch (s.type) {
    case StudioContainer::Group:
        place(s.panels[0], g, p(23), std::max(1, w - 2 * g), std::max(1, ht - p(27)));
        break;
    case StudioContainer::Split:
        layout_splitter(s.splitter, {g, g, std::max(g, w - g), std::max(g, ht - g)});
        break;
    case StudioContainer::Scroll: {
        int ch = p(s.content_height), vw = std::max(1, w - (ch > ht ? p(14) : 0));
        place(s.viewport, 0, 0, vw, ht);
        s.vertical.place(vw, 0, ht, d);
        s.vertical.set_range(ch, ht, p(24));
        place(s.panels[0], 0, -s.vertical.position(), vw, std::max(ch, ht));
        break;
    }
    case StudioContainer::Accordion: {
        int row = p(28), y = g;
        int open = int(toggle_value(s.toggles[0])) + int(toggle_value(s.toggles[1]));
        int content = open ? std::max(1, (ht - 2 * row - 4 * g) / open) : 1;
        ChildLayoutBatch b(h);
        for (int i = 0; i < 2; ++i) {
            b.set(s.toggles[i], g, y, std::max(1, w - 2 * g), row);
            y += row + g;
            bool shown = toggle_value(s.toggles[i]);
            if (shown) {
                b.set(s.panels[i], g, y, std::max(1, w - 2 * g), content);
                y += content + g;
            } else
                b.hide(s.panels[i]);
        }
        b.commit();
        break;
    }
    }
    InvalidateRect(h, nullptr, FALSE);
}

inline LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto s = reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (m == WM_NCCREATE) {
        try {
            auto cfg = static_cast<State *>(reinterpret_cast<CREATESTRUCTW *>(l)->lpCreateParams);
            s = new State{cfg->type, cfg->label};
        } catch (...) {
            return FALSE;
        }
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(h, m, w, l);
    switch (m) {
    case WM_CREATE:
        if (s->type == StudioContainer::Scroll) {
            s->viewport = panel(h, 10);
            if (!s->viewport || !s->vertical.create(h, 11, Axis::Vertical))
                return -1;
            s->panels[0] = panel(s->viewport, 1);
        } else {
            s->panels[0] = panel(h, 1);
            if (s->type == StudioContainer::Split || s->type == StudioContainer::Accordion)
                s->panels[1] = panel(h, 2);
        }
        if (!s->panels[0])
            return -1;
        if (s->type == StudioContainer::Split) {
            if (!s->panels[1])
                return -1;
            s->splitter = create_splitter(h, 3, s->panels[0], s->panels[1], true, 500, 24, 24);
            if (!s->splitter)
                return -1;
        }
        if (s->type == StudioContainer::Accordion) {
            if (!s->panels[1])
                return -1;
            for (int i = 0; i < 2; ++i) {
                s->toggles[i] = create_toggle(h, 4 + i, i ? L"Sección B" : L"Sección A", i == 0);
                if (!s->toggles[i])
                    return -1;
            }
        }
        return 0;
    case WM_SIZE:
    case WM_DPICHANGED_AFTERPARENT:
        layout(h, *s);
        return 0;
    case WM_COMMAND:
        if (s->type == StudioContainer::Accordion && HIWORD(w) == BN_CLICKED &&
            (reinterpret_cast<HWND>(l) == s->toggles[0] || reinterpret_cast<HWND>(l) == s->toggles[1])) {
            layout(h, *s);
            return 0;
        }
        return SendMessageW(GetParent(h), m, w, l);
    case WM_NOTIFY:
        if (s->type == StudioContainer::Scroll && l &&
            reinterpret_cast<NMHDR *>(l)->hwndFrom == s->vertical.hwnd() &&
            reinterpret_cast<NMHDR *>(l)->code == GDI_ENGINE_SCROLL_CHANGED) {
            RECT r{};
            GetClientRect(s->viewport, &r);
            place(s->panels[0], 0, -s->vertical.position(), std::max(1, int(r.right)),
                  std::max(int(r.bottom), scale(s->content_height, window_dpi(h))));
            return 0;
        }
        return SendMessageW(GetParent(h), m, w, l);
    case WM_HSCROLL:
    case WM_VSCROLL:
        return SendMessageW(GetParent(h), m, w, l);
    case WM_MOUSEWHEEL:
        if (s->type == StudioContainer::Scroll && s->vertical.wheel(GET_WHEEL_DELTA_WPARAM(w)))
            return 0;
        break;
    case WM_SETFONT:
        s->font = reinterpret_cast<HFONT>(w);
        for (auto a : s->toggles)
            if (a)
                SendMessageW(a, m, w, l);
        for (auto a : s->panels)
            if (a)
                EnumChildWindows(
                    a,
                    [](HWND c, LPARAM f) -> BOOL {
                        SendMessageW(c, WM_SETFONT, WPARAM(f), FALSE);
                        return TRUE;
                    },
                    LPARAM(w));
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
            auto d = window_dpi(h);
            auto t = theme_for_window(h);
            fill(dc, r, t.background);
            if (s->type == StudioContainer::Group) {
                paint_rounded_frame(dc, r, scale(6, d), t.background, t.surface, t.border);
                DrawContext c(dc, d, t);
                c.text({scale(8, d), 0, r.right - scale(8, d), scale(23, d)}, s->label.c_str(), s->font,
                       t.text);
            }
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

inline State *checked(HWND h) noexcept {
    wchar_t cls[64]{};
    return GetClassNameW(h, cls, 64) && wcscmp(cls, host_class) == 0
               ? reinterpret_cast<State *>(GetWindowLongPtrW(h, GWLP_USERDATA))
               : nullptr;
}
}

inline HWND create_studio_container(HWND parent, int id, StudioContainer type,
                                    const wchar_t *text = L"") noexcept {
    try {
        using namespace studio_container_detail;
        State cfg{type, text ? text : L""};
        WNDCLASSW wc{};
        wc.lpfnWndProc = proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = host_class;
        if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return nullptr;
        return CreateWindowExW(WS_EX_CONTROLPARENT, host_class, text, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                               0, 0, 1, 1, parent, reinterpret_cast<HMENU>(INT_PTR(id)), wc.hInstance, &cfg);
    } catch (...) {
        return nullptr;
    }
}

inline HWND studio_container_content(HWND h, int index = 0) noexcept {
    auto s = studio_container_detail::checked(h);
    return s && index >= 0 && index < 2 ? s->panels[index] : nullptr;
}

inline bool studio_container_anchor(HWND container, int slot, HWND child, Box bounds, Box base,
                                    unsigned anchors) noexcept {
    auto panel = studio_container_content(container, slot);
    if (!panel || !child || GetParent(child) != panel || GetDlgCtrlID(child) < 1 || base.width < 1 ||
        base.height < 1 || bounds.width < 1 || bounds.height < 1 || anchors > 15)
        return false;
    auto state =
        reinterpret_cast<studio_container_detail::PanelState *>(GetWindowLongPtrW(panel, GWLP_USERDATA));
    try {
        if (!state) {
            auto next = std::make_unique<studio_container_detail::PanelState>();
            next->anchors.push_back({GetDlgCtrlID(child), bounds, base, anchors});
            state = next.release();
            SetWindowLongPtrW(panel, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        } else {
            auto id = GetDlgCtrlID(child);
            auto found = std::find_if(state->anchors.begin(), state->anchors.end(),
                                      [&](auto &a) { return a.id == id; });
            if (found == state->anchors.end())
                state->anchors.push_back({id, bounds, base, anchors});
            else
                *found = {id, bounds, base, anchors};
        }
        studio_container_detail::layout_anchors(panel, *state);
        return true;
    } catch (...) {
        return false;
    }
}

inline bool studio_container_height(HWND h, int height) noexcept {
    auto s = studio_container_detail::checked(h);
    if (!s || s->type != StudioContainer::Scroll || height < 32 || height > 4096)
        return false;
    s->content_height = height;
    studio_container_detail::layout(h, *s);
    return true;
}
}
