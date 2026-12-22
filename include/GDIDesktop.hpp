#pragma once
#include "GDIResources.hpp"
#include <cstdint>
#include <cstddef>

namespace gdi_engine {
// Optional desktop utilities. Construct only for visible GUI; owner outlives child HWNDs.
class WindowFonts final {
    GdiOwner<HFONT> normal_, heading_;

public:
    explicit WindowFonts(unsigned dpi = 96) noexcept;
    void apply(HWND window, HWND heading = nullptr, HWND monospace = nullptr) const noexcept;
};

// Windows 11 preference; returns false when unavailable, without changing the frame.
bool prefer_rounded_corners(HWND window) noexcept;
// Numeric value stored as item data, independent of displayed label or sorting.
// Values restricted to uint32_t (x64); no CB_ERR ambiguity. Failed insertion is rolled back.
bool add_option(HWND combo, const wchar_t *label, std::uint32_t value) noexcept;
bool select_option(HWND combo, std::uint32_t value) noexcept;
bool selected_option(HWND combo, std::uint32_t &value) noexcept;
// Retain controls and their state when expanding a diagnostic/advanced panel.
void show_group(HWND parent, const int *ids, std::size_t count, bool visible) noexcept;
// Move/resize a top-level window to requested client size, clamped to its monitor work area.
bool resize_client(HWND window, int width, int height) noexcept;
}
