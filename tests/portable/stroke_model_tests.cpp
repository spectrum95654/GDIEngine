#include "LedoGDIStrokeModel.hpp"
#include <cassert>
#include <array>
using namespace ledo_gdi;
int main(){
 using namespace stroke_model;
 assert(coverage({5,5},{0,5},{10,5},1)==255);
 assert(coverage({5,6},{0,5},{10,5},1)==128);
 assert(coverage({5,7},{0,5},{10,5},1)==0);
 assert(coverage({5,5},{0,5.5},{10,5.5},1)==255);
 assert(premultiply(128,255,100,0)==0x80803200u);
 for(auto pair: {std::array<StrokePoint,2>{{{1.2,2.4},{27.8,19.1}}},std::array<StrokePoint,2>{{{9,29},{3,0}}},std::array<StrokePoint,2>{{{10.5,10.5},{10.5,10.5}}}}){
  std::array<unsigned,1024> actual{};
  capsule(pair[0],pair[1],1.5,0,0,32,32,[&](int x,int y,unsigned a){assert(x>=0&&y>=0&&x<32&&y<32);actual[y*32+x]=a;});
  for(int y=0;y<32;++y)for(int x=0;x<32;++x)assert(actual[y*32+x]==coverage({double(x),double(y)},pair[0],pair[1],1.5));
 }
}
