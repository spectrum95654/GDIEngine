#include "detail/GDIIconCache.hpp"
#include <cassert>
#include <type_traits>
using Cache=gdi_engine::detail::IconCache<int>;
using namespace gdi_engine::detail;
static_assert(uniform_icon_scale==20);
static_assert(uniform_icon_stroke(IconFamily::Basic)&&uniform_icon_stroke(IconFamily::Module));
static_assert(!uniform_icon_stroke(IconFamily::Osd)&&!uniform_icon_stroke(IconFamily::Emblem));
int main(){
 static_assert(!std::is_copy_constructible_v<Cache>);
 Cache c;assert(c.bytes()==0&&c.budget()==128*1024);
 assert(!c.can_cache(0)&&!c.can_cache(-1)&&!c.can_cache(257));
 for(int n:{12,16,20,24,32,34,40,48,60,64,96,144}){
  c.clear();for(int i=0;i<6;++i){auto* e=c.prepare(i,n);assert(e&&!c.find(i,n));e->coverage[0]=static_cast<unsigned char>(i);c.commit(*e);}
  assert(c.bytes()==static_cast<std::size_t>(6*n*n));
  for(int i=0;i<6;++i){auto* e=c.find(i,n);assert(e&&e->coverage[0]==i);}
 }
 c.clear();for(int i=0;i<8;++i){auto* e=c.prepare(i,32);assert(e);c.commit(*e);}
 assert(c.find(0,32));auto* e=c.prepare(8,32);assert(e);c.commit(*e);
 assert(c.find(0,32)&&!c.find(1,32)&&c.find(8,32));
 c.set_budget(1024);assert(c.bytes()==1024);assert(!c.can_cache(33));
 assert(!c.prepare(9,33));c.set_budget(0);assert(c.bytes()==0&&!c.can_cache(1));
 c.set_budget(128*1024);e=c.prepare(1,256);assert(e);c.commit(*e);e=c.prepare(2,256);assert(e);c.commit(*e);assert(c.bytes()==128*1024);
 e=c.prepare(3,256);assert(e);assert(!c.find(1,256));c.discard(*e);assert(c.bytes()==65536&&!c.find(3,256));c.clear();assert(c.bytes()==0);
 // Distinguish families, variants and geometry parameters; cache 32 entries without exceeding payload budget.
 using namespace gdi_engine::detail;
 IconCache<IconKey,32> shared;
 const IconKey keys[]={{IconFamily::Basic,1},{IconFamily::Profile,1},{IconFamily::Profile,2},{IconFamily::Profile,1,48,3},{IconFamily::Profile,1,48,2}};
 for(unsigned i=0;i<5;++i){auto* entry=shared.prepare(keys[i],40);assert(entry);entry->coverage[0]=static_cast<std::uint8_t>(i);shared.commit(*entry);}
 for(unsigned i=0;i<5;++i){auto* entry=shared.find(keys[i],40);assert(entry&&entry->coverage[0]==i);assert(!shared.find(keys[i],48));}
 shared.clear();for(unsigned i=0;i<32;++i){auto* entry=shared.prepare({IconFamily::UiDetail,i},40);assert(entry);shared.commit(*entry);}
 assert(shared.bytes()==51200);assert(shared.find({IconFamily::UiDetail,0},40));
 auto* next=shared.prepare({IconFamily::UiDetail,32},40);assert(next);shared.commit(*next);assert(!shared.find({IconFamily::UiDetail,1},40));assert(shared.find({IconFamily::UiDetail,0},40));
 shared.set_budget(1600);assert(shared.bytes()==1600);shared.clear();assert(!shared.bytes());
 // Palette preserves the previous formula for every coverage value and arbitrary channel values.
 CoveragePalette palette;
 for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){
  const auto ink=(a<<16)|(b<<8)|(255u-a),paper=(b<<16)|((255u-b)<<8)|a;
  const auto& p=palette.get(ink,paper);
  for(unsigned w=0;w<=16;++w){auto blend=[&](unsigned shift){return ((((ink>>shift)&255u)*w+((paper>>shift)&255u)*(16-w)+8)/16)<<shift;};assert(p[w]==(blend(16)|blend(8)|blend(0)));}
  assert(&p==&palette.get(ink,paper));
 }
 palette.clear();assert(palette.get(0x123456,0xabcdef)[16]==0x123456);
}
