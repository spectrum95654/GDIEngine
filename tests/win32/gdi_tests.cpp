// Public headers must work in clients that include the Windows RPC declarations first.
#include <windows.h>
#include <rpc.h>
#include <rpcndr.h>
#ifndef small
#define small char
#endif
#include "GDISmoothControls.hpp"
#include "GDIRoundedCheckbox.hpp"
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
    draw_frame();draw_frame();const DWORD before=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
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
    // Production BitBlt: a single grow-only composition DIB, mixed sizes,
    // independent scalar RGB reference, partial clipping and untouched pixels.
    {
        IconWorkspace cache(IconWorkspace::default_budget,false);
        DibSurface a,b;assert(a.ensure(nullptr,128)&&b.ensure(nullptr,128));
        const DWORD start=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        const COLORREF ink=RGB(19,173,61),paper=RGB(220,224,230),sentinel=RGB(3,5,7);
        const auto rgb=[](COLORREF c){return (std::uint32_t(GetRValue(c))<<16)|(std::uint32_t(GetGValue(c))<<8)|GetBValue(c);};
        // A first large hit reserves capacity; smaller hits must not reallocate.
        for(int n:{96,13,40,17,32,96,13}){
            const int x=9,y=11;
            draw(b.dc(),x+n/2,y+n/2,n,Glyph::System,RGB(255,255,255),RGB(0,0,0));GdiFlush();
            const auto prior=cache.stats();
            draw(a.dc(),x+n/2,y+n/2,n,Glyph::System,ink,paper,&cache);
            fill(a.dc(),{0,0,128,128},sentinel);
            {DcState state(a.dc());assert(state);IntersectClipRect(a.dc(),x+2,y+3,x+n-1,y+n-2);
             draw(a.dc(),x+n/2,y+n/2,n,Glyph::System,ink,paper,&cache);}
            GdiFlush();
            const auto mix=[](unsigned i,unsigned p,unsigned w){return (i*w+p*(16-w)+8)/16;};
            for(int yy=0;yy<128;++yy)for(int xx=0;xx<128;++xx){
                auto expected=rgb(sentinel);
                if(xx>=x+2&&xx<x+n-1&&yy>=y+3&&yy<y+n-2){
                    const auto gray=b.bits()[yy*128+xx]&255u,w=(gray*16+127)/255;
                    expected=(mix(GetRValue(ink),GetRValue(paper),w)<<16)|(mix(GetGValue(ink),GetGValue(paper),w)<<8)|mix(GetBValue(ink),GetBValue(paper),w);
                }
                assert((a.bits()[yy*128+xx]&0xffffffu)==expected);
            }
            assert(cache.stats().hits>=prior.hits+1);
            assert(cache.composition_bytes()==96u*96u*4u);
            assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==start+2);
        }
        cache.release_scratch();assert(cache.composition_bytes()==0);
        assert(cache.coverage_bytes()>0&&GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==start);
        draw(a.dc(),16,16,13,Glyph::System,ink,paper,&cache);GdiFlush();
        assert(cache.composition_bytes()==13u*13u*4u);
        cache.clear();assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==start);
    }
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
    assert(GetPixel(dc,15,15)==RGB(20,40,60)&&GetPixel(dc,5,5)==RGB(1,2,3));
    // Huge client, tiny dirty rectangle: backing storage and coordinate mapping
    // depend on the dirty region, not on the entire window.
    SetWindowPos(host,nullptr,0,0,2560,1600,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    fill(dc,{0,0,400,300},RGB(1,2,3));
    {DcState guard(dc);assert(guard);IntersectClipRect(dc,200,150,220,170);
     paint_frame(host,dc,[&](HDC dst){RECT clip{};assert(GetClipBox(dst,&clip)!=ERROR);assert(clip.left==200&&clip.top==150&&clip.right==220&&clip.bottom==170);fill(dst,{200,150,220,170},RGB(9,10,11));});}
    GdiFlush();assert(GetPixel(dc,210,160)==RGB(9,10,11)&&GetPixel(dc,199,149)==RGB(1,2,3));
    // Reuse across smaller regions, reentrant painting and bounded resources.
    release_paint_surfaces();GdiFlush();
    const auto clean=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    HDC reused=nullptr;
    paint_region(dc,{0,0,100,80},[&](HDC dst){reused=dst;assert(dst!=dc);fill(dst,{0,0,100,80},RGB(20,40,60));});
    const auto warm=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    assert(warm==clean+2&&detail::frame_dib_slot().surface.bytes()<=detail::frame_dib_budget);
    for(int i=0;i<100;++i)paint_region(dc,{20,30,60,50},[&](HDC dst){
        assert(dst==reused);fill(dst,{20,30,60,50},RGB(40,60,80));
        paint_region(dst,{25,35,30,40},[&](HDC nested){assert(nested!=dst);fill(nested,{25,35,30,40},RGB(9,8,7));});
    });
    GdiFlush();assert(GetPixel(dc,26,36)==RGB(9,8,7)&&GetPixel(dc,21,31)==RGB(40,60,80)&&GetPixel(dc,10,10)==RGB(20,40,60));
    assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==warm);
    // Disjoint destination clip: preserve the gap between its rectangles.
    fill(dc,{0,0,100,80},RGB(1,2,3));
    {DcState guard(dc);assert(guard);GdiOwner<HRGN> a(CreateRectRgn(4,4,12,12)),b(CreateRectRgn(30,30,40,40));
     assert(a&&b);assert(CombineRgn(a.get(),a.get(),b.get(),RGN_OR)==COMPLEXREGION);SelectClipRgn(dc,a.get());
     paint_region(dc,{0,0,100,80},[](HDC dst){fill(dst,{0,0,100,80},RGB(8,9,10));});}
    GdiFlush();assert(GetPixel(dc,5,5)==RGB(8,9,10)&&GetPixel(dc,35,35)==RGB(8,9,10)&&GetPixel(dc,20,20)==RGB(1,2,3));
    // A wider reused DIB must not change a smaller raster's row stride.
    assert(smooth_controls::raster(dc,0,0,80,30,[](double,double){return RGB(9,10,11);}));
    assert(smooth_controls::raster(dc,30,40,9,7,[](double,double y){return y<3?RGB(19,20,21):RGB(29,30,31);}));
    GdiFlush();assert(GetPixel(dc,31,41)==RGB(19,20,21)&&GetPixel(dc,31,45)==RGB(29,30,31));
    release_paint_surfaces();GdiFlush();assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==clean);
    DestroyWindow(host);
    SelectObject(dc,old);DeleteObject(f);DeleteObject(bm);DeleteDC(dc);
}
