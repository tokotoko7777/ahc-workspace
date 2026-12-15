#pragma GCC optimize("O3")
#include "distance_ledger.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <vector>
int main(){
  std::mt19937 rng(170161);
  constexpr int inf=1000000000;
  int edits=0;
  for(int q=0;q<3000;++q){
    const int n=2+rng()%107;
    std::vector<int> d(n,inf);
    ahc::DistanceLedger x{std::int64_t(n)*inf,n,inf};
    for(int r=0;r<60;++r){
      const int v=rng()%n,after=rng()%4?int(rng()%inf):inf;
      x.replace(d[v],after);d[v]=after;
      std::int64_t sum=0;int fail=0;
      for(int z:d){sum+=z;fail+=z==inf;}
      assert(x.sum==sum&&x.missing==fail&&x.all_reached()==(fail==0));++edits;
    }
  }
  std::cout<<edits<<" replacements exactly match full sum and reachability.\n";
}
