#pragma once
#include "LedoGDICheckGeometry.hpp"
// Shared Predator action paths, original 24-unit grid; Refresh from core; Trash new.
namespace ledo_gdi::action_geometry {
enum class ActionIcon : unsigned { Save=1, Reset, Check, Battery, Stop, Cancel, Export, Import, Repeat, Gear, Info, Refresh, Trash };
template<ActionIcon icon,class DrawContext> inline void action_glyph(DrawContext& c){
 if constexpr(icon==ActionIcon::Save){c.path({{4,3},{17,3},{21,7},{21,21},{3,21},{3,3},{4,3}});c.path({{7,3},{7,10},{16,10},{16,3}});c.rounded(7,14,17,21,1);}
 else if constexpr(icon==ActionIcon::Reset){c.curve(4,10,{{6,3},{17,2},{20,9},{25,18},{12,25},{5,18}});c.path({{3,4},{3,11},{10,11}});}
 else if constexpr(icon==ActionIcon::Check){c.path({{check_geometry::ax,check_geometry::ay},{check_geometry::bx,check_geometry::by},{check_geometry::cx,check_geometry::cy}});}
 else if constexpr(icon==ActionIcon::Battery){c.rounded(2,6,20,18,2);c.path({{20,10},{23,10},{23,14},{20,14}});c.path({{11,8},{8,13},{13,13},{10,16}});}
 else if constexpr(icon==ActionIcon::Stop){c.rounded(5,5,19,19,2);}
 else if constexpr(icon==ActionIcon::Cancel){c.line(5,5,19,19);c.line(5,19,19,5);}
 else if constexpr(icon==ActionIcon::Export||icon==ActionIcon::Import){c.path({{4,3},{15,3},{20,8},{20,21},{4,21},{4,3}});c.path({{15,3},{15,8},{20,8}});if constexpr(icon==ActionIcon::Export){c.line(12,18,12,10);c.path({{8,14},{12,10},{16,14}});}else{c.line(12,10,12,18);c.path({{8,14},{12,18},{16,14}});}}
 else if constexpr(icon==ActionIcon::Repeat){c.path({{3,8},{3,5},{19,5},{19,9}});c.path({{15,5},{19,9},{23,5}});c.path({{21,16},{21,19},{5,19},{5,15}});c.path({{1,19},{5,15},{9,19}});}
 else if constexpr(icon==ActionIcon::Gear){c.circle(12,12,4);c.path({{10,2},{14,2},{15,5},{18,6},{21,5},{23,9},{20,11},{20,13},{23,15},{21,19},{18,18},{15,19},{14,22},{10,22},{9,19},{6,18},{3,19},{1,15},{4,13},{4,11},{1,9},{3,5},{6,6},{9,5},{10,2}});}
 else if constexpr(icon==ActionIcon::Info){c.circle(12,12,10);c.line(12,11,12,17);c.circle(12,7,1);}
 else if constexpr(icon==ActionIcon::Refresh){c.curve(20,8,{{16,0},{5,2},{4,10},{2,18},{11,23},{17,19}});c.path({{15,8},{20,8},{20,3}});c.path({{17,15},{17,19},{22,19}});}
 else if constexpr(icon==ActionIcon::Trash){c.path({{3,6},{21,6}});c.path({{8,6},{8,3},{16,3},{16,6}});c.path({{5,6},{6,21},{18,21},{19,6}});c.line(10,10,10,17);c.line(14,10,14,17);}
}
template<class DrawContext> inline void action_glyph(DrawContext& c,ActionIcon icon){switch(icon){
 case ActionIcon::Save:action_glyph<ActionIcon::Save>(c);break;
 case ActionIcon::Reset:action_glyph<ActionIcon::Reset>(c);break;
 case ActionIcon::Check:action_glyph<ActionIcon::Check>(c);break;
 case ActionIcon::Battery:action_glyph<ActionIcon::Battery>(c);break;
 case ActionIcon::Stop:action_glyph<ActionIcon::Stop>(c);break;
 case ActionIcon::Cancel:action_glyph<ActionIcon::Cancel>(c);break;
 case ActionIcon::Export:action_glyph<ActionIcon::Export>(c);break;
 case ActionIcon::Import:action_glyph<ActionIcon::Import>(c);break;
 case ActionIcon::Repeat:action_glyph<ActionIcon::Repeat>(c);break;
 case ActionIcon::Gear:action_glyph<ActionIcon::Gear>(c);break;
 case ActionIcon::Info:action_glyph<ActionIcon::Info>(c);break;
 case ActionIcon::Refresh:action_glyph<ActionIcon::Refresh>(c);break;
 case ActionIcon::Trash:action_glyph<ActionIcon::Trash>(c);break;
}}
}
