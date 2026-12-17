#pragma once
#include "GDIVisualMetrics.hpp"
// Stable IDs: 0..12 are the original PredatorNative states, 13..16
// are the existing battery/ALS states. Append new states only.
namespace gdi_engine {
enum class OsdState : unsigned {
 Turbo, Performance, Balanced, Quiet, Eco, CapsOn, CapsOff, NumOn, NumOff,
 MicMuted, MicActive, TouchpadOff, TouchpadOn, Battery, BatteryCharging,
 AlsOn, AlsOff, ScrollOn, ScrollOff, Count
};
inline constexpr unsigned osd_state_count=static_cast<unsigned>(OsdState::Count);
inline constexpr unsigned osd_width=156,osd_height=156,osd_radius=7;
inline constexpr int osd_icon_center_y=48,osd_original_icon_size=70,osd_device_icon_size=58;
inline constexpr int osd_name_size=font_title,osd_state_size=font_secondary,osd_value_size=font_value;
struct OsdPresentation {const wchar_t* name;const wchar_t* subtitle;bool numeric;};
constexpr bool valid_osd(OsdState s) noexcept {return static_cast<unsigned>(s)<osd_state_count;}
constexpr bool battery_osd_state(OsdState s) noexcept {return s==OsdState::Battery||s==OsdState::BatteryCharging;}
constexpr bool valid_osd_value(OsdState s,int percent) noexcept {
 return valid_osd(s)&&(!battery_osd_state(s)||(percent>=0&&percent<=100));
}
constexpr OsdPresentation osd_presentation(OsdState s) noexcept {
 switch(s){
 case OsdState::Turbo:return {L"Turbo",L"",false};
 case OsdState::Performance:return {L"Rendimiento",L"",false};
 case OsdState::Balanced:return {L"Equilibrado",L"",false};
 case OsdState::Quiet:return {L"Silencioso",L"",false};
 case OsdState::Eco:return {L"Eco",L"",false};
 case OsdState::CapsOn:return {L"Bloq Mayús",L"Activado",false};
 case OsdState::CapsOff:return {L"Bloq Mayús",L"Desactivado",false};
 case OsdState::NumOn:return {L"Bloq Num",L"Activado",false};
 case OsdState::NumOff:return {L"Bloq Num",L"Desactivado",false};
 case OsdState::MicMuted:return {L"Micrófono",L"Silenciado",false};
 case OsdState::MicActive:return {L"Micrófono",L"Activo",false};
 case OsdState::TouchpadOff:return {L"Touchpad",L"Desactivado",false};
 case OsdState::TouchpadOn:return {L"Touchpad",L"Activo",false};
 case OsdState::Battery:return {L"Batería",L"Batería",true};
 case OsdState::BatteryCharging:return {L"Batería",L"Cargando",true};
 case OsdState::AlsOn:return {L"ALS",L"Activado",false};
 case OsdState::AlsOff:return {L"ALS",L"Desactivado",false};
 case OsdState::ScrollOn:return {L"Bloq Despl",L"Activado",false};
 case OsdState::ScrollOff:return {L"Bloq Despl",L"Desactivado",false};
 default:return {L"",L"",false};
 }
}
constexpr bool osd_uses_predator_geometry(OsdState s) noexcept {
 return static_cast<unsigned>(s)<13||s==OsdState::ScrollOn||s==OsdState::ScrollOff;
}
}
