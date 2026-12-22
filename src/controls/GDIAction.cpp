#include "GDIAction.hpp"
#include "GDISelection.hpp"
#include <commctrl.h>
#include <cwchar>
#include <new>

namespace gdi_engine {
namespace {
constexpr UINT_PTR hover_id = 0x4E434941u;

LRESULT CALLBACK hover_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR hot) {
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, hover_proc, id);
        return DefSubclassProc(h, m, w, l);
    }
    bool next = hot != 0;
    if (m == WM_MOUSEMOVE && !next && IsWindowEnabled(h)) {
        TRACKMOUSEEVENT t{sizeof(t), TME_LEAVE, h, 0};
        next = TrackMouseEvent(&t) != FALSE;
    } else if (m == WM_MOUSELEAVE || m == WM_CANCELMODE || (m == WM_ENABLE && !w))
        next = false;
    if (next != (hot != 0)) {
        SetWindowSubclass(h, hover_proc, id, next ? 1 : 0);
        InvalidateRect(h, nullptr, FALSE);
    }
    return DefSubclassProc(h, m, w, l);
}

COLORREF native(std::uint32_t c) noexcept {
    return RGB((c >> 16) & 255, (c >> 8) & 255, c & 255);
}

int text_width(HDC dc, const wchar_t *label) noexcept {
    SIZE extent{};
    if (label)
        GetTextExtentPoint32W(dc, label, static_cast<int>(std::wcslen(label)), &extent);
    return std::max(0, static_cast<int>(extent.cx));
}

// Compile only selected geometry branches; aliases share the same path.
void draw_action(GlyphCanvas &c, Action a) noexcept {
    using I = action_geometry::ActionIcon;
    using action_geometry::action_glyph;
    switch (a) {
#if GDI_ENGINE_ACTION_Accept || GDI_ENGINE_ACTION_Yes || GDI_ENGINE_ACTION_Apply
#if GDI_ENGINE_ACTION_Accept
    case Action::Accept:
#endif
#if GDI_ENGINE_ACTION_Yes
    case Action::Yes:
#endif
#if GDI_ENGINE_ACTION_Apply
    case Action::Apply:
#endif
        action_glyph<I::Check>(c);
        break;
#endif
#if GDI_ENGINE_ACTION_Cancel || GDI_ENGINE_ACTION_No || GDI_ENGINE_ACTION_Close
#if GDI_ENGINE_ACTION_Cancel
    case Action::Cancel:
#endif
#if GDI_ENGINE_ACTION_No
    case Action::No:
#endif
#if GDI_ENGINE_ACTION_Close
    case Action::Close:
#endif
        action_glyph<I::Cancel>(c);
        break;
#endif
#if GDI_ENGINE_ACTION_Save
    case Action::Save:
        action_glyph<I::Save>(c);
        break;
#endif
#if GDI_ENGINE_ACTION_Restore
    case Action::Restore:
        action_glyph<I::Reset>(c);
        break;
#endif
#if GDI_ENGINE_ACTION_Refresh
    case Action::Refresh:
        action_glyph<I::Refresh>(c);
        break;
#endif
#if GDI_ENGINE_ACTION_Import
    case Action::Import:
        action_glyph<I::Import>(c);
        break;
#endif
#if GDI_ENGINE_ACTION_Export
    case Action::Export:
        action_glyph<I::Export>(c);
        break;
#endif
#if GDI_ENGINE_ACTION_Delete
    case Action::Delete:
        action_glyph<I::Trash>(c);
        break;
#endif
    default:
        break;
    }
}
}

bool action_available(Action a) noexcept {
    switch (a) {
#define GDI_ENGINE_ACTION_CASE(name)                                                                         \
    case Action::name:                                                                                       \
        return GDI_ENGINE_ACTION_##name != 0;
        GDI_ENGINE_ACTION_CASE(Accept)
        GDI_ENGINE_ACTION_CASE(Cancel)
        GDI_ENGINE_ACTION_CASE(Yes)
        GDI_ENGINE_ACTION_CASE(No)
        GDI_ENGINE_ACTION_CASE(Apply)
        GDI_ENGINE_ACTION_CASE(Close) GDI_ENGINE_ACTION_CASE(Save) GDI_ENGINE_ACTION_CASE(Restore)
            GDI_ENGINE_ACTION_CASE(Refresh) GDI_ENGINE_ACTION_CASE(Import) GDI_ENGINE_ACTION_CASE(Export)
                GDI_ENGINE_ACTION_CASE(Delete)
#undef GDI_ENGINE_ACTION_CASE
    }
    return false;
}

bool track_action_hover(HWND h) noexcept {
    if (!h)
        return false;
    DWORD_PTR data = 0;
    if (GetWindowSubclass(h, hover_proc, hover_id, &data))
        return true;
    return SetWindowSubclass(h, hover_proc, hover_id, 0) != FALSE;
}

