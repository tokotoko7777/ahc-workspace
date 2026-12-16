#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>
namespace ahc_grouped_conflict {
struct Choice {int weight;uint32_t incompatible;};
struct Result {int weight=0;uint32_t used=0;int visited=0;bool complete=true;};
template<class Timeout>
Result solve(const std::vector<Choice>& a,const std::vector<uint32_t>& groups,Timeout stop){
    assert(a.size()<=32&&groups.size()<=8);
    bool allPositive=std::all_of(a.begin(),a.end(),[](auto q){return q.weight>=0;});
    assert(allPositive);
    uint32_t u=0;
    for(auto g:groups){assert(!(u&g));u|=g;}
    assert(std::popcount(u)==int(a.size()));
    Result r;
    auto upper=[&](uint32_t available){
        int x=0;
        while(available){
            int i=std::countr_zero(available);available&=available-1;
            x=std::max(x,a[i].weight);
        }
        return x;
    };
    auto dfs=[&](auto&& self,unsigned remaining,uint32_t avoid,uint32_t used,int pts)->void{
        if(!r.complete)return;
        ++r.visited;
        if((r.visited&31)==0&&stop()){r.complete=false;return;}
        if(pts>r.weight)r.weight=pts,r.used=used;
        if(!remaining)return;
        int upperBound=pts,key=-1,smallest=999;
        for(auto g=remaining;g;g&=g-1){
            const int j=std::countr_zero(g);
            const uint32_t b=groups[j]&~avoid;
            upperBound+=upper(b);
            if(int k=std::popcount(b);k<smallest)smallest=k,key=j;
        }
        if(upperBound<=r.weight)return;
        const unsigned tail=remaining^(1u<<key);
        uint32_t b=groups[key]&~avoid;
        int order[32],n=0;
        for(;b;b&=b-1)order[n++]=std::countr_zero(b);
        std::sort(order,order+n,[&](int x,int y){return a[x].weight>a[y].weight;});
        for(int j=0;j<n;++j){
            const int x=order[j];
            self(self,tail,avoid|a[x].incompatible,used|(1u<<x),pts+a[x].weight);
        }
        self(self,tail,avoid,used,pts);
    };
    dfs(dfs,(1u<<groups.size())-1,0,0,0);
    return r;
}
}
