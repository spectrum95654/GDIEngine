#include "detail/GDIPixelSse2.hpp"
#include "GDIInput.hpp"
#include "GDIColorPicker.hpp"
#include "GDIColorPalette.hpp"
#include "GDITheme.hpp"
#include "GDIAction.hpp"
#include "GDIWindow.hpp"
#include "GDIColorPickerIds.h"

#include <commctrl.h>
#include <windowsx.h>

#include <memory>
#include <stdexcept>
#include <cwchar>

namespace gdi_engine {
namespace {
using namespace color_model;
constexpr int width = 320, height = 180, hue_width = 360;

struct State {
    HWND dialog{}, owner{};
    bool modeless = false, show_header = true;
    ColorPickerDock dock = ColorPickerDock::Floating;
    ColorPickerAccepted accepted = nullptr;
    void *context = nullptr;
    ColorPickerPanel *panel = nullptr;
    WindowHeader header;
    Theme theme = window_theme(false);
    GdiOwner<HBRUSH> background, edit_background;
    GdiOwner<HFONT> action_font;
    LedColor color{};
    Hsv value{};
    bool updating = false, valid = true, initialized = false;
    int cached_hue = -1;
    std::array<unsigned, width * height> spectrum{};
    std::array<unsigned, hue_width> strip{};
};

State *state(HWND h) noexcept {
    return reinterpret_cast<State *>(GetWindowLongPtrW(h, DWLP_USER));
}

COLORREF native(LedColor c) noexcept {
    return RGB(c.r, c.g, c.b);
}

void invalidate(State &s, int id) noexcept {
    InvalidateRect(GetDlgItem(s.dialog, id), nullptr, FALSE);
}

void validation(State &s, bool ok) noexcept {
    s.valid = ok;
    auto button = GetDlgItem(s.dialog, IDOK);
    if ((IsWindowEnabled(button) != FALSE) != ok)
        EnableWindow(button, ok ? TRUE : FALSE);
    auto error = GetDlgItem(s.dialog, GDI_ENGINE_IDC_PICK_ERROR);
    const wchar_t *message = ok ? L"" : L"HEX: 6 dígitos\nRGB: 0 a 255";
    wchar_t old[64]{};
    GetWindowTextW(error, old, 64);
    if (lstrcmpW(old, message) != 0)
        SetWindowTextW(error, message);
}

void set_field_if_changed(HWND dialog, int id, const wchar_t *text) noexcept {
    wchar_t before[16]{};
    GetDlgItemTextW(dialog, id, before, 16);
    if (lstrcmpW(before, text) != 0)
        SetDlgItemTextW(dialog, id, text);
}

void sync(State &s, int source = 0) noexcept {
    s.updating = true;
    wchar_t b[8]{};
    if (source != GDI_ENGINE_IDC_PICK_HEX) {
        swprintf_s(b, L"%02X%02X%02X", unsigned(s.color.r), unsigned(s.color.g), unsigned(s.color.b));
        set_field_if_changed(s.dialog, GDI_ENGINE_IDC_PICK_HEX, b);
    }
    const unsigned values[] = {s.color.r, s.color.g, s.color.b};
    for (int i = 0; i < 3; ++i)
        if (source != GDI_ENGINE_IDC_PICK_RED + i) {
            swprintf_s(b, L"%u", values[i]);
            set_field_if_changed(s.dialog, GDI_ENGINE_IDC_PICK_RED + i, b);
        }
    s.updating = false;
    validation(s, true);
    set_palette_color(GetDlgItem(s.dialog, GDI_ENGINE_IDC_PICK_PALETTE), native(s.color));
    for (int id : {GDI_ENGINE_IDC_PICK_SPECTRUM, GDI_ENGINE_IDC_PICK_HUE, GDI_ENGINE_IDC_PICK_PREVIEW})
        invalidate(s, id);
}

void set_color(State &s, LedColor c, int source = 0) noexcept {
    s.color = c;
    s.value = hsv(c, s.value.h);
    sync(s, source);
}

void set_hsv(State &s, Hsv x) noexcept {
    const Hsv next{hue(x.h), unit(x.s), unit(x.v)};
    if (s.valid && next.h == s.value.h && next.s == s.value.s && next.v == s.value.v)
        return;
    s.value = next;
    s.color = rgb(s.value);
    sync(s);
}

std::wstring_view field(HWND h, int id, wchar_t (&b)[9]) noexcept {
    const auto n = GetDlgItemTextW(h, id, b, 9);
    return {b, static_cast<size_t>(n)};
}

void changed(State &s, int id) noexcept {
    if (s.updating)
        return;
    wchar_t b[9]{};
    if (id == GDI_ENGINE_IDC_PICK_HEX) {
        auto c = hex(field(s.dialog, id, b));
        if (c)
            set_color(s, *c, id);
        else
            validation(s, false);
        return;
    }
    auto r = component(field(s.dialog, GDI_ENGINE_IDC_PICK_RED, b));
    auto g = component(field(s.dialog, GDI_ENGINE_IDC_PICK_GREEN, b));
    auto bl = component(field(s.dialog, GDI_ENGINE_IDC_PICK_BLUE, b));
    if (r && g && bl) {
        s.color = {static_cast<unsigned char>(*r), static_cast<unsigned char>(*g),
                   static_cast<unsigned char>(*bl)};
        s.value = hsv(s.color, s.value.h);
        // Preserve all RGB edits (including caret); update only HEX and preview.
        s.updating = true;
        swprintf_s(b, L"%02X%02X%02X", *r, *g, *bl);
        set_field_if_changed(s.dialog, GDI_ENGINE_IDC_PICK_HEX, b);
        s.updating = false;
        validation(s, true);
        set_palette_color(GetDlgItem(s.dialog, GDI_ENGINE_IDC_PICK_PALETTE), native(s.color));
        for (int i : {GDI_ENGINE_IDC_PICK_SPECTRUM, GDI_ENGINE_IDC_PICK_HUE, GDI_ENGINE_IDC_PICK_PREVIEW})
            invalidate(s, i);
    } else
        validation(s, false);
}

void dib(HDC dc, RECT r, int w, int h, const unsigned *data) noexcept {
    const int dw = r.right - r.left, dh = r.bottom - r.top;
    if (!data || w <= 0 || h <= 0 || dw <= 0 || dh <= 0)
        return;
    detail::PaintDibLease lease;
    if (!lease.acquire(detail::raster_dib_slot(), dc, dw, dh, detail::raster_dib_budget) || !GdiFlush())
        return;
    auto &surface = lease.surface();
    for (int y = 0; y < dh; ++y)
        detail::resize_pixel_row(surface.bits() + std::size_t(y) * surface.width(), dw,
                                 data + std::size_t(std::uint64_t(y) * h / dh) * w, w);
    BitBlt(dc, r.left, r.top, dw, dh, surface.dc(), 0, 0, SRCCOPY);
}

void spectrum(State &s) noexcept {
    const int h = static_cast<int>(std::lround(s.value.h)) % 360;
    if (h == s.cached_hue)
        return;
    const auto pure = rgb({static_cast<double>(h), 1, 1});
    for (unsigned y = 0; y < height; ++y)
        for (unsigned x = 0; x < width; ++x)
            s.spectrum[y * width + x] = spectrum_pixel(pure, x, y, width, height);
    s.cached_hue = h;
}

void marker(HDC dc, int x, int y, int radius, bool bar, RECT r) noexcept {
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    SelectObject(dc, GetStockObject(BLACK_PEN));
    if (bar)
        Rectangle(dc, x - radius, r.top, x + radius + 1, r.bottom);
    else
        Ellipse(dc, x - radius, y - radius, x + radius + 1, y + radius + 1);
    SelectObject(dc, GetStockObject(WHITE_PEN));
    --radius;
    if (bar)
        Rectangle(dc, x - radius, r.top + 1, x + radius + 1, r.bottom - 1);
    else
        Ellipse(dc, x - radius, y - radius, x + radius + 1, y + radius + 1);
}

void swatch(HDC dc, RECT r, LedColor c, const Theme &theme) noexcept {
    fill(dc, r, theme.background);
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, native(c));
    SetDCPenColor(dc, theme.border);
    RoundRect(dc, r.left + 1, r.top + 1, r.right - 1, r.bottom - 1, 6, 6);
}

void draw(State &s, const DRAWITEMSTRUCT &d) noexcept {
    if (d.CtlID == IDOK || d.CtlID == IDCANCEL) {
        paint_action_button(d, s.theme, s.action_font.get(),
                            d.CtlID == IDOK ? Action::Accept : Action::Cancel);
        return;
    }
    const int saved = SaveDC(d.hDC);
    if (!saved)
        return;
    RECT r = d.rcItem;
    const int w = static_cast<int>(r.right - r.left), h = static_cast<int>(r.bottom - r.top);
    if (w < 14 || h < 14) {
        RestoreDC(d.hDC, saved);
        return;
    }
    if (d.CtlID == GDI_ENGINE_IDC_PICK_SPECTRUM) {
        spectrum(s);
        dib(d.hDC, r, width, height, s.spectrum.data());
        const int x = std::clamp(static_cast<int>(r.left) +
                                     static_cast<int>(std::lround(s.value.s * (w - 1))),
                                 static_cast<int>(r.left) + 6, static_cast<int>(r.right) - 7),
                  y = std::clamp(static_cast<int>(r.top) +
                                     static_cast<int>(std::lround((1 - s.value.v) * (h - 1))),
                                 static_cast<int>(r.top) + 6, static_cast<int>(r.bottom) - 7);
        marker(d.hDC, x, y, 6, false, r);
    } else if (d.CtlID == GDI_ENGINE_IDC_PICK_HUE) {
        dib(d.hDC, r, hue_width, 1, s.strip.data());
        const int x = static_cast<int>(r.left) + static_cast<int>(std::lround(s.value.h / 359.999 * (w - 1)));
        marker(d.hDC, x, static_cast<int>(r.top), 4, true, r);
    } else if (d.CtlID == GDI_ENGINE_IDC_PICK_PREVIEW)
        swatch(d.hDC, r, s.color, s.theme);

    if (keyboard_focus_visible(d.hwndItem))
        paint_focus_outline(d.hDC, r, window_dpi(d.hwndItem), s.theme.accent);
    RestoreDC(d.hDC, saved);
}

void pointer(State &s, HWND h, int x, int y, bool strip) noexcept {
    RECT r{};
    GetClientRect(h, &r);
    const auto fx = unit(static_cast<double>(x) / std::max(1, static_cast<int>(r.right) - 1));
    const auto fy = unit(static_cast<double>(y) / std::max(1, static_cast<int>(r.bottom) - 1));
    auto v = s.value;
    if (strip)
        v.h = fx * 359.999;
    else {
        v.s = fx;
        v.v = 1 - fy;
    }
    set_hsv(s, v);
}

LRESULT CALLBACK picker_control(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    auto &s = *reinterpret_cast<State *>(data);
    const bool strip = id == GDI_ENGINE_IDC_PICK_HUE;
    switch (msg) {
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS;
    case WM_SETCURSOR:
        if (LOWORD(l) == HTCLIENT) {
            SetCursor(LoadCursorW(nullptr, IDC_CROSS));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN:
        SetFocus(h);
        SetCapture(h);
        pointer(s, h, GET_X_LPARAM(l), GET_Y_LPARAM(l), strip);
        return 0;
    case WM_MOUSEMOVE:
        if (GetCapture() == h && (w & MK_LBUTTON))
            pointer(s, h, GET_X_LPARAM(l), GET_Y_LPARAM(l), strip);
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == h) {
            pointer(s, h, GET_X_LPARAM(l), GET_Y_LPARAM(l), strip);
            ReleaseCapture();
        }
        return 0;
    case WM_KEYDOWN: {
        auto v = s.value;
        const double step = (GetKeyState(VK_SHIFT) & 0x8000) ? 0.1 : 0.01;
        if (strip) {
            if (w == VK_LEFT || w == VK_DOWN)
                v.h -= step * 100;
            else if (w == VK_RIGHT || w == VK_UP)
                v.h += step * 100;
            else
                break;
        } else {
            if (w == VK_LEFT)
                v.s -= step;
            else if (w == VK_RIGHT)
                v.s += step;
            else if (w == VK_UP)
                v.v += step;
            else if (w == VK_DOWN)
                v.v -= step;
            else
                break;
        }
        set_hsv(s, v);
        return 0;
    }
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        InvalidateRect(h, nullptr, FALSE);
        break;
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, picker_control, id);
        break;
    }
    return DefSubclassProc(h, msg, w, l);
}

