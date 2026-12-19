#include "detail/GDIIconCache.hpp"
#include "detail/GDICoverageComposition.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <vector>
using namespace gdi_engine::detail;
int main(){
 CoveragePalette colors;
 std::array<std::uint8_t, 34> mask{};
 for(std::size_t i=0;i<mask.size();++i)mask[i]=static_cast<std::uint8_t>(i%17);
 std::array<std::uint32_t,36> scalar{},simd{};
 // Exhaustive pairs for each channel, both signs and all 17 coverage levels.
 for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){
  const auto& palette=colors.get((a<<16)|(b<<8)|(255u-a),(b<<16)|(a<<8)|(255u-b));
  compose_coverage_scalar(mask.data(),scalar.data(),34,palette);
  compose_coverage_sse2(mask.data(),simd.data(),34,palette);
  assert(scalar==simd);
 }
 // Unaligned SIMD addresses, zero length, odd tails, maximum physical icon size.
 for(std::size_t n:{0u,1u,7u,8u,9u,15u,16u,17u,31u,32u,33u,127u,128u,129u,144u,225u,1024u,2304u,20736u,65536u}){
  std::vector<std::uint8_t> input(n+1);for(std::size_t i=0;i<n;++i)input[i+1]=static_cast<std::uint8_t>((i*13+i/7)%17);
  std::vector<std::uint32_t> expected(n+2,0xdeadbeefu),actual=expected,selected=expected;
  const auto& palette=colors.get(0x1234fe,0xfedc01);
  compose_coverage_scalar(input.data()+1,expected.data()+1,n,palette);
  compose_coverage_sse2(input.data()+1,actual.data()+1,n,palette);
  compose_coverage(input.data()+1,selected.data()+1,n,palette);
  assert(expected==actual&&expected==selected);
  assert(actual.front()==0xdeadbeefu&&actual.back()==0xdeadbeefu);
 }
 // Reused DIB with larger stride: odd sizes, SIMD tails, padding untouched.
 for(std::size_t width:{1u,7u,12u,15u,16u,33u,40u,144u,256u})for(std::size_t padding:{0u,1u,7u,23u}){
  const auto height=width,stride=width+padding;
  std::vector<std::uint8_t> input(width*height);
  for(std::size_t i=0;i<input.size();++i)input[i]=static_cast<std::uint8_t>((i*13+i/7)%17);
  const auto& palette=colors.get(0x89ab23,0x1234fe);
  std::vector<std::uint32_t> expected(input.size()),actual(stride*height+2,0xdeadbeefu);
  compose_coverage_scalar(input.data(),expected.data(),input.size(),palette);
  compose_coverage_rows(input.data(),actual.data()+1,width,height,stride,palette);
  for(std::size_t y=0;y<height;++y){
   for(std::size_t x=0;x<width;++x)assert(actual[1+y*stride+x]==expected[y*width+x]);
   for(std::size_t x=width;x<stride;++x)assert(actual[1+y*stride+x]==0xdeadbeefu);
  }
  assert(actual.front()==0xdeadbeefu&&actual.back()==0xdeadbeefu);
 }

 // Three-color icon details, all legal coverage pairs and tails.
 std::vector<std::uint8_t> ink_mask,white_mask;for(unsigned a=0;a<=16;++a)for(unsigned b=0;b<=16-a;++b){ink_mask.push_back(a);white_mask.push_back(b);}
 std::vector<std::uint32_t> actual(ink_mask.size());const std::uint32_t ink=0x1388fe,paper=0xf8dba7;
 compose_coverage_white_sse2(ink_mask.data(),white_mask.data(),actual.data(),actual.size(),ink,paper);
 for(std::size_t i=0;i<actual.size();++i){std::uint32_t expected=0;for(unsigned sh=0;sh<24;sh+=8)expected|=((((ink>>sh)&255)*ink_mask[i]+255u*white_mask[i]+((paper>>sh)&255)*(16-ink_mask[i]-white_mask[i])+8)/16)<<sh;assert(actual[i]==expected);}
}
