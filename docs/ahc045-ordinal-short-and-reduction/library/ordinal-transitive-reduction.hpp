#pragma once
// Exact reachability reduction for strict total-key comparisons received as a DAG.
// This preserves the feasible order set, not hinge weights or estimation quality.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <queue>
#include <utility>
#include <vector>

namespace ordinal_reduction {
struct Result{
    std::vector<std::pair<int,int>> keep;
    std::uint64_t word_ors=0;
    int vertices=0;
    bool acyclic=false;
};
// Edges (larger,smaller) of a strict rank. Induced graph edges are deduplicated.
inline Result reduce(int universe,const std::vector<std::pair<int,int>>& input){
    std::vector<int> table(universe,-1),keys;
    auto index=[&](int x){
        assert(0<=x&&x<universe);
        if(table[x]<0){table[x]=keys.size();keys.push_back(x);}
        return table[x];
    };
    auto in=input;
    std::sort(in.begin(),in.end());in.erase(std::unique(in.begin(),in.end()),in.end());
    std::vector<std::pair<int,int>> edges;
    for(auto [v,u]:in)edges.emplace_back(index(u),index(v));
    const int n=keys.size();
    std::vector<std::vector<int>> out(n);
    std::vector<int> deg(n,0);
    for(auto [u,v]:edges){out[u].push_back(v);++deg[v];}
    std::queue<int> q;
    for(int u=0;u<n;++u)if(!deg[u])q.push(u);
    std::vector<int> top(n,-1),vertex;
    while(!q.empty()){
        const int u=q.front();q.pop();
        top[u]=vertex.size();vertex.push_back(u);
        for(int v:out[u])if(--deg[v]==0)q.push(v);
    }
    Result r;r.vertices=n;
    if(int(vertex.size())<n)return r;
    r.acyclic=true;
    const int nwords=(n+63)/64;
    std::vector<std::uint64_t> desc(std::size_t(n)*nwords,0);
    auto begin=[&](int i){return desc.data()+std::size_t(i)*nwords;};
    for(int i=n-1;i>=0;--i){
        const int u=vertex[i];
        auto& a=out[u];
        std::sort(a.begin(),a.end(),[&](int x,int y){return top[x]<top[y];});
        auto row=begin(i);
        for(int v:a){
            const int j=top[v];assert(j>i);
            const int w=j/64;
            const auto b=std::uint64_t{1}<<(j%64);
            if(row[w]&b)continue;
            r.keep.emplace_back(keys[v],keys[u]);row[w]|=b;
            r.word_ors+=nwords-w;
            const auto over=begin(j);
            for(int k=w;k<nwords;++k)row[k]|=over[k];
        }
    }
    std::sort(r.keep.begin(),r.keep.end());
    return r;
}
}
