#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <utility>
namespace gdi_engine::detail {
// UI-thread-owned, exact-size allocations. The budget counts coverage payload only.
// Invalid/pending entries are never returned as hits.
template<class Key> class IconCache {
public:
 static constexpr int max_icon=256, slots=8;
 static constexpr std::size_t default_budget=128u*1024u;
 struct Entry {Key key{};int size=0;bool ready=false;std::uint64_t age=0;std::unique_ptr<std::uint8_t[]> coverage;};
private:
 std::array<Entry,slots> entries_{};
 std::size_t budget_=default_budget,bytes_=0;
 std::uint64_t clock_=0;
 static std::size_t payload(int size) noexcept{return static_cast<std::size_t>(size)*size;}
 void touch(Entry& e) noexcept {e.age=++clock_;}
 Entry* oldest() noexcept {
  Entry* result=nullptr;
  for(auto& e:entries_)if(e.coverage&&(!result||e.age<result->age))result=&e;
  return result;
 }
public:
 explicit IconCache(std::size_t budget=default_budget) noexcept:budget_(budget){}
 IconCache(const IconCache&)=delete;IconCache& operator=(const IconCache&)=delete;
 std::size_t bytes() const noexcept{return bytes_;}
 std::size_t budget() const noexcept{return budget_;}
 bool can_cache(int size) const noexcept{return size>0&&size<=max_icon&&payload(size)<=budget_;}
 void discard(Entry& e) noexcept {if(e.coverage){bytes_-=payload(e.size);e.coverage.reset();}e.size=0;e.ready=false;e.age=0;}
 void clear() noexcept {for(auto& e:entries_)discard(e);clock_=0;}
 void set_budget(std::size_t n) noexcept {budget_=n;while(bytes_>budget_)discard(*oldest());}
 const Entry* find(Key key,int size) noexcept {
  for(auto& e:entries_)if(e.ready&&e.size==size&&e.key==key){touch(e);return &e;}
  return nullptr;
 }
 Entry* prepare(Key key,int size) noexcept {
  if(!can_cache(size))return nullptr;
  const auto n=payload(size);
  while(bytes_>budget_-n)discard(*oldest());
  Entry* slot=nullptr;
  for(auto& e:entries_)if(!e.coverage){slot=&e;break;}
  if(!slot){slot=oldest();discard(*slot);}
  std::unique_ptr<std::uint8_t[]> p(new(std::nothrow) std::uint8_t[n]);
  if(!p)return nullptr;
  slot->coverage=std::move(p);slot->key=key;slot->size=size;slot->ready=false;touch(*slot);bytes_+=n;
  return slot;
 }
 void commit(Entry& e) noexcept {e.ready=true;}
};
}
