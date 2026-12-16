#pragma once
namespace gdi_engine {
struct VisualMetrics {int control_height=32,button_radius=8,icon_size=16,text_size=13,small_text_size=11,gap=6;};
inline constexpr VisualMetrics standard_visual_metrics{};
inline constexpr int icon_sizes[]={12,16,20,24,32,40,48};
inline constexpr int font_secondary=12,font_title=14,font_value=22,font_credit=11;
inline constexpr wchar_t default_font_face[]=L"Segoe UI";
constexpr int centered_inset(int outer,int inner) noexcept {return outer>inner?(outer-inner)/2:0;}
struct SliderStyle {bool filled=true;bool on_surface=false;};

}
