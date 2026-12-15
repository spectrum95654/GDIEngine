#include "LedoGDIAdvancedModel.hpp"
#include <cassert>
#include <random>
#include <vector>
#include <utility>
using namespace ledo_gdi;
// Independent oracle: split contiguous runs by column, then scan each run
// for extrema, choosing the earliest on ties. Missing entries are gaps.
static void check_reducer(){
 std::mt19937 rng(71);
 for(int trial=0;trial<500;++trial){
  const std::size_t n=1+rng()%300, axis=n+rng()%50;const int width=rng()%120;
  std::vector<int> data(n);std::vector<unsigned char> missing(n);
  for(std::size_t i=0;i<n;++i){data[i]=static_cast<int>(rng()%101)-50;missing[i]=rng()%11==0;}
  using P=std::pair<int,int>;std::vector<P> actual,expected;
  auto col=[&](std::size_t i){return axis>1?static_cast<int>(i*width/(axis-1)):width/2;};
  for(std::size_t i=0;i<n;){
   if(missing[i]){expected.emplace_back(-1,0);++i;continue;}
   auto end=i+1;while(end<n&&!missing[end]&&col(end)==col(i))++end;
   auto lo=i,hi=i;for(auto j=i+1;j<end;++j){if(data[j]<data[lo])lo=j;if(data[j]>data[hi])hi=j;}
   for(auto j=i;j<end;++j)if(j==i||j==lo||j==hi||j==end-1)expected.emplace_back(col(i),data[j]);
   i=end;
  }
  series_pixels(data.data(),missing.data(),n,axis,width,[&](int x,int v){actual.emplace_back(x,v);},[&]{actual.emplace_back(-1,0);});
  assert(actual==expected);
 }
}
int main(){check_reducer();RowSelection s;assert(s.replace(0,1000000)&&s.count()==1000000);assert(s.set(1,999999,false)&&s.count()==2&&s.contains(0)&&s.contains(999999));int visits=0;assert(s.visit([&](int a,int b) noexcept {assert((visits==0&&a==0&&b==1)||(visits==1&&a==999999&&b==1000000));++visits;return true;}));assert(visits==2);assert(!s.visit([](int,int) noexcept {return false;}));s.trim(10);assert(s.count()==1);s.clear();std::vector<bool> oracle(100);std::mt19937 rng(13);for(int n=0;n<5000;++n){int a=rng()%100,b=rng()%100;if(a>b)std::swap(a,b);++b;bool on=rng()%2;assert(s.set(a,b,on));for(int i=a;i<b;++i)oracle[i]=on;int c=0;for(int i=0;i<100;++i){assert(s.contains(i)==oracle[i]);c+=oracle[i];}assert(s.count()==c);}
 int data[]={2,100,-9,4,7,0,3,8};unsigned char missing[]={0,0,0,0,1,0,0,0};std::vector<int> out;series_pixels(data,missing,8,8,0,[&](int x,int v){assert(x==0);out.push_back(v);},[&]{out.push_back(999);});assert((out==std::vector<int>{2,100,-9,4,999,0,8}));std::vector<int> many(60000,3);many[123]=500;int points=0;bool peak=false;series_pixels(many.data(),nullptr,many.size(),many.size(),599,[&](int,int v){++points;peak|=v==500;},[]{});assert(points<=2400&&peak);for(int w=1;w<100;++w)for(int n=1;n<20;++n)for(int x=0;x<w;++x){int i=tab_at(x,w,n);assert(i>=0&&i<n&&x>=tab_edge(i,w,n)&&x<tab_edge(i+1,w,n));}}
