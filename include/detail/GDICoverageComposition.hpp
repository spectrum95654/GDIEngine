#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#if defined(_M_X64) || (defined(__x86_64__) && defined(__SSE2__))
#include <emmintrin.h>
#endif
namespace gdi_engine::detail {
// All inputs are 0..16 (4x4 coverage). Output is 0x00RRGGBB (top-down BI_RGB).
// No allocations, no runtime CPU dispatch on Windows x64 (SSE2 is baseline).
using CoverageColors=std::array<std::uint32_t,17>;
inline void compose_coverage_scalar(const std::uint8_t* mask,std::uint32_t* pixels,std::size_t count,const CoverageColors& palette) noexcept {
 for(std::size_t i=0;i<count;++i)pixels[i]=palette[mask[i]];
}
inline void compose_coverage_sse2(const std::uint8_t* mask,std::uint32_t* pixels,std::size_t count,const CoverageColors& palette) noexcept {
#if defined(_M_X64) || (defined(__x86_64__) && defined(__SSE2__))
 // (ink*w + paper*(16-w) + 8) / 16 == (paper*16 + 8 + (ink-paper)*w) >> 4.
 // Intermediate signed products fit 16 bits; the final numerator is 8..4088.
 // Each group reads exactly eight mask bytes and writes eight BGRX pixels.
 const auto ink=palette[16],paper=palette[0];const auto zero=_mm_setzero_si128();
 const auto delta=[&](unsigned shift){return _mm_set1_epi16(static_cast<short>(static_cast<int>((ink>>shift)&255u)-static_cast<int>((paper>>shift)&255u)));};
 const auto base=[&](unsigned shift){return _mm_set1_epi16(static_cast<short>(((paper>>shift)&255u)*16+8));};
 const auto db=delta(0),dg=delta(8),dr=delta(16),bb=base(0),bg=base(8),br=base(16);
 std::size_t i=0;
 for(;count-i>=8;i+=8){
  const auto w=_mm_unpacklo_epi8(_mm_loadl_epi64(reinterpret_cast<const __m128i*>(mask+i)),zero);
  const auto b=_mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(w,db),bb),4);
  const auto g=_mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(w,dg),bg),4);
  const auto r=_mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(w,dr),br),4);
  const auto b_g=_mm_unpacklo_epi8(_mm_packus_epi16(b,zero),_mm_packus_epi16(g,zero));
  const auto r_z=_mm_unpacklo_epi8(_mm_packus_epi16(r,zero),zero);
  _mm_storeu_si128(reinterpret_cast<__m128i*>(pixels+i),_mm_unpacklo_epi16(b_g,r_z));
  _mm_storeu_si128(reinterpret_cast<__m128i*>(pixels+i+4),_mm_unpackhi_epi16(b_g,r_z));
 }
 for(;i<count;++i)pixels[i]=palette[mask[i]];
#else
 compose_coverage_scalar(mask,pixels,count,palette);
#endif
}
static inline void compose_coverage(const std::uint8_t* mask,std::uint32_t* pixels,std::size_t count,const CoverageColors& palette) noexcept {
 // Tiny masks avoid the setup; all common 12px+ glyphs use the x64 vector path.
 // Keep the scalar reference available for controlled builds and regression tests.
#if defined(GDI_ENGINE_SCALAR_COMPOSITION)
 compose_coverage_scalar(mask,pixels,count,palette);
#else
 if(count<128)compose_coverage_scalar(mask,pixels,count,palette);
 else compose_coverage_sse2(mask,pixels,count,palette);
#endif
}
// Source mask is tightly packed; the reusable destination DIB can be wider.
// Keep the original contiguous path for equal widths (the common case).
static inline void compose_coverage_rows(const std::uint8_t* mask,std::uint32_t* pixels,std::size_t width,std::size_t height,std::size_t stride,const CoverageColors& palette) noexcept {
 if(!width||!height||stride<width)return;
 if(stride==width){compose_coverage(mask,pixels,width*height,palette);return;}
 for(std::size_t y=0;y<height;++y){
#if defined(GDI_ENGINE_SCALAR_COMPOSITION)
  compose_coverage_scalar(mask+y*width,pixels+y*stride,width,palette);
#else
  if(width*height<128)compose_coverage_scalar(mask+y*width,pixels+y*stride,width,palette);
  else compose_coverage_sse2(mask+y*width,pixels+y*stride,width,palette);
#endif
 }
}

}
