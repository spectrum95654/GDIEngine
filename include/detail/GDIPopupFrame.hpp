#pragma once
#include "GDITheme.hpp"
namespace gdi_engine::detail {
inline int popup_diameter(unsigned dpi,int w,int h) noexcept {
 return std::max(1,std::min({scale(2*popup_radius,dpi),w,h}));
}
inline HRGN popup_region(int w,int h,unsigned dpi) noexcept {
 if(w<=0||h<=0)return nullptr;
 int d=popup_diameter(dpi,w,h);return CreateRoundRectRgn(0,0,w,h,d,d);
}
inline bool shape_popup(HWND h,int w,int ht,unsigned dpi) noexcept {
 auto r=popup_region(w,ht,dpi);if(!r)return false;
 if(SetWindowRgn(h,r,FALSE))return true;DeleteObject(r);return false;
}
// Keep the native window region for clipping/hit testing. Smooth the interior
// edge using the same frame renderer as controls; no host-color assumption.
// The external region remains binary (per-pixel desktop alpha is not provided).
inline constexpr COLORREF popup_edge_color(const Theme& t) noexcept {
 return t.selected_text!=CLR_INVALID?t.text:(GetRValue(t.background)<128?RGB(98,98,98):RGB(166,166,166));
}
inline void paint_popup_surface(HDC dc,RECT r,unsigned dpi,const Theme& t) noexcept {
 // Preserve the already validated corner geometry; reinforce only the one-pixel edge.
 paint_rounded_frame(dc,r,scale(popup_radius,dpi),t.border,t.surface,popup_edge_color(t),std::max(1,scale(popup_border,dpi)));
}
}
