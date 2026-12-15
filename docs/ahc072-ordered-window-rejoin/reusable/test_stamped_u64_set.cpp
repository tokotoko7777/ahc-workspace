#include "stamped_u64_set.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <unordered_set>

int main(){
  std::mt19937_64 rng(33135);
  ahc::StampedU64Set open;
  std::unordered_set<std::uint64_t> reference;
  std::size_t queries=0;
  for(int mode=0;mode<3;++mode){
    for(int round=0;round<300;++round){
      open.clear();reference.clear();
      auto target=1+rng()%1400;
      for(std::size_t j=0;j<target;++j){
        auto v=rng();
        if(mode==0)v%=120;
        if(mode==1)v=v%300*64;
        assert(open.contains(v)==reference.contains(v));
        assert(open.insert(v)==reference.insert(v).second);
        assert(open.size()==reference.size());
        assert(open.contains(v));
        ++queries;
      }
      for(auto i:reference)assert(open.contains(i));
    }
  }
  std::cout<<queries<<" mixed insertion/contains and clear rounds identical\n";
}