int measure_action_button(HDC dc, HFONT font, const wchar_t *label, unsigned dpi) noexcept {
    DcState s(dc);
    if (!s)
        return scale(action_min_width, dpi);
    if (font)
        SelectObject(dc, font);
    return action_width(text_width(dc, label), dpi);
}

namespace {
struct PresentationPaint {
    const ActionPresentation *presentation;
    unsigned dpi;
};

void presentation_icon(HDC dc, RECT r, COLORREF ink, COLORREF paper, const void *context) noexcept {
    const auto &ctx = *static_cast<const PresentationPaint *>(context);
    const auto &p = *ctx.presentation;
    const int n = r.right - r.left;
    if (p.loading) {
        paint_loading_indicator(dc, r, ctx.dpi, ink, paper, mix_color(paper, ink, 22), p.loading_style,
                                loading_phase(GetTickCount64(), p.loading_style));
        return;
    }
    if (p.painter)
        p.painter(dc, r, ink, paper);
    else if (p.custom_glyph == Glyph::Count) {
        detail::cached_geometry(
            dc, r.left + n / 2, r.top + n / 2, n,
            {detail::IconFamily::Action, static_cast<unsigned>(action_spec(p.glyph).icon)}, ink, paper,
            [&](GlyphCanvas &c) { draw_action(c, p.glyph); });
    } else
        draw_ui_glyph(dc, r.left + n / 2, r.top + n / 2, n, p.custom_glyph, ink, paper);
}
}

void paint_action_button(const DRAWITEMSTRUCT &d, const Theme &t, HFONT font,
                         ActionPresentation presentation) noexcept {
    const auto action = presentation.glyph;
    if (!d.hDC)
        return;
    auto dpi = window_dpi(d.hwndItem);
    const auto r = d.rcItem;
    if (r.right <= r.left || r.bottom <= r.top)
        return;
    DWORD_PTR hot = 0;
    GetWindowSubclass(d.hwndItem, hover_proc, hover_id, &hot);
    const bool dark = GetRValue(t.background) < 128;
    const auto state = action_state((d.itemState & ODS_DISABLED) != 0, (d.itemState & ODS_SELECTED) != 0,
                                    hot != 0 || (d.itemState & ODS_HOTLIGHT) != 0);
    const auto p = presentation.selected ? selected_action_palette(dark, state)
                                         : action_palette(dark, presentation.role, state);
    const auto paper = native(p.paper), ink = native(p.ink);
    const auto default_icon_ink =
        presentation.role == ActionRole::Primary && state != ActionState::Disabled ? native(p.border) : ink;
    const auto icon_ink = presentation.icon_color != CLR_INVALID && state != ActionState::Disabled
                              ? presentation.icon_color
                              : default_icon_ink;
    wchar_t text[256]{};
    if (presentation.show_text)
        GetWindowTextW(d.hwndItem, text, 256);
    const bool available =
        presentation.loading ||
        (presentation.show_icon &&
         (presentation.painter ||
          (presentation.custom_glyph == Glyph::Count ? action_available(action)
                                                     : basic_glyph_available(presentation.custom_glyph))));
    const bool focused = keyboard_focus_visible(d);
    const auto colors =
        t.selected_text != CLR_INVALID
            ? control_colors(t, {state == ActionState::Disabled, state == ActionState::Hover,
                                 state == ActionState::Pressed, focused, presentation.selected})
            : ControlColors{paper, native(p.border), ink};
    PresentationPaint context{&presentation, dpi};
    auto host = t;
    host.background = control_background(d.hwndItem, t.background);
    if (presentation.sample_color != CLR_INVALID) {
        paint_colored_button(d.hDC, r, dpi, host, font, text, presentation.layout, presentation.sample_color,
                             presentation.color_style,
                             {state == ActionState::Disabled, state == ActionState::Hover,
                              state == ActionState::Pressed, focused, presentation.selected});
        return;
    }
    const auto trailing =
        presentation.trailing_painter
            ? action_trailing_layout({int(r.left), int(r.top), int(r.right - r.left), int(r.bottom - r.top)},
                                     dpi, presentation.trailing_size, presentation.layout.padding,
                                     presentation.layout.gap)
            : ActionTrailingLayout{{int(r.left), int(r.top), int(r.right - r.left), int(r.bottom - r.top)},
                                   {}};
    auto rect = [](Box b) -> RECT { return {b.x, b.y, b.x + b.width, b.y + b.height}; };
    const auto content = rect(trailing.content);
    paint_button_surface(d.hDC, r, dpi, host, font, text, presentation.layout, colors,
                         t.selected_text != CLR_INVALID ? colors.ink : icon_ink, focused,
                         available ? presentation_icon : nullptr, &context, &content);
    if (presentation.trailing_painter && trailing.indicator.width)
        presentation.trailing_painter(d.hDC, rect(trailing.indicator), colors.ink, colors.paper);
}

