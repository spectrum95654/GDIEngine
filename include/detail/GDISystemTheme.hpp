#pragma once
#include "../GDIUI.hpp"

namespace gdi_engine::detail {
inline bool high_contrast_enabled() noexcept {
    HIGHCONTRASTW hc{};
    hc.cbSize = sizeof(hc);
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) != FALSE &&
           (hc.dwFlags & HCF_HIGHCONTRASTON) != 0;
}

inline Theme system_contrast_theme(Theme fallback, int disabled_color = COLOR_BTNFACE) noexcept {
    if (!high_contrast_enabled())
        return fallback;
    return {GetSysColor(COLOR_WINDOW),     GetSysColor(COLOR_WINDOW),   GetSysColor(COLOR_WINDOWTEXT),
            GetSysColor(COLOR_WINDOWTEXT), GetSysColor(COLOR_GRAYTEXT), GetSysColor(COLOR_HIGHLIGHT),
            GetSysColor(COLOR_HIGHLIGHT),  GetSysColor(disabled_color), GetSysColor(COLOR_HIGHLIGHTTEXT)};
}
}
