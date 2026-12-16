// Development-only comparison. Production GDIEngine has no WIC dependency.
#include "GDIEngine.hpp"
#include "detail/GDICoverageComposition.hpp"
#include <ocidl.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <psapi.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

using Microsoft::WRL::ComPtr;
using namespace gdi_engine;
namespace {
using Pixels = std::vector<std::uint32_t>;
using Bytes = std::vector<BYTE>;
constexpr std::array<Glyph,6> glyphs{Glyph::System,Glyph::Memory,Glyph::Search,Glyph::Usb,Glyph::Bluetooth,Glyph::HistoryChart};
constexpr int cold_count=2000, warm_count=100000;
constexpr COLORREF light_ink=RGB(40,40,40), light_paper=RGB(255,255,255);
constexpr COLORREF dark_ink=RGB(230,230,230), dark_paper=RGB(32,32,32);
constexpr COLORREF accent=RGB(0,100,180);
struct Style { COLORREF ink,paper; };
constexpr std::array<Style,3> styles{{{light_ink,light_paper},{accent,light_paper},{dark_ink,dark_paper}}};
void require(bool ok,const char* operation) { if(!ok) throw std::runtime_error(operation); }
void check(HRESULT hr,const char* operation) { if(FAILED(hr)) throw std::runtime_error(std::string(operation)+" HRESULT="+std::to_string(static_cast<unsigned long>(hr))); }
struct ComScope { ComScope(){check(CoInitializeEx(nullptr,COINIT_MULTITHREADED),"CoInitializeEx");} ~ComScope(){CoUninitialize();} };
struct Snapshot { long long qpc; std::uint64_t cpu; SIZE_T ws,private_bytes; DWORD gdi,user; };
std::uint64_t ticks(FILETIME t) { return (static_cast<std::uint64_t>(t.dwHighDateTime)<<32)|t.dwLowDateTime; }
Snapshot snapshot() {
    GdiFlush(); LARGE_INTEGER q{}; FILETIME c{},e{},k{},u{}; PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);
    HANDLE p=GetCurrentProcess();
    require(QueryPerformanceCounter(&q)!=0,"QPC");
    require(GetProcessTimes(p,&c,&e,&k,&u)!=0,"GetProcessTimes");
    require(GetProcessMemoryInfo(p,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof(m))!=0,"GetProcessMemoryInfo");
    return {q.QuadPart,ticks(k)+ticks(u),m.WorkingSetSize,m.PrivateUsage,GetGuiResources(p,GR_GDIOBJECTS),GetGuiResources(p,GR_USEROBJECTS)};
}
struct Report {
    std::ostream& out; long long freq;
    explicit Report(std::ostream& o):out(o) { LARGE_INTEGER f{}; require(QueryPerformanceFrequency(&f)!=0,"QPF");freq=f.QuadPart;
        out<<"mode,dpi,logical_px,physical_px,operations,wall_ms,cpu_ms,us_per_op,ws_before,ws_after,private_before,private_after,gdi_before,gdi_after,user_before,user_after,png_fixture_bytes,decoded_pixel_bytes,mask_hits,mask_misses,mask_coverage_bytes,mask_composition_bytes\n"<<std::fixed<<std::setprecision(6); }
    template<class Work,class Stats> void run(const char* mode,unsigned dpi,int logical,int px,int n,std::size_t png_bytes,std::size_t pixel_bytes,Work work,Stats stats) {
        auto a=snapshot(); for(int i=0;i<n;++i)work(i); auto b=snapshot(); auto s=stats();
        double ms=1000.0*static_cast<double>(b.qpc-a.qpc)/static_cast<double>(freq);
        out<<mode<<','<<dpi<<','<<logical<<','<<px<<','<<n<<','<<ms<<','<<static_cast<double>(b.cpu-a.cpu)/10000.0<<','<<1000.0*ms/n<<','<<a.ws<<','<<b.ws<<','<<a.private_bytes<<','<<b.private_bytes<<','<<a.gdi<<','<<b.gdi<<','<<a.user<<','<<b.user<<','<<png_bytes<<','<<pixel_bytes<<','<<s.hits<<','<<s.misses<<','<<s.coverage_bytes<<','<<s.composition_bytes<<'\n';
        out.flush();require(static_cast<bool>(out),"CSV write");
    }
};
auto no_stats=[] {return IconWorkspace::Stats{};};
BITMAPINFO info(int px) { BITMAPINFO b{};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);b.bmiHeader.biWidth=px;b.bmiHeader.biHeight=-px;b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;return b; }
void png_draw(DibSurface& target,int px,const Pixels& pixels) {
    auto b=info(px); require(StretchDIBits(target.dc(),0,0,px,px,0,0,px,px,pixels.data(),&b,DIB_RGB_COLORS,SRCCOPY)==px,"StretchDIBits PNG");
}
void glyph_draw(DibSurface& target,int px,std::size_t id,Style style,IconWorkspace* cache=nullptr) {
    draw(target.dc(),px/2,px/2,px,glyphs[id],style.ink,style.paper,cache);
}
Pixels capture(DibSurface& target,int px) { GdiFlush(); return Pixels(target.bits(),target.bits()+static_cast<std::size_t>(px)*px); }
void same_pixels(const Pixels& a,const Pixels& b) {
    require(a.size()==b.size(),"Pixel size mismatch");
    for(std::size_t i=0;i<a.size();++i) require((a[i]&0xffffffu)==(b[i]&0xffffffu),"RGB mismatch between GlyphCanvas and PNG");
}
// Isolate scalar and SSE2 composition on actual GlyphCanvas masks. No allocation,
// mask generation, palette generation, or cache lookup is timed in these rows.
// The indirect calls also prevent dead-store elimination in composition-only tests.
using ComposeFn=void(*)(const std::uint8_t*,std::uint32_t*,std::size_t,const detail::CoverageColors&) noexcept;
void compare_composition(Report& report,DibSurface& target,unsigned dpi,int logical,int px,bool quick) {
    const auto count=static_cast<std::size_t>(px)*px;
    std::array<Bytes,glyphs.size()> masks;
    for(std::size_t j=0;j<glyphs.size();++j){
        glyph_draw(target,px,j,{RGB(255,255,255),RGB(0,0,0)});
        auto image=capture(target,px);auto& mask=masks[j];mask.resize(count);
        for(std::size_t i=0;i<count;++i){
            const auto gray=image[i]&255u;const auto w=(gray*16+127)/255;
            require((image[i]&0xffffffu)==gray*0x010101u&&gray==(255*w+8)/16,"Invalid 4x4 coverage");
            mask[i]=static_cast<BYTE>(w);
        }
    }
    detail::CoveragePalette colors;
    auto rgb=[](COLORREF c){return (std::uint32_t(GetRValue(c))<<16)|(std::uint32_t(GetGValue(c))<<8)|GetBValue(c);};
    Pixels scalar(count),simd(count);
    for(auto style:styles){
        const auto& palette=colors.get(rgb(style.ink),rgb(style.paper));
        for(std::size_t j=0;j<glyphs.size();++j){
            detail::compose_coverage_scalar(masks[j].data(),scalar.data(),count,palette);
            detail::compose_coverage_sse2(masks[j].data(),simd.data(),count,palette);
            require(scalar==simd,"Scalar/SSE2 mismatch");
            glyph_draw(target,px,j,style);same_pixels(scalar,capture(target,px));
        }
    }
    const auto& palette=colors.get(rgb(styles[0].ink),rgb(styles[0].paper));
    const int iterations=quick?48:warm_count;
    // Alternate order across configurations to reduce systematic ordering bias.
    const bool reverse=((dpi/24+logical/4)&1)!=0;
    for(bool draw_pixels:{false,true})for(int pass=0;pass<2;++pass){
        const bool vectorized=(pass!=0)!=reverse;
        ComposeFn volatile fn=vectorized?detail::compose_coverage_sse2:detail::compose_coverage_scalar;
        // Both routes use the very same destination buffer and GDI blit.
        const char* name=draw_pixels?(vectorized?"composition_sse2_draw":"composition_scalar_draw"):(vectorized?"composition_sse2_only":"composition_scalar_only");
        report.run(name,dpi,logical,px,iterations,0,0,[&](int i){
            fn(masks[static_cast<std::size_t>(i)%masks.size()].data(),scalar.data(),count,palette);
            if(draw_pixels)png_draw(target,px,scalar);
        },no_stats);
        const auto j=static_cast<std::size_t>(iterations-1)%masks.size();
        detail::compose_coverage_scalar(masks[j].data(),simd.data(),count,palette);
        require(scalar==simd,"Composition output mismatch after timing");
        if(draw_pixels)same_pixels(simd,capture(target,px));
    }
}
// Generate lossless, opaque PNG fixtures from the actual glyph output, outside timed runs.
// GDIEngine composites ink + paper itself; use 24-bit RGB PNG and decode to 32-bit BGR.
Bytes encode(IWICImagingFactory* factory,int px,const Pixels& pixels) {
    ComPtr<IStream> stream;check(CreateStreamOnHGlobal(nullptr,TRUE,stream.GetAddressOf()),"CreateStreamOnHGlobal");
    ComPtr<IWICBitmapEncoder> encoder;check(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,encoder.GetAddressOf()),"CreateEncoder");
    check(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache),"Encoder Initialize");
    ComPtr<IWICBitmapFrameEncode> frame;ComPtr<IPropertyBag2> props;
    check(encoder->CreateNewFrame(frame.GetAddressOf(),props.GetAddressOf()),"CreateNewFrame");
    check(frame->Initialize(props.Get()),"Frame Initialize");check(frame->SetSize(px,px),"SetSize");
    WICPixelFormatGUID format=GUID_WICPixelFormat24bppBGR;
    check(frame->SetPixelFormat(&format),"SetPixelFormat");require(IsEqualGUID(format,GUID_WICPixelFormat24bppBGR),"Unexpected PNG encoder format");
    Bytes bgr(pixels.size()*3);
    for(std::size_t i=0;i<pixels.size();++i){bgr[3*i]=static_cast<BYTE>(pixels[i]);bgr[3*i+1]=static_cast<BYTE>(pixels[i]>>8);bgr[3*i+2]=static_cast<BYTE>(pixels[i]>>16);}
    check(frame->WritePixels(px,px*3,static_cast<UINT>(bgr.size()),bgr.data()),"WritePixels");check(frame->Commit(),"Frame Commit");check(encoder->Commit(),"Encoder Commit");
    STATSTG stat{};check(stream->Stat(&stat,STATFLAG_NONAME),"Stream Stat");require(stat.cbSize.QuadPart>0&&stat.cbSize.QuadPart<=0xffffffffULL,"Invalid PNG size");
    LARGE_INTEGER start{};check(stream->Seek(start,STREAM_SEEK_SET,nullptr),"Stream Seek");Bytes png(static_cast<std::size_t>(stat.cbSize.QuadPart));ULONG got=0;
    check(stream->Read(png.data(),static_cast<ULONG>(png.size()),&got),"Stream Read");require(got==png.size(),"Short PNG read");return png;
}
// Both input routes share the same conversion and output format.
Pixels decode_frame(IWICImagingFactory* factory,int px,IWICBitmapDecoder* decoder) {
    ComPtr<IWICBitmapFrameDecode> frame;check(decoder->GetFrame(0,frame.GetAddressOf()),"GetFrame");UINT w=0,h=0;check(frame->GetSize(&w,&h),"GetSize");require(w==static_cast<UINT>(px)&&h==w,"PNG dimensions");
    ComPtr<IWICFormatConverter> converter;check(factory->CreateFormatConverter(converter.GetAddressOf()),"CreateFormatConverter");
    check(converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppBGR,WICBitmapDitherTypeNone,nullptr,0.0,WICBitmapPaletteTypeCustom),"Convert PNG");
    Pixels pixels(static_cast<std::size_t>(px)*px);check(converter->CopyPixels(nullptr,px*4,static_cast<UINT>(pixels.size()*4),reinterpret_cast<BYTE*>(pixels.data())),"CopyPixels");return pixels;
}
Pixels decode(IWICImagingFactory* factory,int px,Bytes& png) {
    ComPtr<IWICStream> stream;check(factory->CreateStream(stream.GetAddressOf()),"Create WIC stream");
    check(stream->InitializeFromMemory(png.data(),static_cast<DWORD>(png.size())),"InitializeFromMemory");
    ComPtr<IWICBitmapDecoder> decoder;check(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,decoder.GetAddressOf()),"CreateDecoderFromStream");
    return decode_frame(factory,px,decoder.Get());
}
Pixels decode_file(IWICImagingFactory* factory,int px,const std::filesystem::path& path) {
    // Open the real file on every call; the Windows filesystem cache is not bypassed.
    ComPtr<IWICBitmapDecoder> decoder;check(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,decoder.GetAddressOf()),"CreateDecoderFromFilename");
    return decode_frame(factory,px,decoder.Get());
}
// Use a unique directory next to the CSV, so the caller can choose the volume.
// Only remove a directory we successfully created ourselves.
struct DiskFixtures {
    std::filesystem::path root;
    bool keep;
    DiskFixtures(const std::filesystem::path& csv,bool preserve):keep(preserve) {
        auto parent=std::filesystem::absolute(csv).parent_path();
        LARGE_INTEGER q{};require(QueryPerformanceCounter(&q)!=0,"QPC for fixture directory");
        for(unsigned attempt=0;attempt<100;++attempt){
            auto name=L"glyph-png-fixtures-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(q.QuadPart)+L"-"+std::to_wstring(attempt);
            auto candidate=parent/name;std::error_code ec;
            if(std::filesystem::create_directory(candidate,ec)){root=std::move(candidate);return;}
            if(ec&&ec!=std::errc::file_exists)throw std::filesystem::filesystem_error("Create PNG fixture directory",candidate,ec);
        }
        throw std::runtime_error("Cannot create unique PNG fixture directory");
    }
    DiskFixtures(const DiskFixtures&)=delete;DiskFixtures& operator=(const DiskFixtures&)=delete;
    ~DiskFixtures(){if(!keep&&!root.empty()){std::error_code ec;std::filesystem::remove_all(root,ec);if(ec)std::cerr<<"Warning: PNG fixture cleanup failed: "<<ec.message()<<'\n';}}
    std::filesystem::path write(unsigned dpi,int logical,std::size_t s,std::size_t j,const Bytes& png) const {
        auto name=L"dpi"+std::to_wstring(dpi)+L"-px"+std::to_wstring(logical)+L"-style"+std::to_wstring(s)+L"-glyph"+std::to_wstring(j)+L".png";
        auto path=root/name;
        std::ofstream file(path,std::ios::binary|std::ios::trunc);require(static_cast<bool>(file),"Open PNG fixture for writing");
        file.write(reinterpret_cast<const char*>(png.data()),static_cast<std::streamsize>(png.size()));file.close();require(static_cast<bool>(file),"Write PNG fixture");
        require(std::filesystem::file_size(path)==png.size(),"PNG file size mismatch");return path;
    }
};
using FixtureSet=std::array<std::array<Bytes,glyphs.size()>,styles.size()>;
using BitmapSet=std::array<std::array<Pixels,glyphs.size()>,styles.size()>;
void test_case(Report& r,IWICImagingFactory* factory,unsigned dpi,int logical,bool quick,const DiskFixtures& disk) {
    int px=MulDiv(logical,static_cast<int>(dpi),96);
    IconWorkspace cache;
    bool cacheable=cache.can_cache(px)&&static_cast<std::size_t>(px)*px*glyphs.size()<=cache.cache_budget();
    require(cacheable,"Benchmark requires six masks to fit the cache budget");
    int cold=quick?24:cold_count, warm=quick?48:warm_count;
    DibSurface target;require(target.ensure(nullptr,px),"Target DIB");
    FixtureSet fixtures;std::size_t png_bytes=0;
    for(std::size_t s=0;s<styles.size();++s)for(std::size_t j=0;j<glyphs.size();++j){
        // Sentinel to detect silent no-op drawing; the entire destination must be replaced.
        GdiFlush();std::fill_n(target.bits(),static_cast<std::size_t>(px)*px,0x12345678u);
        glyph_draw(target,px,j,styles[s]);auto original=capture(target,px);
        require(std::any_of(original.begin(),original.end(),[&](auto p){return (p&0xffffffu)!=((GetRValue(styles[s].paper)<<16)|(GetGValue(styles[s].paper)<<8)|GetBValue(styles[s].paper));}),"Empty glyph");
        for(auto p:original)require(p!=0x12345678u,"Glyph left target pixels untouched");
        fixtures[s][j]=encode(factory,px,original);png_bytes+=fixtures[s][j].size();
        auto decoded=decode(factory,px,fixtures[s][j]);same_pixels(original,decoded);png_draw(target,px,decoded);same_pixels(original,capture(target,px));
    }
    const std::size_t bytes_per_set=glyphs.size()*static_cast<std::size_t>(px)*px*4;
    auto index=[](int i){return static_cast<std::size_t>(i)%glyphs.size();};
    // No cache, with actual draw included on both sides. No filesystem IO.
    r.run("glyph_uncached_draw",dpi,logical,px,cold,png_bytes,0,[&](int i){glyph_draw(target,px,index(i),styles[0]);},no_stats);
    r.run("png_decode_draw",dpi,logical,px,cold,png_bytes,0,[&](int i){auto p=decode(factory,px,fixtures[0][index(i)]);png_draw(target,px,p);},no_stats);
    {
        r.run("glyph_first_cache_fill",dpi,logical,px,static_cast<int>(glyphs.size()),png_bytes,0,[&](int i){glyph_draw(target,px,index(i),styles[0],&cache);},[&]{return cache.stats();});
        require(cache.stats().misses==static_cast<std::uint64_t>(glyphs.size())&&cache.stats().hits==0,"Glyph cache fill mismatch");cache.release_scratch();
    }
    BitmapSet bitmaps;
    r.run("png_first_cache_fill",dpi,logical,px,static_cast<int>(glyphs.size()),png_bytes,bytes_per_set,[&](int i){auto j=index(i);bitmaps[0][j]=decode(factory,px,fixtures[0][j]);png_draw(target,px,bitmaps[0][j]);},no_stats);
    // Check actual cached output too, before timing. Stats are reported as deltas.
    for(std::size_t j=0;j<glyphs.size();++j){glyph_draw(target,px,j,styles[0],&cache);same_pixels(bitmaps[0][j],capture(target,px));}
    auto prior=cache.stats();auto delta=[&]{auto v=cache.stats();return IconWorkspace::Stats{v.hits-prior.hits,v.misses-prior.misses,v.coverage_bytes,v.composition_bytes};};
    r.run("glyph_cache_warm_draw",dpi,logical,px,warm,png_bytes,0,[&](int i){glyph_draw(target,px,index(i),styles[0],&cache);},delta);
    require(delta().hits==static_cast<std::uint64_t>(warm)&&delta().misses==0,"Unexpected warm cache miss");
    require(cache.coverage_bytes()==static_cast<std::size_t>(px)*px*glyphs.size(),"Unexpected mask memory");
    r.run("png_cache_warm_draw",dpi,logical,px,warm,png_bytes,bytes_per_set,[&](int i){png_draw(target,px,bitmaps[0][index(i)]);},no_stats);
    // Color/theme transitions: same size, actual mask reused; PNG alternatives already encoded,
    // but must be decoded once per variant. This is not a benchmark of dynamic PNG tinting.
    for(std::size_t s=1;s<styles.size();++s){
        prior=cache.stats();
        r.run(s==1?"glyph_accent_switch":"glyph_dark_switch",dpi,logical,px,static_cast<int>(glyphs.size()),png_bytes,0,[&](int i){glyph_draw(target,px,index(i),styles[s],&cache);},delta);
        r.run(s==1?"png_accent_decode":"png_dark_decode",dpi,logical,px,static_cast<int>(glyphs.size()),png_bytes,bytes_per_set*(s+1),[&](int i){auto j=index(i);bitmaps[s][j]=decode(factory,px,fixtures[s][j]);png_draw(target,px,bitmaps[s][j]);},no_stats);
        for(std::size_t j=0;j<glyphs.size();++j){glyph_draw(target,px,j,styles[s],&cache);same_pixels(bitmaps[s][j],capture(target,px));}
    }
    r.run("glyph_cache_clear",dpi,logical,px,1,png_bytes,0,[&](int){cache.clear();},[&]{return cache.stats();});
    require(cache.coverage_bytes()==0&&cache.composition_bytes()==0,"Cache clear did not release payload");
    r.run("png_cache_clear",dpi,logical,px,1,png_bytes,0,[&](int){for(auto& s:bitmaps)for(auto& p:s)Pixels{}.swap(p);},no_stats);
    // The existing RAM comparison finishes before preparing the disk fixtures.
    // Writing and validation are intentionally outside the timed regions.
    std::array<std::array<std::filesystem::path,glyphs.size()>,styles.size()> paths;
    for(std::size_t s=0;s<styles.size();++s)for(std::size_t j=0;j<glyphs.size();++j){
        paths[s][j]=disk.write(dpi,logical,s,j,fixtures[s][j]);
        auto expected=decode(factory,px,fixtures[s][j]);
        auto actual=decode_file(factory,px,paths[s][j]);same_pixels(expected,actual);
        png_draw(target,px,actual);same_pixels(expected,capture(target,px));
    }
    // No application bitmap cache: include file open, read, decode, draw and close.
    // These are warm/repeated filesystem accesses, NOT guaranteed physical disk reads.
    r.run("png_disk_decode_draw",dpi,logical,px,cold,png_bytes,0,[&](int i){auto p=decode_file(factory,px,paths[0][index(i)]);png_draw(target,px,p);},no_stats);
    r.run("png_disk_first_cache_fill",dpi,logical,px,static_cast<int>(glyphs.size()),png_bytes,bytes_per_set,[&](int i){auto j=index(i);bitmaps[0][j]=decode_file(factory,px,paths[0][j]);png_draw(target,px,bitmaps[0][j]);},no_stats);
    // Once decoded, file-origin and memory-origin bitmaps have the same draw path.
    r.run("png_disk_cache_warm_draw",dpi,logical,px,warm,png_bytes,bytes_per_set,[&](int i){png_draw(target,px,bitmaps[0][index(i)]);},no_stats);
    for(std::size_t s=1;s<styles.size();++s){
        r.run(s==1?"png_disk_accent_decode":"png_disk_dark_decode",dpi,logical,px,static_cast<int>(glyphs.size()),png_bytes,bytes_per_set*(s+1),[&](int i){auto j=index(i);bitmaps[s][j]=decode_file(factory,px,paths[s][j]);png_draw(target,px,bitmaps[s][j]);},no_stats);
    }
    r.run("png_disk_cache_clear",dpi,logical,px,1,png_bytes,0,[&](int){for(auto& s:bitmaps)for(auto& p:s)Pixels{}.swap(p);},no_stats);
    compare_composition(r,target,dpi,logical,px,quick);

}
}
int wmain(int argc,wchar_t** argv) {
    try {
        bool quick=false,keep_png=false;
        for(int i=2;i<argc;++i){std::wstring arg(argv[i]);if(arg==L"--quick"&&!quick)quick=true;else if(arg==L"--keep-png"&&!keep_png)keep_png=true;else {std::cerr<<"Usage: gdi_engine_glyph_vs_png.exe output.csv [--quick] [--keep-png]\n";return 2;}}
        if(argc<2){std::cerr<<"Usage: gdi_engine_glyph_vs_png.exe output.csv [--quick] [--keep-png]\n";return 2;}
        const std::filesystem::path csv(argv[1]);DiskFixtures disk(csv,keep_png);
        if(keep_png)std::wcout<<L"PNG fixtures: "<<disk.root.wstring()<<L'\n';
        std::ofstream out{csv};require(static_cast<bool>(out),"Open CSV");Report report(out);
        for(auto glyph:glyphs)require(basic_glyph_available(glyph),"Benchmark requires full basic glyph catalogue");
        // Startup measurements are initialization inside one process, not cold process launch.
        // Factory init is deliberately separate from PNG decoding measurements.
        report.run("glyph_dib_init",96,16,16,1,0,0,[](int){DibSurface d;require(d.ensure(nullptr,16),"Initial DIB");},no_stats);
        std::unique_ptr<ComScope> com;
        report.run("com_init",0,0,0,1,0,0,[&](int){com=std::make_unique<ComScope>();},no_stats);
        ComPtr<IWICImagingFactory> factory;
        report.run("wic_factory_init",0,0,0,1,0,0,[&](int){check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(factory.GetAddressOf())),"WIC factory");},no_stats);
        for(unsigned dpi:{96u,120u,144u,192u,288u})for(int logical:{12,16,20,24,32,40,48}){
            if(quick&&(dpi!=96u||(logical!=16&&logical!=48)))continue;
            test_case(report,factory.Get(),dpi,logical,quick,disk);
        }
        report.run("idle_harness",0,0,0,1,0,0,[&](int){Sleep(quick?100:60000);},no_stats);
        std::cout<<"GlyphCanvas vs PNG (RAM and files): pixel equivalence and cache checks passed. CSV written.\n";return 0;
    } catch(const std::exception& e){std::cerr<<"Benchmark failed: "<<e.what()<<'\n';return 1;}
}
