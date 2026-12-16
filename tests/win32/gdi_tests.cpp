#include "GDIUI.hpp"
#include "GDIResources.hpp"
#include <cassert>
#include <type_traits>
using namespace gdi_engine;
namespace {
struct StudioLikeState { GdiOwner<HFONT> font; };
struct StudioLikePage { StudioLikeState state{}; };
static_assert(std::is_nothrow_default_constructible_v<GdiOwner<HFONT>>);
static_assert(!std::is_convertible_v<HFONT, GdiOwner<HFONT>>);
}
int main(){
    StudioLikePage page{};assert(!page.state.font);
    page.state.font.reset(create_font(96,14,L"Segoe UI"));assert(page.state.font);
    GdiOwner<HFONT> moved=std::move(page.state.font);assert(moved&&!page.state.font);
    moved.reset();assert(!moved);
    HDC dc=CreateCompatibleDC(nullptr);assert(dc);
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=400;
    bi.bmiHeader.biHeight=-300;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    void* bits=nullptr;HBITMAP bm=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);assert(bm&&bits);
    HGDIOBJ old=SelectObject(dc,bm);assert(old&&old!=HGDI_ERROR);
    HFONT f=create_font(96,14,L"Segoe UI");assert(f);
    Theme theme;DrawContext c(dc,96,theme);
    auto draw_frame=[&]{
        c.background({0,0,400,300});c.panel({2,2,398,298});
        c.button({20,20,180,54},L"System",f,Glyph::System,{true,false,false,true});
        c.button({190,20,350,54},L"Memory",f,Glyph::Memory,{false,false,true,false});
        c.toggle({20,70,66,92},true);c.slider({20,110,200,140},50,0,100);c.progress({20,160,200,172},50,0,100);
        GdiFlush();
    };
    draw_frame();const DWORD before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    const auto saved_font=GetCurrentObject(dc,OBJ_FONT);const auto saved_pen=GetCurrentObject(dc,OBJ_PEN);
    for(int i=0;i<200;++i)draw_frame();
    assert(GetCurrentObject(dc,OBJ_FONT)==saved_font);assert(GetCurrentObject(dc,OBJ_PEN)==saved_pen);
    assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==before);
    assert(GetPixel(dc,40,166)==theme.accent);assert(GetPixel(dc,180,166)==theme.border);
    // Verify pixel equality between uncached and cached draws, including a recolor.
    const DWORD baseline=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    {
        IconWorkspace cache;
        draw(dc,40,40,20,Glyph::System,RGB(0,80,150),RGB(255,255,255),&cache);
        draw(dc,80,40,20,Glyph::System,RGB(20,180,90),RGB(240,240,240),&cache);
        draw(dc,120,40,20,Glyph::System,RGB(20,180,90),RGB(240,240,240));
        GdiFlush();
        for(int y=30;y<50;++y)for(int x=-10;x<10;++x)assert(GetPixel(dc,80+x,y)==GetPixel(dc,120+x,y));
        assert(cache.stats().hits==1&&cache.stats().misses==1);
        for(int i=0;i<200;++i)draw(dc,80,40,20,Glyph::System,RGB(20,180,90),RGB(240,240,240),&cache);
        assert(cache.stats().hits==201);
        // Large masks are allocated on demand; cached recolor equals direct rasterization.
        for(int size:{34,40,48,64,96,144,256}){
            const auto prior=cache.stats();
            DibSurface a,b;assert(a.ensure(nullptr,size)&&b.ensure(nullptr,size));
            draw(a.dc(),size/2,size/2,size,Glyph::System,theme.accent,theme.background,&cache);
            draw(a.dc(),size/2,size/2,size,Glyph::System,RGB(20,180,90),RGB(240,240,240),&cache);
            draw(b.dc(),size/2,size/2,size,Glyph::System,RGB(20,180,90),RGB(240,240,240));
            GdiFlush();for(int j=0;j<size*size;++j)assert((a.bits()[j]&0xffffffu)==(b.bits()[j]&0xffffffu));
            assert(cache.stats().hits==prior.hits+1&&cache.stats().misses==prior.misses+1);
            assert(cache.coverage_bytes()<=cache.cache_budget());
        }
        cache.release_scratch();assert(cache.composition_bytes()==0);
        assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==baseline);
        const auto prior=cache.stats();
        draw(dc,160,150,256,Glyph::System,theme.accent,theme.background,&cache);
        assert(cache.stats().hits==prior.hits+1);
        cache.set_cache_budget(0);assert(cache.coverage_bytes()==0&&cache.composition_bytes()==0);
        const auto disabled=cache.stats();
        draw(dc,80,40,20,Glyph::System,theme.accent,theme.background,&cache);
        assert(cache.stats().hits==disabled.hits&&cache.stats().misses==disabled.misses);
        cache.clear();assert(cache.stats().hits==0);
    }
    assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==baseline);
    // RectVisible must honor the current clip region.
    {DcState guard(dc);assert(guard);IntersectClipRect(dc,0,0,20,20);
     IconWorkspace cache;
     DrawContext with_cache(dc,96,theme,&cache);
     with_cache.button({100,100,200,130},L"Invisible",f,Glyph::Memory,{});
     assert(cache.stats().misses==0);}
    // Corners must match the declared solid host color, not the control face.
    for(unsigned dpi:{96u,120u,144u,192u})for(bool dark:{false,true}){
        auto bg=dark?RGB(29,35,43):RGB(242,245,248);
        auto face=dark?RGB(48,52,57):RGB(255,255,255);
        auto edge=dark?RGB(80,85,90):RGB(190,195,200);
        RECT r{10,10,10+scale(120,dpi),10+scale(32,dpi)};
        paint_rounded_frame(dc,r,scale(8,dpi),bg,face,edge);GdiFlush();
        assert(GetPixel(dc,r.left,r.top)==bg&&GetPixel(dc,r.right-1,r.top)==bg);
        assert(GetPixel(dc,r.left,r.bottom-1)==bg&&GetPixel(dc,r.right-1,r.bottom-1)==bg);
        assert(GetPixel(dc,(r.left+r.right)/2,(r.top+r.bottom)/2)==face);
        assert(GetPixel(dc,(r.left+r.right)/2,r.top)==edge);
    }
    auto host=CreateWindowW(L"STATIC",L"frame test",WS_POPUP,0,0,80,60,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);assert(host);
    fill(dc,{0,0,80,60},RGB(1,2,3));
    {DcState guard(dc);assert(guard);IntersectClipRect(dc,10,10,40,40);
     auto painter=[](HDC dst){fill(dst,{0,0,80,60},RGB(20,40,60));};
     paint_frame(host,dc,painter);GdiFlush();auto count=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
     for(int i=0;i<100;++i)paint_frame(host,dc,painter);
     GdiFlush();assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==count);}
    assert(GetPixel(dc,15,15)==RGB(20,40,60)&&GetPixel(dc,5,5)==RGB(1,2,3));DestroyWindow(host);
    SelectObject(dc,old);DeleteObject(f);DeleteObject(bm);DeleteDC(dc);
}
