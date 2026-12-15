// Derived from AJ159APEXControl v0.1.18 NativeUi.cpp; generalized for DPI.
#include "LedoGDIDesktop.hpp"
#include <dwmapi.h>
namespace ledo_gdi {
namespace {
struct FontContext { HFONT normal, heading; HWND heading_control, monospace; };
BOOL CALLBACK apply_font(HWND child, LPARAM param) noexcept {
 const auto& c=*reinterpret_cast<const FontContext*>(param);
 if(child!=c.monospace) SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(child==c.heading_control?c.heading:c.normal),TRUE);
 return TRUE;
}
}
WindowFonts::WindowFonts(unsigned dpi) noexcept {
 NONCLIENTMETRICSW m{};m.cbSize=sizeof(m);
 if(!dpi)dpi=96;
 if(!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS,sizeof(m),&m,0,dpi)){
  if(!SystemParametersInfoW(SPI_GETNONCLIENTMETRICS,sizeof(m),&m,0))return;
  const auto system_dpi=GetDpiForSystem();
  m.lfMessageFont.lfHeight=MulDiv(m.lfMessageFont.lfHeight,dpi,system_dpi?system_dpi:96);
 }
 normal_.reset(CreateFontIndirectW(&m.lfMessageFont));
 m.lfMessageFont.lfWeight=FW_SEMIBOLD;heading_.reset(CreateFontIndirectW(&m.lfMessageFont));
}
void WindowFonts::apply(HWND w,HWND heading,HWND monospace)const noexcept {
 if(!w)return;
 auto normal=normal_?normal_.get():static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
 FontContext c{normal,heading_?heading_.get():normal,heading,monospace};
 EnumChildWindows(w,apply_font,reinterpret_cast<LPARAM>(&c));
}
bool prefer_rounded_corners(HWND window) noexcept {
 constexpr DWORD attribute=33, round=2;
 return window&&SUCCEEDED(DwmSetWindowAttribute(window,attribute,&round,sizeof(round)));
}
}
