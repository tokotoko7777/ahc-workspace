#include "masked_top_two.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <vector>
int main(){
  std::mt19937_64 rng(25757339869ull);
  for(int t=0;t<60000;++t){
    int n=rng()%65;
    const auto active=rng()&ahc::MaskedTopTwo::full(n);
    std::vector<double> a(n);
    for(double& w:a)w=double(rng()%101)/32.;
    ahc::MaskedTopTwo mask(a,active);
    std::vector<ahc::MaskedTopTwo::Tier> tiers(rng()%6);
    std::vector<double> brute{0.,0.};
    for(auto& tier:tiers){
      const std::uint64_t x=rng()&ahc::MaskedTopTwo::full(n);
      const double mult=double(rng()%33)/32.;
      tier={mask.project(x),mult};
      for(int i=0;i<n;++i)if((active&x)>>i&1u)brute.push_back(a[i]*mult);
    }
    std::sort(brute.begin(),brute.end(),std::greater{});
    const auto got=mask.best_two(tiers);
    assert(got==std::pair(brute[0],brute[1]));
  }
  std::cout<<"60000 deterministic randomized comparisons passed\n";
}
