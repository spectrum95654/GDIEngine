#include "detail/GDIChartCoverage.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <array>
using namespace gdi_engine::detail::chart_coverage;
static bool inside(const Point* p,std::size_t n,double x,double y){bool yes=false;for(std::size_t i=0,j=n-1;i<n;j=i++){auto a=p[j],b=p[i];if((a.y>y)!=(b.y>y)&&x<a.x+(y-a.y)*(b.x-a.x)/(b.y-a.y))yes=!yes;}return yes;}
static unsigned reference_mask(const Point* p,std::size_t n,int x,int y){unsigned count=0;for(int j=0;j<4;++j)for(int i=0;i<4;++i)count+=inside(p,n,x+(i+.5)/4.,y+(j+.5)/4.);return count;}
static std::uint32_t reference_ring(double x,double y,double outer,double inner,const Sector* s,std::size_t n,std::uint32_t bg){unsigned r=0,g=0,b=0;for(int j=0;j<4;++j)for(int i=0;i<4;++i){double xx=x+(i-1.5)/4.,yy=y+(j-1.5)/4.;auto c=bg;if(xx*xx+yy*yy<=outer*outer&&xx*xx+yy*yy>=inner*inner){double a=angle(xx,yy);for(std::size_t k=0;k<n;++k)if(a<s[k].end){c=s[k].color;break;}}r+=(c>>16)&255;g+=(c>>8)&255;b+=c&255;}return ((r+8)/16<<16)|((g+8)/16<<8)|((b+8)/16);}
int main(){
 const Point p[]={{1.125,2.25},{23.625,3.875},{18.5,17.25},{8.25,8.125},{2.75,16.875}};std::vector<double> crossings;std::array<std::uint8_t,41> mask{};
 for(int y=-3;y<22;++y){polygon_row(p,5,-5,y,41,mask.data(),crossings);for(int x=0;x<41;++x)assert(mask[x]==reference_mask(p,5,x-5,y));}
 const Point rect[]={{2,2},{7,2},{7,5},{2,5}};polygon_row(rect,4,0,3,41,mask.data(),crossings);for(int x=0;x<41;++x)assert(mask[x]==(x>=2&&x<7?16:0));
 for(unsigned k=0;k<1000;++k){std::array<std::uint32_t,43> a{},b{};for(unsigned i=0;i<41;++i){mask[i]=(i+k)%17;a[i+1]=b[i+1]=(i*523777u+k*31337u)&0xffffffu;}auto ink=(k*1234567u)&0xffffffu;for(unsigned i=0;i<41;++i)b[i+1]=blend_scalar(b[i+1],ink,mask[i]);blend_row(mask.data(),a.data()+1,41,ink);assert(a==b);}
 const Sector sectors[]={{.37,0x123456},{2.7,0xabcdef},{5.2,0x0033ff},{2*pi,0x00cc33}};std::uint32_t bg=0xf5f5f5;
 for(double inner:{0.,17.25,29.})for(int y=-35;y<=35;++y)for(int x=-35;x<=35;++x){double xx=x+.13,yy=y+.47;assert(ring_pixel(xx,yy,31.7,inner,sectors,4,bg)==reference_ring(xx,yy,31.7,inner,sectors,4,bg));Sector single{2*pi,0x123456};assert(blend_scalar(bg,single.color,radial_mask(xx,yy,31.7,inner))==reference_ring(xx,yy,31.7,inner,&single,1,bg));}
 constexpr int W=320,H=180;Point wave[66]{};for(int i=0;i<64;++i)wave[i]={i*(W-1.)/63,75+35*std::sin(i*.3)};wave[64]={W-1.,H};wave[65]={0,H};std::vector<std::uint8_t> row(W);std::vector<std::uint32_t> result(W*H),reference(W*H);std::size_t fractional=0,alias_diff=0;
 auto timed=[](auto f){auto begin=std::chrono::steady_clock::now();f();return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();};
 auto fast=timed([&]{for(int y=0;y<H;++y){polygon_row(wave,66,0,y,W,row.data(),crossings);for(int x=0;x<W;++x)result[y*W+x]=row[x];}});
 auto slow=timed([&]{for(int y=0;y<H;++y)for(int x=0;x<W;++x)reference[y*W+x]=reference_mask(wave,66,x,y);});assert(result==reference);for(int y=0;y<H;++y)for(int x=0;x<W;++x){auto v=result[y*W+x];fractional+=v>0&&v<16;alias_diff+=v!=(inside(wave,66,x+.5,y+.5)?16u:0u);}
 std::printf("polygon %dx%d: scanline=%.3f ms brute4x4=%.3f ms fractional=%zu alias_diff=%zu mismatch=0\n",W,H,fast,slow,fractional,alias_diff);
 auto ringfast=timed([&]{for(int y=0;y<H;++y)for(int x=0;x<W;++x)result[y*W+x]=ring_pixel(x-W/2.+.5,y-H/2.+.5,82.3,48.7,sectors,4,bg);});auto ringslow=timed([&]{for(int y=0;y<H;++y)for(int x=0;x<W;++x)reference[y*W+x]=reference_ring(x-W/2.+.5,y-H/2.+.5,82.3,48.7,sectors,4,bg);});assert(result==reference);std::printf("ring %dx%d: analytic=%.3f ms brute4x4=%.3f ms mismatch=0\n",W,H,ringfast,ringslow);
 // A/B variable-background blending, identical inputs in both paths.
 std::vector<std::uint8_t> alpha(W*H);for(std::size_t i=0;i<alpha.size();++i){alpha[i]=std::uint8_t(i%17);result[i]=reference[i]=std::uint32_t(i*123457u)&0xffffffu;}
 auto scalar_ms=timed([&]{for(int rep=0;rep<100;++rep)for(std::size_t i=0;i<alpha.size();++i)reference[i]=blend_scalar(reference[i],0x1280ef,alpha[i]);});
 auto simd_ms=timed([&]{for(int rep=0;rep<100;++rep)blend_row(alpha.data(),result.data(),result.size(),0x1280ef);});assert(result==reference);std::printf("blend %zu pixels x100: selected=%.3f ms reference=%.3f ms mismatch=0\n",alpha.size(),simd_ms,scalar_ms);

}
