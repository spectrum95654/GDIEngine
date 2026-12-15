#pragma once
#include "LedoGDITheme.hpp"
namespace ledo_gdi::detail {
inline int popup_diameter(unsigned dpi,int w,int h) noexcept {
 return std::max(1,std::min({scale(2*standard_visual_metrics.button_radius,dpi),w,h}));
}
inline HRGN popup_region(int w,int h,unsigned dpi) noexcept {
 if(w<=0||h<=0)return nullptr;
 int d=popup_diameter(dpi,w,h);return CreateRoundRectRgn(0,0,w,h,d,d);
}
inline bool shape_popup(HWND h,int w,int ht,unsigned dpi) noexcept {
 auto r=popup_region(w,ht,dpi);if(!r)return false;
 if(SetWindowRgn(h,r,FALSE))return true;DeleteObject(r);return false;
}
inline void paint_popup_outline(HDC dc,RECT r,unsigned dpi,const Theme& t) noexcept {
 int w=r.right-r.left,h=r.bottom-r.top;
 GdiOwner<HRGN> region(popup_region(w,h,dpi));
 if(region){DcState guard(dc);if(guard){SetDCBrushColor(dc,t.border);FrameRgn(dc,region.get(),static_cast<HBRUSH>(GetStockObject(DC_BRUSH)),1,1);return;}}
 // Fallback paints only the outline (no interior fill).
 DcState guard(dc);if(guard){SelectObject(dc,GetStockObject(NULL_BRUSH));SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,t.border);int d=popup_diameter(dpi,w,h);RoundRect(dc,r.left,r.top,r.right,r.bottom,d,d);}
}
}
