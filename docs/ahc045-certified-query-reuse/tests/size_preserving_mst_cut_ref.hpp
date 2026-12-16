#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

// Local vertex indices; first na entries form the old A. A connected tree on
// n vertices is required. Return only cuts whose edge crosses the old split
// and whose new vertex counts still match. All arithmetic is on dense indices.
namespace ahc045_treecut_slow {
struct Cut{int edge; std::uint32_t a;};
inline std::vector<Cut> options(int n,int na,const std::vector<std::pair<int,int>>& T){
    assert(2<=n&&n<=30&&1<=na&&na<n&&int(T.size())==n-1);
    std::array<std::vector<std::pair<int,int>>,30> adj;
    for(int i=0;i<(int)T.size();++i){
        auto [a,b]=T[i];assert(0<=a&&a<n&&0<=b&&b<n&&a!=b);
        adj[a].emplace_back(b,i);adj[b].emplace_back(a,i);
    }
    std::vector<Cut> out;
    const auto all=(std::uint32_t(1)<<n)-1, old=(std::uint32_t(1)<<na)-1;
    std::uint32_t visited=0;
    auto dfs=[&](auto& rec,int a,int p)->std::uint32_t{
        assert(!(visited>>a&1));visited|=std::uint32_t(1)<<a;
        std::uint32_t mask=std::uint32_t(1)<<a;
        for(auto [b,i]:adj[a])if(b!=p){
            auto side=rec(rec,b,a);mask|=side;
            if((a<na)==(b<na))continue;
            const bool left=std::popcount(side)==na,right=std::popcount(all^side)==na;
            if(!left&&!right)continue;
            auto s=left?side:(all^side);
            if(left&&right&&std::popcount((all^side)^old)<std::popcount(side^old))s=all^side;
            if(s!=old)out.push_back({i,s});
        }
        return mask;
    };
    const auto reached=dfs(dfs,0,-1);assert(reached==all);
    return out;
}
}