void paint_action_button(const DRAWITEMSTRUCT &d, const Theme &t, HFONT font, Action a) noexcept {
    paint_action_button(d, t, font, ActionPresentation{a, action_spec(a).role, true, true});
}

namespace {
constexpr UINT_PTR action_button_id = 0x4C474142, action_parent_id = 0x4C474150;

// Only the factory's live HWND manages an animation. Offscreen paint APIs remain side-effect free.
void sync_action_loading(const DRAWITEMSTRUCT &d, HFONT font, const ActionPresentation &p) noexcept {
    if (!p.loading || p.sample_color != CLR_INVALID)
        return;
    DcState guard(d.hDC);
    if (!guard)
        return;
    if (font)
        SelectObject(d.hDC, font);
    wchar_t text[256]{};
    if (p.show_text)
        GetWindowTextW(d.hwndItem, text, 256);
    SIZE ext{};
    TEXTMETRICW tm{};
    GetTextMetricsW(d.hDC, &tm);
    if (*text)
        GetTextExtentPoint32W(d.hDC, text, lstrlenW(text), &ext);
    auto r = d.rcItem;
    const auto dpi = window_dpi(d.hwndItem);
    Box bounds{int(r.left), int(r.top), int(r.right - r.left), int(r.bottom - r.top)};
    if (p.trailing_painter)
        bounds = action_trailing_layout(bounds, dpi, p.trailing_size, p.layout.padding, p.layout.gap).content;
    auto b = action_content(bounds, int(ext.cx), int(tm.tmHeight), dpi, p.layout, true, *text != 0).icon;
    set_loading_animation(d.hwndItem, b.width > 0, {b.x, b.y, b.x + b.width, b.y + b.height},
                          p.loading_style);
}

LRESULT CALLBACK action_button_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, action_button_proc, id);
        delete reinterpret_cast<ActionPresentation *>(data);
        return DefSubclassProc(h, m, w, l);
    }
    if (m == WM_ENABLE || m == WM_SETFONT || m == WM_SETTEXT || m == gdi_engine_theme_changed())
        InvalidateRect(h, nullptr, FALSE);
    return DefSubclassProc(h, m, w, l);
}

LRESULT CALLBACK action_parent_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY)
        RemoveWindowSubclass(h, action_parent_proc, id);
    if (m == WM_DRAWITEM && l) {
        auto &d = *reinterpret_cast<DRAWITEMSTRUCT *>(l);
        DWORD_PTR data = 0;
        if (d.CtlType == ODT_BUTTON &&
            GetWindowSubclass(d.hwndItem, action_button_proc, action_button_id, &data)) {
            auto p = *reinterpret_cast<const ActionPresentation *>(data);
            auto font = reinterpret_cast<HFONT>(SendMessageW(d.hwndItem, WM_GETFONT, 0, 0));
            if (!font)
                font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
            sync_action_loading(d, font, p);
            paint_region(d.hDC, d.rcItem, [&](HDC dc) {
                auto item = d;
                item.hDC = dc;
                paint_action_button(item, theme_for_window(item.hwndItem), font, p);
            });
            return TRUE;
        }
    }
    return DefSubclassProc(h, m, w, l);
}
}

HWND create_action_button(HWND parent, int id, const wchar_t *text, ActionPresentation p) noexcept {
    if (!parent || id < 1 || id > 65535 || GetDlgItem(parent, id) ||
        GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId())
        return nullptr;
    if (!SetWindowSubclass(parent, action_parent_proc, action_parent_id, 0))
        return nullptr;
    auto h = CreateWindowW(L"BUTTON", text ? text : L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
                           0, 1, 1, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                           GetModuleHandleW(nullptr), nullptr);
    if (!h)
        return nullptr;
    auto data = new (std::nothrow) ActionPresentation(p);
    if (!data) {
        DestroyWindow(h);
        return nullptr;
    }
    if (!SetWindowSubclass(h, action_button_proc, action_button_id, reinterpret_cast<DWORD_PTR>(data))) {
        delete data;
        DestroyWindow(h);
        return nullptr;
    }
    if (!track_action_hover(h)) {
        DestroyWindow(h);
        return nullptr;
    }
    return h;
}

bool set_action_presentation(HWND h, const ActionPresentation &p) noexcept {
    DWORD_PTR data = 0;
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId() ||
        !GetWindowSubclass(h, action_button_proc, action_button_id, &data))
        return false;
    *reinterpret_cast<ActionPresentation *>(data) = p;
    if (!p.loading || p.sample_color != CLR_INVALID)
        set_loading_animation(h, false);
    InvalidateRect(h, nullptr, FALSE);
    return true;
}
}
