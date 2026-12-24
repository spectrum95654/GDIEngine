#include "GDILayerModel.hpp"
#include "GDIStrokeModel.hpp"
#include <cassert>
#include <random>
#include <vector>
using namespace gdi_engine;
int main(){std::mt19937 gen(2026);
 for(unsigned opacity=0;opacity<256;++opacity)for(std::size_t n=1;n<37;++n){std::vector<std::uint32_t> src(n),dst(n),expected(n);for(std::size_t i=0;i<n;++i){src[i]=gen();dst[i]=gen()&0xffffff;expected[i]=blend_layer_pixel(dst[i],src[i],opacity);}detail::blend_pixels_sse2(dst.data(),src.data(),n,opacity);assert(dst==expected);}
 for(std::size_t n=1;n<37;++n){std::vector<std::uint32_t> src(n),dst(n),expected(n);for(std::size_t i=0;i<n;++i){auto a=gen()%256;src[i]=stroke_model::premultiply(a,gen()%256,gen()%256,gen()%256);dst[i]=gen()&0xffffff;for(unsigned sh=0;sh<24;sh+=8)expected[i]|=(((src[i]>>sh)&255)+(((dst[i]>>sh)&255)*(255-a)+127)/255)<<sh;}detail::blend_pixels_sse2(dst.data(),src.data(),n,255,true);assert(dst==expected);}
 for(int a=1;a<40;++a)for(int b=1;b<40;++b){std::vector<std::uint32_t> src(a),dst(b+2,0xdeadbeef);for(auto& p:src)p=gen();detail::resize_pixel_row(dst.data()+1,b,src.data(),a);for(int x=0;x<b;++x)assert(dst[x+1]==src[x*a/b]);assert(dst.front()==0xdeadbeef&&dst.back()==0xdeadbeef);}
}
