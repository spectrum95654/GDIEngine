#include "LedoGDIList.hpp"
#include <cassert>
#include <cstdio>
using namespace ledo_gdi;
namespace {
struct Counts { DWORD gdi, user; };
Counts counts(){
    GdiFlush();auto process=GetCurrentProcess();
    return {GetGuiResources(process,GR_GDIOBJECTS),GetGuiResources(process,GR_USEROBJECTS)};
}
void report(Counts before,Counts after,const char* phase){
    std::fprintf(stderr,"%s: GDI %lu -> %lu; USER %lu -> %lu\n",phase,
        static_cast<unsigned long>(before.gdi),static_cast<unsigned long>(after.gdi),
        static_cast<unsigned long>(before.user),static_cast<unsigned long>(after.user));
    std::fflush(stderr);
}
void check(Counts expected,const char* phase){
    const auto actual=counts();
    if(actual.gdi!=expected.gdi||actual.user!=expected.user)report(expected,actual,phase);
    assert(actual.gdi==expected.gdi&&actual.user==expected.user);
}
void glyphs(DibSurface& surface){
    auto dc=surface.dc();auto bits=surface.bits();
 assert(static_cast<unsigned>(ListGlyph::Count)==17);
 for(bool dark:{false,true}){auto t=list_theme(dark);const auto bg=dark?0x191919u:0xf5f5f5u;for(unsigned i=0;i<17;++i){auto g=static_cast<ListGlyph>(i);assert(*list_glyph_name(g));for(int size:{16,24,48,96}){fill(dc,{0,0,512,512},t.background);draw_list_glyph(dc,g,{0,0,size,size},t.accent,t.background);GdiFlush();bool ink=false;for(int y=0;y<size;++y)for(int x=0;x<size;++x)ink|=(bits[y*512+x]&0xffffff)!=bg;assert(ink);}}}
 fill(dc,{0,0,512,512},RGB(0,0,0));draw_list_glyph(dc,ListGlyph::CircleCheck,{0,0,96,96},RGB(40,120,188),RGB(0,0,0));GdiFlush();bool white=false;for(int y=0;y<96;++y)for(int x=0;x<96;++x)white|=(bits[y*512+x]&0xffffff)==0xffffff;assert(white);
}
void widgets(HDC dc,HFONT font,bool dark){
 ListRowView row{L"Controlador de ejemplo",L"12/2026",L"Archivo de prueba",L"32 MB",L"Disponible",true,true,true};auto t=list_theme(dark);int h=measure_list_row(dc,font,480,96,row);assert(h>=54);paint_list_row(dc,{0,20,480,20+h},96,font,t,row);paint_list_header(dc,{0,0,480,20},96,font,t,SelectionMark::Partial,L"Elemento",L"Tamaño",L"Estado");DetailField fields[]={{L"Fabricante",L"Ejemplo"},{L"ID",L"123"}};int a=detail_section(dc,{0,100,480,300},96,font,t,L"Detalle",ListGlyph::Info,fields,2,2,false);assert(a>22);assert(a==detail_section(dc,{0,100,480,300},96,font,t,L"Detalle",ListGlyph::Info,fields,2,2,true));paint_list_counter(dc,{0,300,140,336},96,font,t,L"Todos",L"4",{true,false,false,false});paint_list_button(dc,{0,340,140,376},96,font,t,ListGlyph::Refresh,L"Actualizar",{});paint_list_scrollbar(dc,{480,0,484,400},t,{10,50});
}
void frame(DibSurface& surface,HFONT font){
    auto dc=surface.dc();
    const auto previous_font=GetCurrentObject(dc,OBJ_FONT);
    const auto previous_pen=GetCurrentObject(dc,OBJ_PEN);
    const auto previous_brush=GetCurrentObject(dc,OBJ_BRUSH);
    const auto previous_bitmap=GetCurrentObject(dc,OBJ_BITMAP);
    glyphs(surface);widgets(dc,font,false);widgets(dc,font,true);
    GdiFlush();
    assert(GetCurrentObject(dc,OBJ_FONT)==previous_font);
    assert(GetCurrentObject(dc,OBJ_PEN)==previous_pen);
    assert(GetCurrentObject(dc,OBJ_BRUSH)==previous_brush);
    assert(GetCurrentObject(dc,OBJ_BITMAP)==previous_bitmap);
}
void lifetime(){
    DibSurface surface;assert(surface.ensure(nullptr,512));
    GdiOwner<HFONT> font(create_font(96,12,L"Segoe UI"));assert(font);
    frame(surface,font.get());
}
}
int main(){
    const auto cold=counts();
    // Windows may realize fonts and stock objects lazily on first use.
    // Establish a steady-state reference; no growth is permitted thereafter.
    lifetime();
    const auto warm=counts();report(cold,warm,"Cold -> warm");
    for(int i=0;i<3;++i){lifetime();check(warm,"complete surface/font lifetime");}
    {
        DibSurface surface;assert(surface.ensure(nullptr,512));
        GdiOwner<HFONT> font(create_font(96,12,L"Segoe UI"));assert(font);
        frame(surface,font.get());
        const auto live=counts();
        for(int i=0;i<8;++i){frame(surface,font.get());check(live,"all glyphs and widgets");}
        for(int i=0;i<50;++i){widgets(surface.dc(),font.get(),i%2!=0);check(live,"list widgets");}
    }
    check(warm,"final destruction");
}