void apply_theme(State &s, bool dark) noexcept {
    const auto next = window_theme(dark);
    if (!s.background || s.theme.background != next.background)
        s.background.reset(CreateSolidBrush(next.background));
    if (!s.edit_background || s.theme.surface != next.surface)
        s.edit_background.reset(CreateSolidBrush(next.surface));
    s.theme = next;
    s.header.set_dark(dark);
    apply_window_frame(s.dialog, dark);
    RedrawWindow(s.dialog, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

bool add_header(State &s) noexcept {
    auto h = s.dialog;
    const bool dark = inherited_dark(h).value_or(false);
    auto dpi = window_dpi(h);
    const int extra = s.show_header ? scale(header_height, dpi) : 0;
    RECT window{}, client{};
    GetWindowRect(h, &window);
    GetClientRect(h, &client);
    // The custom header is the only caption. Preserve original client dimensions.
    SetWindowLongPtrW(h, GWL_STYLE,
                      GetWindowLongPtrW(h, GWL_STYLE) & ~static_cast<LONG_PTR>(WS_CAPTION | WS_SYSMENU));
    RECT outer = client;
    AdjustWindowRectEx(&outer, static_cast<DWORD>(GetWindowLongPtrW(h, GWL_STYLE)), FALSE,
                       static_cast<DWORD>(GetWindowLongPtrW(h, GWL_EXSTYLE)));
    SetWindowPos(h, nullptr, window.left, window.top, outer.right - outer.left, outer.bottom - outer.top,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    GetWindowRect(h, &window);
    for (HWND child = GetWindow(h, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        RECT r{};
        GetWindowRect(child, &r);
        POINT pt{r.left, r.top};
        ScreenToClient(h, &pt);
        SetWindowPos(child, nullptr, pt.x, pt.y + extra, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    SetWindowPos(h, nullptr, window.left, window.top - extra / 2, window.right - window.left,
                 window.bottom - window.top + extra, SWP_NOZORDER | SWP_NOACTIVATE);
    HeaderButton close{0, L"Cerrar", HeaderCommand::Close};
    if (s.show_header && !s.header.create(h, {L"Elegir color", L"HSV / RGB / HEX", nullptr, dark, &close, 1}))
        return false;
    RECT r{};
    GetClientRect(h, &r);
    s.header.place(r.right, dpi);
    // Resource footer retains the original right/bottom anchors, but uses common metrics.
    s.action_font.reset(create_font(dpi, action_font_size));
    const auto ok = GetDlgItem(h, IDOK), cancel = GetDlgItem(h, IDCANCEL);
    if (!ok || !cancel || !track_action_hover(ok) || !track_action_hover(cancel))
        return false;
    RECT b{};
    GetWindowRect(ok, &b);
    POINT pos{b.right, b.bottom};
    ScreenToClient(h, &pos);
    auto dc = GetDC(h);
    int aw = measure_action_button(dc, s.action_font.get(), L"Aceptar", dpi),
        cw = measure_action_button(dc, s.action_font.get(), L"Cancelar", dpi);
    if (dc)
        ReleaseDC(h, dc);
    const int gap = scale(action_button_gap, dpi), bh = scale(action_height, dpi),
              room = std::max(0, static_cast<int>(pos.x) - scale(action_padding, dpi) - gap);
    if (aw + cw > room) {
        aw = std::min(aw, room / 2);
        cw = std::min(cw, room - aw);
    }
    place(ok, pos.x - aw, pos.y - bh, aw, bh);
    place(cancel, pos.x - aw - gap - cw, pos.y - bh, cw, bh);
    apply_theme(s, dark);
    return true;
}

// Preserve the outer size and footer anchors. Redistribute the available
// space; compact label/field pairs do not consume independent group gaps.
void layout_picker(HWND h) noexcept {
    const auto dpi = window_dpi(h);
    const auto px = [&](int n) { return scale(n, dpi); };
    auto rect = [&](int id) {
        RECT r{};
        GetWindowRect(GetDlgItem(h, id), &r);
        MapWindowPoints(nullptr, h, reinterpret_cast<POINT *>(&r), 2);
        return r;
    };
    auto height_of = [&](int id) {
        auto r = rect(id);
        return int(r.bottom - r.top);
    };
    auto move = [&](int id, int y, int row_height) {
        auto r = rect(id);
        place(GetDlgItem(h, id), r.left, y, r.right - r.left, row_height);
    };
    const auto spectrum = rect(GDI_ENGINE_IDC_PICK_SPECTRUM), footer = rect(IDOK), cancel = rect(IDCANCEL);
    const int hue_label = height_of(GDI_ENGINE_IDC_PICK_HUE_LABEL),
              hue_bar = height_of(GDI_ENGINE_IDC_PICK_HUE);
    const int preview = height_of(GDI_ENGINE_IDC_PICK_PREVIEW),
              hex_label = height_of(GDI_ENGINE_IDC_PICK_HEX_LABEL), hex = height_of(GDI_ENGINE_IDC_PICK_HEX);
    const int rgb_label =
        std::max({height_of(GDI_ENGINE_IDC_PICK_RED_LABEL), height_of(GDI_ENGINE_IDC_PICK_GREEN_LABEL),
                  height_of(GDI_ENGINE_IDC_PICK_BLUE_LABEL)});
    const int rgb = std::max({height_of(GDI_ENGINE_IDC_PICK_RED), height_of(GDI_ENGINE_IDC_PICK_GREEN),
                              height_of(GDI_ENGINE_IDC_PICK_BLUE)});
    const int presets_label = height_of(GDI_ENGINE_IDC_PICK_PALETTE_LABEL), presets = 2 * px(24) + px(4);
    const int preview_row = std::max(preview, hex_label + hex);
    const int fixed = hue_label + hue_bar + preview_row + rgb_label + rgb + presets_label + presets;
    const int available = std::min(footer.top, cancel.top) - px(12) - spectrum.top - fixed;
    if (available <= 0)
        return;
    // Prefer 190 DIP and 8 DIP gaps, reducing gaps first if necessary.
    const int gap = std::clamp((available - px(190)) / 4, 0, px(8));
    const int spectrum_height = std::min(px(190), available - 4 * gap);
    if (spectrum_height < 1)
        return;
    int y = spectrum.top;
    move(GDI_ENGINE_IDC_PICK_SPECTRUM, y, spectrum_height);
    y += spectrum_height + gap;
    move(GDI_ENGINE_IDC_PICK_HUE_LABEL, y, hue_label);
    y += hue_label;
    move(GDI_ENGINE_IDC_PICK_HUE, y, hue_bar);
    y += hue_bar + gap;
    move(GDI_ENGINE_IDC_PICK_PREVIEW, y + (preview_row - preview) / 2, preview);
    move(GDI_ENGINE_IDC_PICK_HEX_LABEL, y, hex_label);
    move(GDI_ENGINE_IDC_PICK_HEX, y + hex_label, hex);
    y += preview_row + gap;
    for (int i = 0; i < 3; ++i) {
        int label = GDI_ENGINE_IDC_PICK_RED_LABEL + i, id = GDI_ENGINE_IDC_PICK_RED + i;
        move(label, y, height_of(label));
        move(id, y + rgb_label, height_of(id));
    }
    y += rgb_label + rgb + gap;
    const int palette_top = std::min(footer.top, cancel.top) - px(12) - presets;
    move(GDI_ENGINE_IDC_PICK_PALETTE_LABEL, palette_top - presets_label, presets_label);
    move(GDI_ENGINE_IDC_PICK_PALETTE, palette_top, presets);
    // Use the vacant area beside the footer buttons for validation text.
    const int error_width = std::max(1, int(cancel.left - spectrum.left) - px(6));
    place(GetDlgItem(h, GDI_ENGINE_IDC_PICK_ERROR), spectrum.left, cancel.top, error_width,
          cancel.bottom - cancel.top);
}

void dock_panel(State &s) noexcept {
    if (!s.dialog || !s.owner || s.dock == ColorPickerDock::Floating)
        return;
    RECT owner{}, panel{};
    GetWindowRect(s.owner, &owner);
    GetWindowRect(s.dialog, &panel);
    MONITORINFO monitor{sizeof(monitor)};
    if (!GetMonitorInfoW(MonitorFromWindow(s.owner, MONITOR_DEFAULTTONEAREST), &monitor))
        return;
    const LONG panel_width = panel.right - panel.left, panel_height = panel.bottom - panel.top;
    LONG x = s.dock == ColorPickerDock::Left ? owner.left - panel_width : owner.right;
    if (x < monitor.rcWork.left && owner.right + panel_width <= monitor.rcWork.right)
        x = owner.right;
    if (x + panel_width > monitor.rcWork.right && owner.left - panel_width >= monitor.rcWork.left)
        x = owner.left - panel_width;
    x = std::clamp(x, monitor.rcWork.left, std::max(monitor.rcWork.left, monitor.rcWork.right - panel_width));
    auto y = std::clamp(owner.top, monitor.rcWork.top,
                        std::max(monitor.rcWork.top, monitor.rcWork.bottom - panel_height));
    SetWindowPos(s.dialog, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

LRESULT CALLBACK owner_proc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    auto &s = *reinterpret_cast<State *>(data);
    if (m == WM_WINDOWPOSCHANGED || m == WM_DPICHANGED)
        dock_panel(s);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, owner_proc, id);
        s.owner = nullptr;
        if (s.dialog)
            DestroyWindow(s.dialog);
    }
    return DefSubclassProc(h, m, w, l);
}

void finish(State &s, int result) {
    auto h = s.dialog;
    if (!s.modeless) {
        EndDialog(h, result);
        return;
    }
    auto cb = s.accepted;
    auto ctx = s.context;
    auto color = s.color;
    auto panel = s.panel;
    bool accepted = result == IDOK && s.valid && s.initialized;
    DestroyWindow(h);
    if (panel)
        panel->close();
    if (accepted && cb)
        cb(ctx, color);
}

INT_PTR CALLBACK dialog_proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_INITDIALOG) {
        auto &s = *reinterpret_cast<State *>(l);
        s.dialog = h;
        SetWindowLongPtrW(h, DWLP_USER, l);
        s.updating = true;
        if (!add_header(s)) {
            finish(s, IDCANCEL);
            return TRUE;
        }
        {
            auto placeholder = GetDlgItem(h, GDI_ENGINE_IDC_PICK_PALETTE);
            RECT r{};
            if (!placeholder || !GetWindowRect(placeholder, &r)) {
                finish(s, IDCANCEL);
                return TRUE;
            }
            MapWindowPoints(nullptr, h, reinterpret_cast<POINT *>(&r), 2);
            auto prev = GetWindow(placeholder, GW_HWNDPREV);
            std::array<COLORREF, palette.size()> colors{};
            for (size_t i = 0; i < colors.size(); ++i)
                colors[i] = native(unpack(palette[i]));
            DestroyWindow(placeholder);
            auto p = create_color_palette(h, GDI_ENGINE_IDC_PICK_PALETTE, colors.data(),
                                          static_cast<int>(colors.size()));
            if (!p) {
                finish(s, IDCANCEL);
                return TRUE;
            }
            SetWindowPos(p, prev ? prev : HWND_TOP, r.left, r.top, r.right - r.left,
                         std::max<int>(r.bottom - r.top, scale(52, window_dpi(h))), SWP_NOACTIVATE);
        }

        layout_picker(h);
        for (int id : {GDI_ENGINE_IDC_PICK_HEX, GDI_ENGINE_IDC_PICK_RED, GDI_ENGINE_IDC_PICK_GREEN,
                       GDI_ENGINE_IDC_PICK_BLUE})
            if (!style_input(GetDlgItem(h, id))) {
                finish(s, IDCANCEL);
                return TRUE;
            }
        SendDlgItemMessageW(h, GDI_ENGINE_IDC_PICK_HEX, EM_SETLIMITTEXT, 7, 0);
        for (int i = 0; i < 3; ++i)
            SendDlgItemMessageW(h, GDI_ENGINE_IDC_PICK_RED + i, EM_SETLIMITTEXT, 3, 0);
        for (int id : {GDI_ENGINE_IDC_PICK_SPECTRUM, GDI_ENGINE_IDC_PICK_HUE})
            if (!SetWindowSubclass(GetDlgItem(h, id), picker_control, static_cast<UINT_PTR>(id),
                                   reinterpret_cast<DWORD_PTR>(&s))) {
                s.valid = false;
                finish(s, IDCANCEL);
                return TRUE;
            }
        for (int i = 0; i < hue_width; ++i)
            s.strip[static_cast<size_t>(i)] = pixel(rgb({static_cast<double>(i), 1, 1}));
        s.value = hsv(s.color);
        sync(s);
        s.initialized = true;
        SendMessageW(h, DM_SETDEFID, IDOK, 0);
        return TRUE;
    }
    auto s = state(h);
    if (!s)
        return FALSE;
    if (msg == gdi_engine_theme_changed() && msg) {
        apply_theme(*s, w != 0);
        return TRUE;
    }
    switch (msg) {
    case WM_SIZE: {
        RECT r{};
        GetClientRect(h, &r);
        s->header.place(r.right, GetDpiForWindow(h));
        break;
    }
    case WM_CTLCOLORDLG:
        return reinterpret_cast<INT_PTR>(s->background.get());
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT: {
        auto dc = reinterpret_cast<HDC>(w);
        SetTextColor(dc, s->theme.text);
        SetBkColor(dc, msg == WM_CTLCOLOREDIT ? s->theme.surface : s->theme.background);
        SetBkMode(dc, msg == WM_CTLCOLOREDIT ? OPAQUE : TRANSPARENT);
        return reinterpret_cast<INT_PTR>(msg == WM_CTLCOLOREDIT ? s->edit_background.get()
                                                                : s->background.get());
    }
    case WM_DRAWITEM:
        if (l) {
            auto item = *reinterpret_cast<const DRAWITEMSTRUCT *>(l);
            paint_region(item.hDC, item.rcItem, [&](HDC dc) {
                item.hDC = dc;
                draw(*s, item);
            });
            return TRUE;
        }
        break;
    case WM_COMMAND: {
        const int id = LOWORD(w), code = HIWORD(w);
        if (id == IDOK) {
            if (s->valid)
                finish(*s, IDOK);
            return TRUE;
        }
        if (id == IDCANCEL) {
            finish(*s, IDCANCEL);
            return TRUE;
        }
        if (code == EN_CHANGE && id >= GDI_ENGINE_IDC_PICK_HEX && id <= GDI_ENGINE_IDC_PICK_BLUE) {
            changed(*s, id);
            return TRUE;
        }
        if (code == BN_CLICKED && id == GDI_ENGINE_IDC_PICK_PALETTE) {
            auto c = palette_color(GetDlgItem(h, id));
            if (c != CLR_INVALID)
                set_color(*s, {GetRValue(c), GetGValue(c), GetBValue(c)});
            return TRUE;
        }
        break;
    }
    case WM_NCDESTROY:
        if (s->owner)
            RemoveWindowSubclass(s->owner, owner_proc, reinterpret_cast<UINT_PTR>(s));
        s->dialog = nullptr;
        SetWindowLongPtrW(h, DWLP_USER, 0);
        return FALSE;
    case WM_CLOSE:
        finish(*s, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}
}

std::optional<color_model::LedColor> choose_color(HWND owner, color_model::LedColor initial,
                                                  HINSTANCE resource_module) {
    auto s = std::make_unique<State>();
    s->color = initial;
    const auto result = DialogBoxParamW(resource_module ? resource_module : GetModuleHandleW(nullptr),
                                        MAKEINTRESOURCEW(GDI_ENGINE_IDD_COLOR_PICKER), owner, dialog_proc,
                                        reinterpret_cast<LPARAM>(s.get()));
    return result == IDOK && s->valid && s->initialized ? std::optional<color_model::LedColor>{s->color}
                                                        : std::nullopt;
}

bool ColorPickerPanel::open(HWND owner, color_model::LedColor initial, ColorPickerAccepted accepted,
                            void *context, ColorPickerDock dock, bool header, HINSTANCE resource_module) {
    close();
    if (!owner || GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId())
        return false;
    auto s = std::make_unique<State>();
    s->color = initial;
    s->owner = GetAncestor(owner, GA_ROOT);
    s->modeless = true;
    s->show_header = header;
    s->dock = dock;
    s->accepted = accepted;
    s->context = context;
    auto h = CreateDialogParamW(resource_module ? resource_module : GetModuleHandleW(nullptr),
                                MAKEINTRESOURCEW(GDI_ENGINE_IDD_COLOR_PICKER), s->owner, dialog_proc,
                                reinterpret_cast<LPARAM>(s.get()));
    if (!h || !s->dialog || !s->initialized) {
        if (s->dialog)
            DestroyWindow(s->dialog);
        return false;
    }
    if (!SetWindowSubclass(s->owner, owner_proc, reinterpret_cast<UINT_PTR>(s.get()),
                           reinterpret_cast<DWORD_PTR>(s.get()))) {
        DestroyWindow(h);
        return false;
    }
    dock_panel(*s);
    s->panel = this;
    state_ = s.release();
    ShowWindow(h, SW_SHOWNORMAL);
    return true;
}

void ColorPickerPanel::close() noexcept {
    auto s = static_cast<State *>(state_);
    state_ = nullptr;
    if (s) {
        if (s->dialog)
            DestroyWindow(s->dialog);
        delete s;
    }
}

HWND ColorPickerPanel::hwnd() const noexcept {
    auto s = static_cast<State *>(state_);
    return s ? s->dialog : nullptr;
}

void ColorPickerPanel::reposition() noexcept {
    if (auto s = static_cast<State *>(state_))
        dock_panel(*s);
}

bool ColorPickerPanel::update_color(color_model::LedColor initial) noexcept {
    auto s = static_cast<State *>(state_);
    if (!s || !s->dialog || !s->initialized ||
        GetWindowThreadProcessId(s->dialog, nullptr) != GetCurrentThreadId())
        return false;
    // Retain the HWND, palette, cached spectrum storage, footer and current theme.
    // Always sync fields: a valid but unfinished user edit may use the same color.
    s->color = initial;
    s->value = hsv(initial);
    sync(*s);
    return true;
}
}
