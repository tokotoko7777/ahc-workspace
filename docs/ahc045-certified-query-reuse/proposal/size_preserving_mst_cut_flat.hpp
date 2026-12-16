#pragma once
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <span>
#include <utility>

// https://atcoder.jp/contests/ahc045/tasks/ahc045_a
// Reuse with a connected tree on n=2..30 and local vertices 0..n-1.
// Old group A has vertices 0..na-1. Return masks of valid new A groups.
namespace ahc045_treecut_flat {
struct Cut{int edge; std::uint32_t a;};
struct CutList{
    std::array<Cut,29> cut{};
    int n=0;
    constexpr auto begin()const{return cut.begin();}
    constexpr auto end()const{return cut.begin()+n;}
    constexpr bool empty()const{return !n;}
    constexpr void push(int edge,std::uint32_t a){cut[n++]={edge,a};}
};
inline CutList options(int n,int na,std::span<const std::pair<int,int>> tree){
    using Mask=std::uint32_t;
    assert(2<=n&&n<=30&&1<=na&&na<n&&int(tree.size())==n-1);
    std::array<signed char,30> first;
    std::array<signed char,58> to,next;
    first.fill(-1);
    for(int i=n-2;i>=0;--i){
        auto [a,b]=tree[i];
        assert(0<=a&&a<n&&0<=b&&b<n&&a!=b);
        int s=2*i;
        next[s]=first[a];to[s]=b;first[a]=s;
        next[s+1]=first[b];to[s+1]=a;first[b]=s+1;
    }
    const Mask all=(Mask(1)<<n)-1, old=(Mask(1)<<na)-1;
    Mask visited=0;CutList out;
    auto dfs=[&](auto&& rec,int a,int p)->Mask{
        assert(!(visited>>a&1));visited|=Mask(1)<<a;
        Mask mask=Mask(1)<<a;
        for(int j=first[a];j>=0;j=next[j]){
            int b=to[j];if(b==p)continue;
            auto side=rec(rec,b,a);mask|=side;
            if((a<na)==(b<na))continue;
            const int k=std::popcount(side);
            if(k!=na&&n-k!=na)continue;
            auto s=k==na?side:(all^side);
            if(k==na&&n-k==na&&std::popcount((all^side)^old)<std::popcount(side^old))s=all^side;
            if(s!=old)out.push(j/2,s);
        }
        return mask;
    };
    const auto reached=dfs(dfs,0,-1);assert(reached==all);
    return out;
}
}
