#include "detail/GDIIconCache.hpp"
#include <cassert>
#include <type_traits>
using Cache=gdi_engine::detail::IconCache<int>;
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
}
