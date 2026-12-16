// Development-only benchmark for GDIEngine v0.8.31 cached glyph transfer.
#include "GDIEngine.hpp"
#include "detail/GDICoverageComposition.hpp"
#include <psapi.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace gdi_engine;
namespace {
using Pixel=std::uint32_t;
using Mask=std::vector<std::uint8_t>;
constexpr std::array<Glyph,6> glyphs{Glyph::System,Glyph::Memory,Glyph::Search,Glyph::Usb,Glyph::Bluetooth,Glyph::HistoryChart};
constexpr std::array<unsigned,5> dpis{96,120,144,192,288};
constexpr std::array<int,7> logical_sizes{12,16,20,24,32,40,48};
constexpr std::array<Pixel,3> inks{0x282828u,0x0064b4u,0xe6e6e6u};
constexpr std::array<Pixel,3> papers{0xffffffu,0xffffffu,0x202020u};
constexpr Pixel sentinel=0x123456u;
void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
void flush(){require(GdiFlush()!=FALSE,"GdiFlush");}
std::uint64_t ticks(FILETIME f){return (static_cast<std::uint64_t>(f.dwHighDateTime)<<32)|f.dwLowDateTime;}
struct Resources{SIZE_T working,private_bytes;DWORD gdi,user;};
Resources resources(){
    auto p=GetCurrentProcess();PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);
    require(GetProcessMemoryInfo(p,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof(m))!=FALSE,"GetProcessMemoryInfo");
    return {m.WorkingSetSize,m.PrivateUsage,GetGuiResources(p,GR_GDIOBJECTS),GetGuiResources(p,GR_USEROBJECTS)};
}
struct Stamp{long long qpc;std::uint64_t cpu;ULONG64 cycles;};
Stamp stamp(){
    LARGE_INTEGER q{};FILETIME c{},e{},k{},u{};ULONG64 cycles{};
    require(QueryPerformanceCounter(&q)!=FALSE,"QueryPerformanceCounter");
    require(GetProcessTimes(GetCurrentProcess(),&c,&e,&k,&u)!=FALSE,"GetProcessTimes");
    require(QueryThreadCycleTime(GetCurrentThread(),&cycles)!=FALSE,"QueryThreadCycleTime");
    return {q.QuadPart,ticks(k)+ticks(u),cycles};
}
BITMAPINFO bitmap_info(int px){BITMAPINFO b{};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);b.bmiHeader.biWidth=px;b.bmiHeader.biHeight=-px;b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;return b;}
enum class Route{Stretch,Set,Bit};
constexpr std::array<Route,3> routes{Route::Stretch,Route::Set,Route::Bit};
const char* name(Route r){switch(r){case Route::Stretch:return "StretchDIBits";case Route::Set:return "SetDIBitsToDevice";case Route::Bit:return "BitBlt_DIBSection";}return "invalid";}
// Allocate exactly one source buffer per route. BitBlt replaces the RAM buffer,
// not an additional copy. Synchronize before every write to its reused DIB.
class Source{
    Route route_;int px_;BITMAPINFO info_;std::vector<Pixel> ram_;DibSurface dib_;
public:
    Source(Route route,int px,HDC target):route_(route),px_(px),info_(bitmap_info(px)){
        if(route_==Route::Bit)require(dib_.ensure(target,px_),"source DIBSection");
        else ram_.resize(static_cast<std::size_t>(px_)*px_);
    }
    Pixel* writable(){if(route_==Route::Bit){flush();return dib_.bits();}return ram_.data();}
    void send(HDC target,int x,int y,bool clipped=false){
        switch(route_){
        case Route::Stretch:
            {const int result=StretchDIBits(target,x,y,px_,px_,0,0,px_,px_,ram_.data(),&info_,DIB_RGB_COLORS,SRCCOPY);require(clipped?result!=static_cast<int>(GDI_ERROR):result==px_,"StretchDIBits");break;}
        case Route::Set:
            {const int result=SetDIBitsToDevice(target,x,y,px_,px_,0,0,0,static_cast<UINT>(px_),ram_.data(),&info_,DIB_RGB_COLORS);require(clipped?result!=static_cast<int>(GDI_ERROR):result==px_,"SetDIBitsToDevice");break;}
        case Route::Bit:
            require(BitBlt(target,x,y,px_,px_,dib_.dc(),0,0,SRCCOPY)!=FALSE,"BitBlt");break;
        }
    }
};
struct Fixtures{
    int px;std::size_t count;std::array<Mask,glyphs.size()> masks;
    std::array<detail::CoverageColors,inks.size()> palettes;
    explicit Fixtures(int side):px(side),count(static_cast<std::size_t>(side)*side){
        DibSurface raster;require(raster.ensure(nullptr,px),"fixture DIB");
        IconWorkspace workspace;
        for(std::size_t j=0;j<glyphs.size();++j){
            draw(raster.dc(),px/2,px/2,px,glyphs[j],RGB(255,255,255),RGB(0,0,0),&workspace);
            flush();masks[j].resize(count);
            bool any=false;
            for(std::size_t i=0;i<count;++i){
                Pixel p=raster.bits()[i]&0xffffffu;auto gray=p&255u;auto coverage=(gray*16+127)/255;
                require(p==gray*0x010101u&&gray==(255*coverage+8)/16,"invalid coverage");
                masks[j][i]=static_cast<std::uint8_t>(coverage);any=any||coverage!=0;
            }
            require(any,"empty glyph fixture");
        }
        detail::CoveragePalette palette;
        for(std::size_t s=0;s<inks.size();++s)palettes[s]=palette.get(inks[s],papers[s]);
    }
    void compose(Pixel* out,std::size_t j,std::size_t s)const{
        detail::compose_coverage_sse2(masks[j].data(),out,count,palettes[s]);
    }
    Pixel expected(std::size_t j,std::size_t s,std::size_t i)const{return palettes[s][masks[j][i]];}
};
constexpr int offset=3;
void reset_target(DibSurface& target,int side){flush();std::fill_n(target.bits(),static_cast<std::size_t>(side)*side,sentinel);}
void verify(DibSurface& target,const Fixtures& f,std::size_t j,std::size_t s,bool clip,bool check_border){
    flush();const int side=f.px+offset*2;
    for(int y=0;y<side;++y)for(int x=0;x<side;++x){
        const int sx=x-offset,sy=y-offset;
        const bool inside=sx>=0&&sy>=0&&sx<f.px&&sy<f.px;
        const bool visible=inside&&(!clip||(sx>=1&&sy>=2&&sx<f.px-2&&sy<f.px-1));
        if(!visible&&!check_border)continue;
        const auto expected=visible?f.expected(j,s,static_cast<std::size_t>(sy)*f.px+sx):sentinel;
        require((target.bits()[static_cast<std::size_t>(y)*side+x]&0xffffffu)==expected,"RGB/clip/border mismatch");
    }
}
void validate(Source& source,DibSurface& target,const Fixtures& f){
    // All six real masks, three palettes, nonzero destination origin and clipping.
    for(std::size_t s=0;s<inks.size();++s)for(std::size_t j=0;j<glyphs.size();++j){
        f.compose(source.writable(),j,s);
        reset_target(target,f.px+offset*2);source.send(target.dc(),offset,offset);verify(target,f,j,s,false,true);
        reset_target(target,f.px+offset*2);
        {DcState saved(target.dc());require(static_cast<bool>(saved),"SaveDC");
         require(IntersectClipRect(target.dc(),offset+1,offset+2,offset+f.px-2,offset+f.px-1)!=ERROR,"clip");
         // Clipped transfers can report fewer lines on some devices; the pixel check is authoritative.
         source.send(target.dc(),offset,offset,true);flush();}
        verify(target,f,j,s,true,true);
    }
}
// Each timed phase uses its own source; no other competing source stays live.
// Dynamic: identical rotating glyphs and colors. Static: one immutable prepared glyph.
void run(std::ostream& out,long long freq,DibSurface& target,const Fixtures& f,unsigned dpi,int logical,
         Route route,bool dynamic,int round,int order,int n){
    flush();const auto before=resources();auto setup_start=stamp();
    double wall{},cpu{},setup_ms{};ULONG64 cycles{};Resources active{},after{};
    {
        Source source(route,f.px,target.dc());auto setup_end=stamp();
        setup_ms=1000.0*static_cast<double>(setup_end.qpc-setup_start.qpc)/freq;
        validate(source,target,f);
        auto draw_one=[&](int i){
            if(dynamic){const auto index=static_cast<std::size_t>(i);f.compose(source.writable(),index%glyphs.size(),(index/glyphs.size())%inks.size());}
            source.send(target.dc(),offset,offset);
        };
        if(!dynamic)f.compose(source.writable(),0,0);
        for(int i=0;i<256;++i)draw_one(i);
        flush();reset_target(target,f.px+offset*2);active=resources();
        const auto start=stamp();
        for(int i=0;i<n;++i)draw_one(i);
        flush();const auto end=stamp();
        wall=1000.0*static_cast<double>(end.qpc-start.qpc)/freq;
        cpu=static_cast<double>(end.cpu-start.cpu)/10000.0;cycles=end.cycles-start.cycles;
        const auto last=static_cast<std::size_t>(n-1);
        verify(target,f,dynamic?last%glyphs.size():0,dynamic?(last/glyphs.size())%inks.size():0,false,true);
        after=resources();require(after.gdi==active.gdi&&after.user==active.user,"GDI/USER growth during transfer");
    }
    flush();const auto released=resources();
    require(released.gdi==before.gdi&&released.user==before.user,"GDI/USER resource leak");
    out<<(dynamic?"dynamic_sse2":"static_transfer")<<','<<name(route)<<','<<dpi<<','<<logical<<','<<f.px<<','<<round<<','<<order<<','<<n<<','<<wall<<','<<cpu<<','<<wall*1000.0/n<<','<<cycles<<','<<static_cast<double>(cycles)/n<<','<<setup_ms<<','<<f.count*4<<','<<before.working<<','<<active.working<<','<<after.working<<','<<released.working<<','<<before.private_bytes<<','<<active.private_bytes<<','<<after.private_bytes<<','<<released.private_bytes<<','<<before.gdi<<','<<active.gdi<<','<<after.gdi<<','<<released.gdi<<','<<before.user<<','<<active.user<<','<<after.user<<','<<released.user<<','<<GdiGetBatchLimit()<<",1\n";
    out.flush();require(static_cast<bool>(out),"CSV write");
}
}
int wmain(int argc,wchar_t** argv){
    try{
        if(argc<2||argc>3||(argc==3&&std::wstring(argv[2])!=L"--quick")){
            std::cerr<<"Usage: gdi_engine_transfer.exe output.csv [--quick]\n";return 2;}
        const bool quick=argc==3;const int n=quick?1000:100000;const int rounds=quick?1:3;
        // Default OS batching retained, recorded in console; no forced per-draw flush except
        // the necessary synchronization of the CPU-writable BitBlt DIB source.
        std::cout<<"GDIEngine v0.8.31 transfer benchmark | batch limit="<<GdiGetBatchLimit()<<"\n";
        for(auto glyph:glyphs)require(basic_glyph_available(glyph),"full basic glyph catalogue required");
        std::ofstream out{std::filesystem::path(argv[1])};require(static_cast<bool>(out),"open CSV");
        out<<"scenario,route,dpi,logical_px,physical_px,round,order,operations,wall_ms,cpu_ms,us_per_op,thread_cycles,cycles_per_op,setup_ms,source_pixel_bytes,ws_before,ws_active,ws_after,ws_released,private_before,private_active,private_after,private_released,gdi_before,gdi_active,gdi_after,gdi_released,user_before,user_active,user_after,user_released,gdi_batch_limit,rgb_pass\n"<<std::fixed<<std::setprecision(6);
        LARGE_INTEGER freq{};require(QueryPerformanceFrequency(&freq)!=FALSE,"QPF");
        constexpr int permutations[6][3]={{0,1,2},{1,2,0},{2,0,1},{0,2,1},{2,1,0},{1,0,2}};
        int case_id=0;const auto initial=resources();
        for(auto dpi:dpis)for(auto logical:logical_sizes){
            const int px=MulDiv(logical,static_cast<int>(dpi),96);
            {Fixtures f(px);DibSurface target;require(target.ensure(nullptr,px+offset*2),"target DIB");
             for(int round=0;round<rounds;++round)for(int phase=0;phase<2;++phase){
                const bool dynamic=((phase+round+case_id)&1)==0;
                const auto& permutation=permutations[(case_id%2)*3+(case_id+round+(dynamic?0:1))%3];
                for(int order=0;order<3;++order){
                    const auto route=routes[permutation[order]];
                    try{run(out,freq.QuadPart,target,f,dpi,logical,route,dynamic,round+1,order+1,n);}
                    catch(const std::exception& e){throw std::runtime_error(std::string(name(route))+" DPI="+std::to_string(dpi)+" logical="+std::to_string(logical)+" round="+std::to_string(round+1)+" "+(dynamic?"dynamic":"static")+": "+e.what());}
                }
             }}
            ++case_id;std::cout<<"Passed "<<case_id<<"/35: "<<dpi<<" DPI, "<<logical<<" logical px\n";
        }
        flush();const auto final=resources();require(final.gdi==initial.gdi&&final.user==initial.user,"final resource leak");
        std::cout<<"All RGB, clipping and resource checks passed. CSV complete.\n";return 0;
    }catch(const std::exception& e){std::cerr<<"Transfer benchmark failed: "<<e.what()<<'\n';return 1;}
}
