#pragma once
// Small multi-list set packing, with at most 64 bits per list.
// Materialize conflicts using the caller's exact geometry. Select one per list.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>
#include <vector>
namespace small_disjoint {
using U=std::uint64_t;
template <int K> struct Option{
    long long reward=0;
    std::array<U,K> conflicts{};
};
template <int K> struct Verdict{
    bool found=false,complete=true;
    long long reward=std::numeric_limits<long long>::lowest();
    std::array<int,K> chosen{};
    std::uint64_t calls=0;
};
inline U full(int n){assert(0<=n&&n<=64);return n==64?~U(0):(U(1)<<n)-1;}
template <int K> inline Verdict<K> solve(const std::array<std::vector<Option<K>>,K>& options,int lists,
                                         std::uint64_t cap=1000000000ULL,bool first=false){
    assert(1<=lists&&lists<=K);
    std::array<U,K> initial{};
    std::array<int,K> active;active.fill(-1);
    for(int k=0;k<lists;++k)initial[k]=full(options[k].size());
    // Options must be in nonincreasing reward order, and low bits reflect it.
    for(int k=0;k<lists;++k)for(int j=1;j<int(options[k].size());++j)
        assert(options[k][j-1].reward>=options[k][j].reward);
    Verdict<K> out;out.chosen.fill(-1);
    auto run=[&](auto self,const std::array<U,K>& left,unsigned remaining,long long total)->bool{
        if(out.calls>=cap){out.complete=false;return true;}
        ++out.calls;
        if(!remaining){
            if(!out.found||total>out.reward){out.found=true;out.reward=total;out.chosen=active;}
            return first;
        }
        int select=-1,best=65;
        long long upper=total;
        for(unsigned u=remaining;u;u&=u-1){
            const int k=std::countr_zero(u);
            const int q=std::popcount(left[k]);
            if(!q)return false;
            upper+=options[k][std::countr_zero(left[k])].reward;
            if(q<best){best=q;select=k;}
        }
        if(out.found&&upper<=out.reward)return false;
        remaining^=1u<<select;
        for(U branch=left[select];branch;branch&=branch-1){
            const int p=std::countr_zero(branch);
            auto next=left;
            const auto& x=options[select][p];
            for(unsigned u=remaining;u;u&=u-1){
                auto k=std::countr_zero(u);
                next[k]&=~x.conflicts[k];
            }
            active[select]=p;
            if(self(self,next,remaining,total+x.reward))return true;
            active[select]=-1;
        }
        return false;
    };
    run(run,initial,(1u<<lists)-1,0);
    if(first&&out.found)out.complete=false; // witness only, not exhaustive optimum claim
    return out;
}
}
