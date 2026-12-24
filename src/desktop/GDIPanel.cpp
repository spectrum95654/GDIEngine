// Adapted from AJ159APEXControl layoutDiagnostics; no control destruction.
#include "GDIDesktop.hpp"
#include <algorithm>

namespace gdi_engine {
void show_group(HWND parent, const int *ids, std::size_t count, bool visible) noexcept {
    if (!parent || !ids)
        return;
    for (std::size_t i = 0; i < count; ++i) {
        auto h = GetDlgItem(parent, ids[i]);
        if (h)
            ShowWindow(h, visible ? SW_SHOWNA : SW_HIDE);
    }
}

bool resize_client(HWND w, int width, int height) noexcept {
    if (!w || width <= 0 || height <= 0 || width > 32767 || height > 32767)
        return false;
    RECT r{0, 0, width, height};
    auto dpi = GetDpiForWindow(w);
    if (!AdjustWindowRectExForDpi(&r, static_cast<DWORD>(GetWindowLongPtrW(w, GWL_STYLE)),
                                  GetMenu(w) != nullptr,
                                  static_cast<DWORD>(GetWindowLongPtrW(w, GWL_EXSTYLE)), dpi ? dpi : 96))
        return false;
    RECT now{};
    if (!GetWindowRect(w, &now))
        return false;
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    LONG x = now.left, y = now.top, ww = r.right - r.left, hh = r.bottom - r.top;
    if (GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &mi)) {
        ww = std::min(ww, mi.rcWork.right - mi.rcWork.left);
        hh = std::min(hh, mi.rcWork.bottom - mi.rcWork.top);
        x = std::clamp(x, mi.rcWork.left, mi.rcWork.right - ww);
        y = std::clamp(y, mi.rcWork.top, mi.rcWork.bottom - hh);
    }
    return SetWindowPos(w, nullptr, x, y, ww, hh, SWP_NOZORDER | SWP_NOACTIVATE) != FALSE;
}
}
