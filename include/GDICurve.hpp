#pragma once
#include "GDICurveModel.hpp"
#include "GDIUI.hpp"
#include "GDIStrokeModel.hpp"

namespace gdi_engine {
struct CurveMarker {
    const wchar_t *label = nullptr;
    unsigned temperature = 0, accepted = 127, preview = 127;
    COLORREF color = RGB(0, 0, 0);
    int preview_curve = -1;
};

CurvePlot thermal_plot(RECT bounds, unsigned dpi) noexcept;
// Host owns samples, curves, selection, input capture, and invalidation. No sensor reads/writes.
void draw_thermal_curves(HDC dc, RECT bounds, unsigned dpi, HFONT font, const Theme &theme,
                         const ThermalCurve &cpu, const ThermalCurve &gpu, bool gpu_selected,
                         unsigned enabled_mask, const std::array<CurveMarker, 3> &markers,
                         StrokeStyle active = {2, true}, StrokeStyle inactive = {2, true}) noexcept;
}

namespace gdi_engine {
// Two curves, owned by the control. Host receives WM_COMMAND with this notification
// after a committed edit; use get_curve_editor to retrieve the new values.
inline constexpr unsigned GDI_ENGINE_CURVE_CHANGED = 0x0701;
HWND create_curve_editor(HWND parent, int id, const ThermalCurve &first, const ThermalCurve &second) noexcept;
bool set_curve_editor(HWND, const ThermalCurve &, const ThermalCurve &, bool second_selected,
                      unsigned enabled_mask = 3) noexcept;
bool get_curve_editor(HWND, ThermalCurve &, ThermalCurve &) noexcept;
// Copies three labels (up to 70 characters each). Null label hides a marker.
bool set_curve_editor_markers(HWND, const std::array<CurveMarker, 3> &) noexcept;
// Optional alternate paint view (e.g. a history chart). Borrowed callback/context;
// editing is suppressed while the alternate view is active. No sampling or timers.
using CurveAlternatePainter = void (*)(HDC, RECT, unsigned, HFONT, const Theme &, void *) noexcept;
bool set_curve_editor_alternate(HWND, CurveAlternatePainter, void *context = nullptr) noexcept;
// Read-only mode retains full telemetry and curve rendering.
bool set_curve_editor_editable(HWND, bool) noexcept;
}
