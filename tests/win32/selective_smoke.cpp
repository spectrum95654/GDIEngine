#include "GDIEngine.hpp"
#include <cstdio>
int main(){using namespace gdi_engine;
 DibSurface d;if(!d.ensure(nullptr,64))return 1;
 unsigned enabled=0;for(auto g:{Glyph::System,Glyph::Memory,Glyph::Graphics,Glyph::Report,Glyph::Refresh,Glyph::Save})if(basic_glyph_available(g))++enabled;
 if(!basic_glyph_available(Glyph::System)||!basic_glyph_available(Glyph::Refresh))return 2;
 draw(d.dc(),16,32,24,Glyph::System,RGB(0,0,0),RGB(255,255,255));
 draw(d.dc(),48,32,24,Glyph::Refresh,RGB(0,0,0),RGB(255,255,255));
 for(auto g:{Glyph::Crosshair,Glyph::MicrophoneMute,Glyph::ShieldCheck,Glyph::WifiOff,Glyph::BluetoothOff,Glyph::EthernetOff,Glyph::MonitorOff,Glyph::CameraOff,Glyph::BellOff,Glyph::PinOff,Glyph::TaskbarHide})if(basic_glyph_available(g))draw(d.dc(),32,32,24,g,RGB(0,0,0),RGB(255,255,255));
 std::printf("Selected core icons: %u\n",enabled);return 0;
}
