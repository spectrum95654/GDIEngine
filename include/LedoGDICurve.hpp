#pragma once
#include "LedoGDICurveModel.hpp"
#include "LedoGDIUI.hpp"
#include "LedoGDIStrokeModel.hpp"
namespace ledo_gdi {
struct CurveMarker {const wchar_t* label=nullptr;unsigned temperature=0,accepted=127,preview=127;COLORREF color=RGB(0,0,0);};
CurvePlot thermal_plot(RECT bounds,unsigned dpi)noexcept;
// Host owns samples, curves, selection, input capture, and invalidation. No sensor reads/writes.
void draw_thermal_curves(HDC dc,RECT bounds,unsigned dpi,HFONT font,const Theme& theme,const ThermalCurve& cpu,const ThermalCurve& gpu,bool gpu_selected,unsigned enabled_mask,const std::array<CurveMarker,3>& markers,StrokeStyle active={3,true},StrokeStyle inactive={1,true})noexcept;
}
namespace ledo_gdi {
// Two curves, owned by the control. Host receives WM_COMMAND with this notification
// after a committed edit; use get_curve_editor to retrieve the new values.
inline constexpr unsigned LEDO_GDI_CURVE_CHANGED=0x0701;
HWND create_curve_editor(HWND parent,int id,const ThermalCurve& first,const ThermalCurve& second) noexcept;
bool set_curve_editor(HWND,const ThermalCurve&,const ThermalCurve&,bool second_selected,unsigned enabled_mask=3) noexcept;
bool get_curve_editor(HWND,ThermalCurve&,ThermalCurve&) noexcept;
// Copies three labels (up to 70 characters each). Null label hides a marker.
bool set_curve_editor_markers(HWND,const std::array<CurveMarker,3>&) noexcept;
// Read-only mode retains full telemetry and curve rendering.
bool set_curve_editor_editable(HWND,bool) noexcept;
}
