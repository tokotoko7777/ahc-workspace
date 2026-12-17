#pragma once
// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-early-query-budget
// MIT. Atomic replacement of a *connected* induced subtree of a forest.
// This helper is used in an offline diagnostic, not in the frozen scorer.
#include <algorithm>
#include <cstddef>
#include <numeric>
#include <span>
#include <utility>
#include <vector>

namespace ahc_forest {
using edge = std::pair<int,int>;

// Precondition: 'forest' is a forest on 0..n-1. 'fresh' must not alias 'forest'.
// Returns false, leaving forest unmodified, if the old or new fragment
// is not a tree on exactly the distinct selected vertices.
// Outside edges and forest connected components are preserved on success.
inline bool replace_induced_tree(int n, std::span<edge> forest,
                                 std::span<const int> vertices, std::span<const edge> fresh) {
    const std::size_t k=vertices.size();
    if(n<1 || !k || k>std::size_t(n) || fresh.size()!=k-1) return false;
    std::vector<int> at(n,-1),parent(k),slots;
    slots.reserve(k-1);
    for(std::size_t i=0;i<k;++i){
        const int v=vertices[i];
        if(v<0||v>=n||at[v]!=-1)return false;
        at[v]=int(i);
    }
    auto root=[&](int x){
        while(x!=parent[x])x=parent[x]=parent[parent[x]];
        return x;
    };
    auto link=[&](int a,int b){
        a=root(a);b=root(b);
        if(a==b)return false;
        parent[a]=b;return true;
    };
    std::iota(parent.begin(),parent.end(),0);
    for(std::size_t i=0;i<forest.size();++i){
        auto [x,y]=forest[i];
        if(x<0||x>=n||y<0||y>=n)return false;
        int a=at[x],b=at[y];
        if(a<0||b<0)continue;
        if(!link(a,b))return false;
        slots.push_back(int(i));
    }
    if(slots.size()!=k-1)return false;
    std::iota(parent.begin(),parent.end(),0);
    for(auto [x,y]:fresh){
        if(x<0||x>=n||y<0||y>=n||at[x]<0||at[y]<0||!link(at[x],at[y]))return false;
    }
    for(std::size_t i=0;i<k-1;++i)forest[slots[i]]=fresh[i];
    return true;
}
}
