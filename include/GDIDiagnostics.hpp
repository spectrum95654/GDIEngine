#pragma once
#include "GDITheme.hpp"
#include "GDIVisualModels.hpp"
#include <array>
#include <cstdint>

namespace gdi_engine {
// Opt-in instrumentation. No background sampling and no global hooks.
struct ResourceSnapshot {
    DWORD gdi = 0, user = 0;
    IconWorkspace::Stats icons{};
};

inline ResourceSnapshot resource_snapshot(IconWorkspace *icons = nullptr) noexcept {
    auto p = GetCurrentProcess();
    return {GetGuiResources(p, GR_GDIOBJECTS), GetGuiResources(p, GR_USEROBJECTS),
            (icons ? icons : &shared_icon_workspace())->stats()};
}

class PaintMeasurement {
    LARGE_INTEGER start_{}, freq_{};

public:
    PaintMeasurement() noexcept {
        QueryPerformanceFrequency(&freq_);
        QueryPerformanceCounter(&start_);
    }

    double elapsed_ms() const noexcept {
        LARGE_INTEGER end{};
        QueryPerformanceCounter(&end);
        return freq_.QuadPart > 0 ? double(end.QuadPart - start_.QuadPart) * 1000 / freq_.QuadPart : 0.;
    }
};

// Capture actual invalid region before BeginPaint, using native GetUpdateRgn.
struct DirtyRegionSnapshot {
    std::uint64_t pixels = 0, client_pixels = 0;
    RECT bounds{};
    DWORD rectangles = 0;
};

DirtyRegionSnapshot inspect_dirty_region(HWND) noexcept;

struct InspectorOptions {
    bool bounds = true, margins = false, invalid = false;
};

// Paint-only overlays, coordinates in inspector parent client pixels; no hooks.
void paint_inspector(HDC, RECT, unsigned, const Theme &, HFONT, const RECT *, std::size_t, InspectorOptions,
                     RECT dirty = {}) noexcept;
}
