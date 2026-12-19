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
#include <cstdio>
#include <type_traits>
using namespace gdi_engine;
namespace {
struct StudioLikeState { GdiOwner<HFONT> font; };
struct StudioLikePage { StudioLikeState state{}; };
static_assert(std::is_nothrow_default_constructible_v<GdiOwner<HFONT>>);
static_assert(!std::is_convertible_v<HFONT, GdiOwner<HFONT>>);
DWORD gdi_count() noexcept {GdiFlush();return GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);}
void expect_gdi(const char* phase,DWORD expected) {
    const auto actual=gdi_count();
    std::fprintf(stderr,"GDI [%s]: expected=%lu actual=%lu delta=%ld\n",phase,static_cast<unsigned long>(expected),static_cast<unsigned long>(actual),static_cast<long>(actual)-static_cast<long>(expected));
    assert(actual==expected);
}
// Native reference: deliberately does not use DibSurface, PaintDibLease,
// paint_region, DcState or GdiOwner. A one-time GDI initialization can only
// change the engine baseline if the independent reference reproduces it.
struct NativeDib {
    HDC dc{}; HBITMAP bitmap{}; HGDIOBJ previous{};
    NativeDib(int w,int h) {
        dc=CreateCompatibleDC(nullptr);assert(dc);
        BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
        bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
        void* bits=nullptr;bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);assert(bitmap&&bits);
        previous=SelectObject(dc,bitmap);assert(previous&&previous!=HGDI_ERROR);
    }
    NativeDib(const NativeDib&)=delete;NativeDib& operator=(const NativeDib&)=delete;
    ~NativeDib(){GdiFlush();assert(SelectObject(dc,previous)==bitmap);assert(DeleteDC(dc));assert(DeleteObject(bitmap));}
};
void native_fill(HDC dc,RECT r,COLORREF color){
    const auto previous=SetDCBrushColor(dc,color);assert(previous!=CLR_INVALID);
    assert(FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH))));
    assert(SetDCBrushColor(dc,previous)!=CLR_INVALID);
}
void check_no_application_clip(HDC dc){
    HRGN clip=CreateRectRgn(0,0,0,0);assert(clip);
    assert(GetClipRgn(dc,clip)==0);assert(DeleteObject(clip));
    RECT r{};const int kind=GetClipBox(dc,&r);
    assert(kind==SIMPLEREGION||kind==COMPLEXREGION);
    assert(r.left==0&&r.top==0&&r.right==100&&r.bottom==80);
}
// Verify the complete destination, including the gap and all four boundaries.
void check_complex_clip_pixels(HDC dc) {
    GdiFlush();
    for(int y=0;y<80;++y)for(int x=0;x<100;++x){
        const bool inside=(x>=4&&x<12&&y>=4&&y<12)||(x>=30&&x<40&&y>=30&&y<40);
        const auto expected=inside?RGB(8,9,10):RGB(1,2,3);
        const auto actual=GetPixel(dc,x,y);
        if(actual!=expected){
            std::fprintf(stderr,"GDI [clip pixel]: x=%d y=%d expected=%08lx actual=%08lx\n",x,y,static_cast<unsigned long>(expected),static_cast<unsigned long>(actual));
            assert(actual==expected);
        }
    }
}
// Match the original clip selection, bounding-box composition and clipped
// destination BitBlt with raw Win32 calls, including the GetClipRgn probe.
void native_complex_clip_cycle(){
    NativeDib target(100,80),scratch(36,36);
    const auto dst=target.dc,mem=scratch.dc;
    native_fill(dst,{0,0,100,80},RGB(1,2,3));
    bool first=true;
    auto draw=[&]{
        const int outer=SaveDC(dst);assert(outer);
        HRGN a=CreateRectRgn(4,4,12,12),b=CreateRectRgn(30,30,40,40);assert(a&&b);
        assert(CombineRgn(a,a,b,RGN_OR)==COMPLEXREGION);assert(SelectClipRgn(dst,a)==COMPLEXREGION);
        RECT dirty{};assert(GetClipBox(dst,&dirty)==COMPLEXREGION);
        assert(dirty.left==4&&dirty.top==4&&dirty.right==40&&dirty.bottom==40);
        const int saved=SaveDC(mem);assert(saved);
        assert(SetViewportOrgEx(mem,-dirty.left,-dirty.top,nullptr));
        const int kind=IntersectClipRect(mem,dirty.left,dirty.top,dirty.right,dirty.bottom);
        if(first||(kind!=SIMPLEREGION&&kind!=COMPLEXREGION))
            std::fprintf(stderr,"GDI [native IntersectClipRect]: result=%d (simple=%d complex=%d)\n",kind,SIMPLEREGION,COMPLEXREGION);
        first=false;
        // Windows may report COMPLEXREGION for a geometrically rectangular clip.
        // An empty clip or error is still a failure; actual geometry is tested
        // by the full destination pixel oracle below.
        assert(kind==SIMPLEREGION||kind==COMPLEXREGION);
        assert(BitBlt(mem,4,4,36,36,dst,4,4,SRCCOPY));
        native_fill(mem,{0,0,100,80},RGB(8,9,10));
        assert(BitBlt(dst,4,4,36,36,mem,4,4,SRCCOPY));
        assert(RestoreDC(mem,saved));
        assert(DeleteObject(b));assert(DeleteObject(a));assert(RestoreDC(dst,outer));
    };
    draw();draw();const auto warm=gdi_count();
    for(int i=0;i<100;++i)draw();
    expect_gdi("native 100 complex clip paints",warm);
    check_complex_clip_pixels(dst);
    const auto before_probe=gdi_count();check_no_application_clip(dst);
    std::fprintf(stderr,"GDI [native clip probe]: before=%lu after=%lu\n",static_cast<unsigned long>(before_probe),static_cast<unsigned long>(gdi_count()));
}
void trim_and_check(detail::PaintDibSlot& slot) {
    const auto dc=slot.surface.dc();assert(dc);
    assert(GetCurrentObject(dc,OBJ_BITMAP));
    release_paint_surfaces();GdiFlush();
    std::fprintf(stderr,"GDI [trim API]: success=%d\n",!slot.trim_failed);
    assert(!slot.trim_failed&&!slot.surface.dc()&&!slot.surface.bits()&&slot.surface.bytes()==0&&!slot.busy&&!slot.trim_pending);
    // Deleted handles are no longer ours. GetObjectType on a stale handle
    // is not a reliable lifetime test. Check API success and exact counts.
}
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
    // Each scenario owns its destination DC. Compare exact process counts
    // after destroying the destination as well as the engine-owned surfaces.
    release_paint_surfaces();const auto clean=gdi_count();
    {
        DibSurface target;assert(target.ensure_rect(nullptr,100,80));auto dst=target.dc();
        const auto start=gdi_count();HDC reused=nullptr;
        paint_region(dst,{0,0,100,80},[&](HDC out){reused=out;assert(out!=dst);fill(out,{0,0,100,80},RGB(20,40,60));});
        expect_gdi("frame warm",start+2);assert(detail::frame_dib_slot().surface.bytes()<=detail::frame_dib_budget);
        for(int i=0;i<100;++i)paint_region(dst,{20,30,60,50},[&](HDC out){
            assert(out==reused);fill(out,{20,30,60,50},RGB(40,60,80));
            paint_region(out,{25,35,30,40},[&](HDC nested){assert(nested!=out);fill(nested,{25,35,30,40},RGB(9,8,7));});
        });
        GdiFlush();assert(GetPixel(dst,26,36)==RGB(9,8,7)&&GetPixel(dst,21,31)==RGB(40,60,80)&&GetPixel(dst,10,10)==RGB(20,40,60));
        expect_gdi("100 nested frames",start+2);
        trim_and_check(detail::frame_dib_slot());expect_gdi("frame trim",start);
    }
    expect_gdi("frame target destroyed",clean);
    // Calibrate only against an independent native GDI reference. Never
    // absorb an unexplained change from an engine-owned surface into baseline.
    native_complex_clip_cycle();
    const auto native_clean=gdi_count();
    std::fprintf(stderr,"GDI [native first lifetime]: before=%lu after=%lu delta=%ld\n",static_cast<unsigned long>(clean),static_cast<unsigned long>(native_clean),static_cast<long>(native_clean)-static_cast<long>(clean));
    // A persistent change must stabilize across complete native lifetimes.
    // The exact warmed baseline is then required for every engine lifetime.
    for(int cycle=0;cycle<3;++cycle){native_complex_clip_cycle();expect_gdi("native complex clip target destroyed",native_clean);}
    for(int cycle=0;cycle<3;++cycle){
        DibSurface target;assert(target.ensure_rect(nullptr,100,80));auto dst=target.dc();
        fill(dst,{0,0,100,80},RGB(1,2,3));const auto start=gdi_count();
        auto clip_paint=[&]{
            const int saved=SaveDC(dst);assert(saved);
            HRGN a=CreateRectRgn(4,4,12,12),b=CreateRectRgn(30,30,40,40);assert(a&&b);
            assert(CombineRgn(a,a,b,RGN_OR)==COMPLEXREGION);assert(SelectClipRgn(dst,a)==COMPLEXREGION);
            paint_region(dst,{0,0,100,80},[](HDC out){fill(out,{0,0,100,80},RGB(8,9,10));});
            assert(DeleteObject(b));assert(DeleteObject(a));assert(RestoreDC(dst,saved));
        };
        clip_paint();clip_paint();const auto warm=gdi_count();
        for(int i=0;i<100;++i)clip_paint();
        expect_gdi("100 complex clip paints",warm);
        GdiFlush();check_complex_clip_pixels(dst);
        const auto before_probe=gdi_count();check_no_application_clip(dst);
        std::fprintf(stderr,"GDI [engine clip probe]: before=%lu after=%lu\n",static_cast<unsigned long>(before_probe),static_cast<unsigned long>(gdi_count()));
        trim_and_check(detail::frame_dib_slot());
        std::fprintf(stderr,"GDI [live clip target]: before=%lu after=%lu\n",static_cast<unsigned long>(start),static_cast<unsigned long>(gdi_count()));
        assert(target.reset_checked());expect_gdi("complex clip target destroyed",native_clean);
    }
    // A wider reused DIB must not change a smaller raster's row stride.
    {
        DibSurface target;assert(target.ensure_rect(nullptr,100,80));auto dst=target.dc();const auto start=gdi_count();
        assert(smooth_controls::raster(dst,0,0,80,30,[](double,double){return RGB(9,10,11);}));
        const auto raster=detail::raster_dib_slot().surface.dc();expect_gdi("raster warm",start+2);
        for(int i=0;i<100;++i)assert(smooth_controls::raster(dst,30,40,9,7,[](double,double y){return y<3?RGB(19,20,21):RGB(29,30,31);}));
        GdiFlush();assert(GetPixel(dst,31,41)==RGB(19,20,21)&&GetPixel(dst,31,45)==RGB(29,30,31));
        assert(detail::raster_dib_slot().surface.dc()==raster);expect_gdi("100 raster paints",start+2);
        trim_and_check(detail::raster_dib_slot());expect_gdi("raster trim",start);
    }
    expect_gdi("raster target destroyed",native_clean);
    // Trim during painting is deferred, never dropped or performed on a live HDC.
    {
        DibSurface target;assert(target.ensure_rect(nullptr,100,80));auto dst=target.dc();const auto start=gdi_count();
        for(auto* slot:{&detail::frame_dib_slot(),&detail::raster_dib_slot(),&detail::stroke_dib_slot()}){
            HDC leased=nullptr;
            {detail::PaintDibLease lease;assert(lease.acquire(*slot,dst,30,20,detail::raster_dib_budget));
             leased=lease.surface().dc();assert(GetCurrentObject(leased,OBJ_BITMAP));
             release_paint_surfaces();assert(slot->busy&&slot->trim_pending&&GetObjectType(leased)==OBJ_MEMDC);}
            GdiFlush();assert(!slot->trim_failed&&!slot->surface.dc()&&!slot->surface.bits()&&!slot->busy&&!slot->trim_pending);
            expect_gdi("deferred trim",start);
        }
        release_paint_surfaces();expect_gdi("idempotent trim",start);
    }
    expect_gdi("all scratch targets destroyed",native_clean);
    // Lowering a cache budget must not free a borrowed HDC or disable buffering.
    {
        DibSurface target;assert(target.ensure_rect(nullptr,64,64));auto dst=target.dc();const auto start=gdi_count();
        {detail::PaintDibLease lease;assert(lease.acquire(detail::frame_dib_slot(),dst,32,32,detail::frame_dib_budget));assert(paint_cache_stats().frame>=32u*32u*4u);set_paint_cache_limits({0,0,0});assert(paint_cache_stats().busy==1&&lease.surface().dc());}
        assert(paint_cache_stats().frame==0);expect_gdi("budget trim",start);
        paint_region(dst,{0,0,64,64},[](HDC dc){fill(dc,{0,0,64,64},RGB(18,40,66));});GdiFlush();assert(GetPixel(dst,32,32)==RGB(18,40,66));assert(paint_cache_stats().frame==0);expect_gdi("transient paint",start);
        set_paint_cache_limits({});assert(paint_cache_stats().limits.frame==detail::frame_dib_budget);
    }
    expect_gdi("budget target destroyed",native_clean);
    // Check exact baseline after every explicit creation/destruction cycle.
    for(int i=0;i<100;++i){
        DibSurface scratch;assert(scratch.ensure_rect(nullptr,32,24));
        assert(scratch.reset_checked());assert(!scratch.dc()&&!scratch.bits()&&scratch.bytes()==0);
        assert(scratch.reset_checked());assert(gdi_count()==native_clean);
    }
    expect_gdi("100 create/reset cycles",native_clean);
    DestroyWindow(host);
    SelectObject(dc,old);DeleteObject(f);DeleteObject(bm);DeleteDC(dc);
}
