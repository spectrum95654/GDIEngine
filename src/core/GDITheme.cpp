#include "GDITheme.hpp"
#include "detail/GDISystemTheme.hpp"

namespace gdi_engine {
namespace {
constexpr wchar_t property[] = L"GDIEngine.Theme.055";
constexpr wchar_t background_property[] = L"GDIEngine.ContainerBackground";

HWND root(HWND h) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return nullptr;
    auto r = GetAncestor(h, GA_ROOTOWNER);
    return r && GetWindowThreadProcessId(r, nullptr) == GetCurrentThreadId() ? r : nullptr;
}

struct Change {
    HWND root;
    bool dark;
    UINT message;
};

BOOL CALLBACK child(HWND h, LPARAM l) {
    auto &c = *reinterpret_cast<Change *>(l);
    if (root(h) == c.root && inherited_dark(h) == c.dark)
        SendMessageW(h, c.message, c.dark, 0);
    return TRUE;
}

BOOL CALLBACK top(HWND h, LPARAM l) {
    auto &c = *reinterpret_cast<Change *>(l);
    if (root(h) == c.root && inherited_dark(h) == c.dark) {
        SendMessageW(h, c.message, c.dark, 0);
        if (IsWindow(h))
            EnumChildWindows(h, child, l);
    }
    return TRUE;
}
}

std::optional<bool> inherited_dark(HWND h) noexcept {
    auto r = root(h);
    if (!r)
        return std::nullopt;
    auto value = reinterpret_cast<ULONG_PTR>(GetPropW(r, property));
    if (value == 1 || value == 2)
        return value == 2;
    return std::nullopt;
}

UINT gdi_engine_theme_changed() noexcept {
    static const UINT m = RegisterWindowMessageW(L"GDIEngine.ThemeChanged.055");
    return m;
}

Theme effective_window_theme(bool dark) noexcept {
    return detail::system_contrast_theme(window_theme(dark));
}

namespace {
constexpr const wchar_t *palette_keys[] = {
    L"GDI.Palette.Background", L"GDI.Palette.Surface", L"GDI.Palette.Border",   L"GDI.Palette.Text",
    L"GDI.Palette.Muted",      L"GDI.Palette.Accent",  L"GDI.Palette.Selected", L"GDI.Palette.Disabled"};
constexpr COLORREF Theme::*palette_members[] = {&Theme::background, &Theme::surface, &Theme::border,
                                                &Theme::text,       &Theme::muted,   &Theme::accent,
                                                &Theme::selected,   &Theme::disabled};

void notify_palette(HWND r) noexcept {
    Change c{r, inherited_dark(r).value_or(false), gdi_engine_theme_changed()};
    if (inherited_dark(r))
        EnumThreadWindows(GetCurrentThreadId(), top, reinterpret_cast<LPARAM>(&c));
    RedrawWindow(r, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_FRAME);
}
}

bool has_window_palette(HWND h) noexcept {
    auto r = root(h);
    return r && GetPropW(r, palette_keys[0]) != nullptr;
}

Theme theme_for_window(HWND h) noexcept {
    auto t = window_theme(inherited_dark(h).value_or(false));
    auto r = root(h);
    if (r)
        for (std::size_t i = 0; i < 8; ++i) {
            auto v = reinterpret_cast<ULONG_PTR>(GetPropW(r, palette_keys[i]));
            if (v && v <= 0x1000000u)
                t.*palette_members[i] = static_cast<COLORREF>(v - 1);
        }
    return detail::system_contrast_theme(t);
}

bool set_window_palette(HWND h, const Theme &t) noexcept {
    auto r = root(h);
    if (!r)
        return false;
    for (auto member : palette_members)
        if (t.*member > 0xFFFFFFu)
            return false;
    HANDLE old[8]{};
    for (std::size_t i = 0; i < 8; ++i)
        old[i] = GetPropW(r, palette_keys[i]);
    for (std::size_t i = 0; i < 8; ++i) {
        if (!SetPropW(r, palette_keys[i],
                      reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(t.*palette_members[i]) + 1))) {
            for (std::size_t j = 0; j < i; ++j) {
                if (old[j])
                    SetPropW(r, palette_keys[j], old[j]);
                else
                    RemovePropW(r, palette_keys[j]);
            }
            return false;
        }
    }
    if (!inherited_dark(r))
        set_window_theme(r, false);
    notify_palette(r);
    return true;
}

bool clear_window_palette(HWND h) noexcept {
    auto r = root(h);
    if (!r)
        return false;
    for (auto key : palette_keys)
        RemovePropW(r, key);
    notify_palette(r);
    return true;
}

bool system_prefers_dark() noexcept {
    DWORD value = 1, size = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER,
                        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                        L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS &&
           value == 0;
}

bool sync_system_theme(HWND h) noexcept {
    return set_window_theme(h, system_prefers_dark());
}

COLORREF control_background(HWND h, COLORREF fallback) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return fallback;
    // A popup's desktop/owner background is not its own client background.
    while (h && (GetWindowLongPtrW(h, GWL_STYLE) & WS_CHILD)) {
        h = GetParent(h);
        if (!h)
            break;
        const auto v = reinterpret_cast<ULONG_PTR>(GetPropW(h, background_property));
        if (v && v <= 0x1000000u)
            return static_cast<COLORREF>(v - 1);
    }
    return fallback;
}

bool set_container_background(HWND h, COLORREF color) noexcept {
    if (!h || GetWindowThreadProcessId(h, nullptr) != GetCurrentThreadId())
        return false;
    if (color != CLR_INVALID && color > 0xFFFFFFu)
        return false;
    const auto old = reinterpret_cast<ULONG_PTR>(GetPropW(h, background_property));
    const auto next = color == CLR_INVALID ? ULONG_PTR{0} : static_cast<ULONG_PTR>(color) + 1;
    if (old == next)
        return true;
    if (next) {
        if (!SetPropW(h, background_property, reinterpret_cast<HANDLE>(next)))
            return false;
    } else
        RemovePropW(h, background_property);
    RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN);
    return true;
}

bool set_window_theme(HWND h, bool dark) noexcept {
    auto r = root(h);
    const auto msg = gdi_engine_theme_changed();
    if (!r || !msg)
        return false;
    if (auto old = inherited_dark(r); old && *old == dark)
        return true;
    if (!SetPropW(r, property, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(dark ? 2 : 1))))
        return false;
    Change c{r, dark, msg};
    EnumThreadWindows(GetCurrentThreadId(), top, reinterpret_cast<LPARAM>(&c));
    return true;
}
}
