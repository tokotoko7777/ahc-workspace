#include "interval_marginals.hpp"
#include <cassert>
#include <iostream>
#include <random>

int main(){
  constexpr int inf=1<<20;
  std::mt19937 rng(7131);
  for(int t=0;t<2400;++t){
    int n=1+rng()%10;
    IntervalDagMarginals<int> graph(n,inf);
    std::vector<std::vector<IntervalDagMarginals<int>::Arc>> e(n);
    for(int i=0;i<n;++i)for(int j=i+1;j<=std::min(n,i+4);++j)if(rng()%3){
      int price=int(rng()%13)-3;bool cover=rng()%3;
      graph.add(i,j,price,cover);e[i].push_back({j,price,cover});
    }
    auto result=graph.run();
    int best=inf;std::vector<int> a(n,inf),b(n,inf);
    auto enumerate=[&](auto&& self,int x,int cost,unsigned mask,int skip,int force)->void{
      if(x==n){
        if(force<0){
          best=std::min(best,cost);
          for(int y=0;y<n;++y){
            int& ref=(mask>>y&1)?a[y]:b[y];
            ref=std::min(ref,cost);
          }
        }else a[force]=std::min(a[force],cost);
        return;
      }
      if(x==skip)self(self,x+1,cost,mask,skip,force);
      for(auto z:e[x]){
        unsigned m=z.covers?((1u<<(z.to-x))-1)<<x:0;
        self(self,z.to,cost+z.cost,mask|m,skip,force);
      }
    };
    enumerate(enumerate,0,0,0,-1,-1);
    assert(result.best==best&&result.covered==a&&result.uncovered==b);
    for(int x=0;x<n;++x){
      a[x]=inf;enumerate(enumerate,0,0,0,x,x);
      assert(result.permit_skip[x]==a[x]);
    }
  }
  std::cout<<"interval-DAG exhaustive comparisons: 2400\n";
}

