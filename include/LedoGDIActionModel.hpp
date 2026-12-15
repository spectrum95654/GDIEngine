#pragma once
#include "LedoGDILayout.hpp"
#include "LedoGDIVisualMetrics.hpp"
#include "LedoGDIActionGeometry.hpp"
namespace ledo_gdi {
enum class Action {Accept,Cancel,Yes,No,Apply,Close,Save,Restore,Refresh,Import,Export,Delete};
enum class ActionRole {Primary,Secondary,Danger};
enum class ActionState {Normal,Hover,Pressed,Disabled};
struct ActionSpec {const wchar_t* label;action_geometry::ActionIcon icon;ActionRole role;};
constexpr ActionSpec action_spec(Action action) noexcept {
 using I=action_geometry::ActionIcon;using R=ActionRole;
 switch(action){
 case Action::Accept:return {L"Aceptar",I::Check,R::Primary};
 case Action::Cancel:return {L"Cancelar",I::Cancel,R::Secondary};
 case Action::Yes:return {L"Sí",I::Check,R::Primary};
 case Action::No:return {L"No",I::Cancel,R::Secondary};
 case Action::Apply:return {L"Aplicar",I::Check,R::Primary};
 case Action::Close:return {L"Cerrar",I::Cancel,R::Secondary};
 case Action::Save:return {L"Guardar",I::Save,R::Secondary};
 case Action::Restore:return {L"Restaurar",I::Reset,R::Secondary};
 case Action::Refresh:return {L"Actualizar",I::Refresh,R::Secondary};
 case Action::Import:return {L"Importar",I::Import,R::Secondary};
 case Action::Export:return {L"Exportar",I::Export,R::Secondary};
 case Action::Delete:return {L"Eliminar",I::Trash,R::Danger};
 }
 return {L"",I::Cancel,R::Secondary};
}
constexpr ActionState action_state(bool disabled,bool pressed,bool hover) noexcept{return disabled?ActionState::Disabled:pressed?ActionState::Pressed:hover?ActionState::Hover:ActionState::Normal;}
struct ActionPalette {std::uint32_t paper,border,ink;}; // 0xRRGGBB, independent of COLORREF
constexpr ActionPalette action_palette(bool dark,ActionRole role,ActionState state) noexcept {
 const bool hot=state==ActionState::Hover,down=state==ActionState::Pressed;
 const auto edge=dark?0x4B4B4Bu:0xCCCCCCu,ink=dark?0xEEEEEEu:0x252525u;
 if(state==ActionState::Disabled)return {dark?0x202020u:0xEEEEEEu,dark?0x333333u:0xDDDDDDu,dark?0x777777u:0x999999u};
 if(role==ActionRole::Primary){auto accent=dark?0x51A8EDu:0x0078D7u;return {dark?(down?0x34536Eu:hot?0x2C475Fu:0x243B50u):(down?0xC7E2F8u:hot?0xD5E9FAu:0xE1EFFCu),accent,ink};}
 if(role==ActionRole::Danger){auto danger=dark?0xF08084u:0xD13438u;return {dark?(down?0x653235u:hot?0x50282Bu:0x252525u):(down?0xF9C9CDu:hot?0xFDE8EAu:0xFFFFFFu),hot||down?danger:edge,danger};}
 return {dark?(down?0x454545u:hot?0x353535u:0x252525u):(down?0xDDDDDDu:hot?0xEAEAEAu:0xFFFFFFu),edge,ink};
}
inline constexpr int action_height=standard_visual_metrics.control_height,action_min_width=100,action_radius=standard_visual_metrics.button_radius,action_icon_size=standard_visual_metrics.icon_size,action_gap=standard_visual_metrics.gap,action_padding=10,action_button_gap=8,action_font_size=12;
inline int action_width(int text_pixels,unsigned dpi) noexcept {
 auto width=static_cast<std::int64_t>(std::max(0,text_pixels))+scale(action_icon_size,dpi)+scale(action_gap,dpi)+2LL*scale(action_padding,dpi);
 return std::max(scale(action_min_width,dpi),static_cast<int>(std::min<std::int64_t>(width,INT32_MAX)));
}
struct ActionContent {Box icon,label;};
inline ActionContent action_content(Box bounds,int text_pixels,unsigned dpi) noexcept {
 ActionContent out{};const int pad=scale(action_padding,dpi),gap=scale(action_gap,dpi),n=scale(action_icon_size,dpi);
 if(bounds.width<2*pad+n||bounds.height<n)return out;
 const int available=bounds.width-2*pad-n-gap;
 const int text=std::clamp(text_pixels,0,std::max(0,available));
 const int total=n+(text?gap+text:0),start=bounds.x+(bounds.width-total)/2;
 out.icon={start,bounds.y+(bounds.height-n)/2,n,n};
 if(text)out.label={start+n+gap,bounds.y,text,bounds.height};return out;
}
}
