#pragma GCC optimize("O3")
#include "masked-weighted-intervals.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>
int main(){
  using std::pair;
  struct T{int l,r;bool fast;std::vector<pair<int,int>> a;};
  const int hi=std::numeric_limits<int>::max(),lo=std::numeric_limits<int>::min();
  const T a[]={
    {0,0,true,{}},{0,5,true,{{1,3},{4,5},{1,3},{4,5},{0,5}}},
    {hi-4095,hi-1,true,{{hi-4095,hi-4095},{hi-2,hi-1}}},
    {hi-4096,hi-1,false,{{hi-4096,hi-4096},{hi-2,hi-1}}},
    {lo,lo+4094,true,{{lo,lo+1023},{lo+1024,lo+4094},{lo+4094,lo+4094}}},
    {lo,lo+4095,false,{{lo,lo},{lo+4095,lo+4095}}},
    {-1,1,true,{{-1,-1},{-1,-1},{-1,0},{0,1},{1,1},{1,1}}},
    {-1024,10000,false,{{10,11},{12,13},{99,100}}},
  };
  int spans=0,count=0;
  for(double beta:{0.,.001,1.8,32.,1000.}){
    weighted_axis_intervals::Scratch old(beta);
    ahc_masked_weighted_intervals::Scratch now(beta);
    for(auto& x:a){
      old.clear();now.reset(x.l,x.r);assert(now.fast()==x.fast);
      for(auto [l,r]:x.a){old.add(l,r);now.add(l,r);}
      old.prepare(x.l,x.r);now.prepare();assert(old.spans.size()==now.spans().size());
      for(unsigned j=0;j<old.spans.size();++j){
        auto l=old.spans[j],r=now.spans()[j];
        assert(l.lo==r.lo&&l.length==r.length&&l.satisfaction==r.satisfaction);++spans;
      }
      for(double r:{0.,0x1p-53,0.1,0.25,0.5,0.75,0.9,std::nextafter(1.,0.)}){
        int u=old.sample(r),v=now.sample(r);
        assert(u==v&&x.l<=u&&u<=x.r);++count;
      }
    }
  }
  std::cout<<"edge cases: "<<spans<<" identical spans, "<<count<<" samples\n";
}
