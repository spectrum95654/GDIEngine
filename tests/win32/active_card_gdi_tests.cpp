#include "LedoGDIPredatorActiveCard.hpp"
#include <cassert>
using namespace ledo_gdi;
namespace {
unsigned mask=0;
void icon(HDC,RECT r,COLORREF,COLORREF,ActiveCardSlot slot,const void*) noexcept {
 assert(r.right>r.left&&r.bottom>r.top);mask|=1u<<static_cast<unsigned>(slot);
}
}
int main(){
 DibSurface dib;assert(dib.ensure(nullptr,640));auto dc=dib.dc();assert(dc);
 RECT bounds{10,10,596,106};auto t=predator_active_card_light_theme();
 ActiveCardData generic;generic.available=true;generic.primary=L"Perfil";generic.icon=icon;
 paint_active_card(dc,bounds,96,t,nullptr,nullptr,nullptr,generic,RGB(189,212,229));
 assert(mask==63u);GdiFlush();assert(GetPixel(dc,270,32)==t.selected);assert(GetPixel(dc,300,54)==RGB(189,212,229));
 generic.available=false;mask=0;paint_active_card(dc,bounds,96,t,nullptr,nullptr,nullptr,generic);assert(mask==0);GdiFlush();assert(GetPixel(dc,270,32)==t.surface);
 PredatorActiveCardData p;p.profile=2;p.source=CardPowerSource::AC;p.battery_percent=80;p.pl1=L"80 W";p.pl2=L"160 W";p.gpu_reference=L"—";
 auto paint=[&]{paint_predator_active_card(dc,bounds,96,t,nullptr,nullptr,nullptr,p);paint_predator_active_card(dc,{10,120,596,216},96,dark_theme(),nullptr,nullptr,nullptr,p);};
 paint();GdiFlush();auto proc=GetCurrentProcess();auto g=GetGuiResources(proc,GR_GDIOBJECTS),u=GetGuiResources(proc,GR_USEROBJECTS);
 for(int i=0;i<40;++i){p.profile=i%5;p.battery_percent=static_cast<unsigned>(i)*3;paint();}GdiFlush();assert(GetGuiResources(proc,GR_GDIOBJECTS)==g&&GetGuiResources(proc,GR_USEROBJECTS)==u);
}
