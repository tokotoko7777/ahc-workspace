#pragma once
// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-anchored-quotient
// MIT. One MST reply, two fixed boundary anchors, unchanged quotas.
#include <array>
#include <bit>
#include <cassert>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>
namespace ahc_anchored_recut {
struct Cut { int edge=-1; unsigned side=0; };
template<class Key>
inline Cut choose(std::span<const std::pair<int,int>> t, unsigned old,
                  unsigned fixed_left, unsigned fixed_right, Key&& weight,
                  unsigned retain_edges=0) {
    const int n=int(t.size())+1;assert(2<=n&&n<=15);
    const unsigned all=(1U<<n)-1;
    assert(old&&old!=all&&(old&~all)==0&&(fixed_left&~old)==0&&(fixed_right&old)==0&&(fixed_right&~all)==0);
    const int cap=std::popcount(old);
    int degree[15]{};
    std::array<std::array<std::pair<int,int>,15>,15> adj;
    for(int j=0;j<n-1;++j) {
        const auto [a,b]=t[j];assert(0<=a&&0<=b&&a<n&&b<n&&a!=b);
        adj[a][degree[a]++]={b,j};adj[b][degree[b]++]={a,j};
    }
    std::array<unsigned,14> side;
    auto dfs=[&](auto&& self,int a,int from)->unsigned {
        unsigned z=1U<<a;
        for(int j=0;j<degree[a];++j) {
            const auto [u,i]=adj[a][j];if(u==from)continue;
            z|=(side[i]=self(self,u,a));
        }
        return z;
    };
    const unsigned seen=dfs(dfs,0,-1);assert(seen==all);
    Cut best;
    using W=std::decay_t<decltype(weight(0))>;
    W bw{};
    for(int j=0;j<n-1;++j) {
        const auto [a,b]=t[j];
        if(((old>>a^old>>b)&1U)==0||(retain_edges>>j&1U))continue;
        for(unsigned z : {side[j],all^side[j]}) {
            if(z==old||std::popcount(z)!=cap||(z&fixed_left)!=fixed_left||(z&fixed_right))continue;
            W w=weight(j);
            if(best.edge<0||std::tuple{w,-std::popcount(old^z),-j,~z}>
                            std::tuple{bw,-std::popcount(old^best.side),-best.edge,~best.side}){best={j,z};bw=w;}
        }
    }
    return best;
}
} // namespace ahc_anchored_recut
