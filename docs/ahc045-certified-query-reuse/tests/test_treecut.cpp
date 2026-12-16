#pragma GCC optimize("O3")
#include "../proposal/size_preserving_mst_cut.hpp"
#include <iostream>
#include <numeric>
#include <random>
#include <tuple>
using Edge=std::tuple<int,int,int>;
Edge canon(int a,int b,int d){return {d,std::min(a,b),std::max(a,b)};}
std::vector<Edge> mst(int n,std::vector<Edge> E,unsigned allow){
    std::vector<int> p(n);std::iota(p.begin(),p.end(),0);
    auto find=[&](int x){while(x!=p[x])x=p[x];return x;};
    std::sort(E.begin(),E.end());
    std::vector<Edge> out;
    for(auto [w,a,b]:E)if(allow>>a&1&&allow>>b&1){
        int x=find(a),y=find(b);if(x!=y){p[x]=y;out.emplace_back(w,a,b);}
    }
    return out;
}
int cost(const std::vector<Edge>& x){int c=0;for(auto e:x)c+=std::get<0>(e);return c;}
int main(){
  std::mt19937 r(0x459248);int certain=0,ties=0,reused=0;
  for(int k=0;k<42000;++k){
    int na=1+r()%7,nb=1+r()%7,n=na+nb;
    unsigned all=(1U<<n)-1U,a=(1U<<na)-1U;
    std::vector<Edge> edge;
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)edge.push_back(canon(i,j,(r()%40)*(k%3?1:2)));
    auto T=mst(n,edge,all);std::vector<std::pair<int,int>> input;
    for(auto [d,x,y]:T)input.emplace_back(x,y);
    auto old=cost(mst(n,edge,a))+cost(mst(n,edge,all^a));
    for(auto z:ahc045_treecut::options(n,na,input)){
        assert(std::popcount(z.a)==na&&z.a!=a);
        auto [d,x,y]=T[z.edge];
        assert((x<na)!=(y<na));
        std::vector<Edge> left,right;
        for(int i=0;i<(int)T.size();++i)if(i!=z.edge){
            auto [w,u,v]=T[i];assert((z.a>>u&1)==(z.a>>v&1));
            ((z.a>>u&1)?left:right).push_back(T[i]);
        }
        assert(left==mst(n,edge,z.a)&&right==mst(n,edge,all^z.a));
        const int now=cost(left)+cost(right);assert(now<=old);
        ++certain;ties+=(now==old);reused+=(std::popcount(z.a^a)>2);
    }
  }
  // Explicit Euclidean counterexample: old A = {(0,0),(0,2)} and
  // old B = {(80,-60),(90,60)}. The intra-A edge 0--1 is short.
  // Its removal preserves sizes 2+2 but worsens 122 -> 207.
  std::vector<Edge> E{canon(0,1,2),canon(0,2,100),canon(0,3,108),
                      canon(1,2,101),canon(1,3,107),canon(2,3,120)};
  auto T=mst(4,E,15);std::vector<std::pair<int,int>> pp;
  for(auto [d,x,y]:T)pp.emplace_back(x,y);
  assert(cost(T)-2==207&&cost(mst(4,E,3))+cost(mst(4,E,12))==122);
  assert(ahc045_treecut::options(4,2,pp).empty());
  std::cout<<"42000 integer graphs "<<certain<<" valid cuts, "<<ties<<" tied, "<<reused<<" multi-membership; same-group counterexample passed\n";
}
