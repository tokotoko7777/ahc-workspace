#pragma once
// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-query-flow
// MIT. Ordinal-only, apply all directly refuted internal edges of *one*
// spanning tree, even if the queried vertices induce a disconnected subgraph.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <numeric>
#include <span>
#include <utility>
#include <vector>
namespace ahc_query_splice {
using Edge=std::pair<int,int>;
struct Move{int slot,oracle_slot;};
inline Edge normalized(Edge e){if(e.first>e.second)std::swap(e.first,e.second);return e;}
template<class Merit>
std::vector<Move> plan(int n,std::span<const Edge> tree,std::span<const int> query,
           std::span<const Edge> oracle,Merit merit) {
    const int k=query.size();
    assert(n>=k&&2<=k&&k<=15&&int(oracle.size())==k-1);
    std::vector<int> of(n,-1),p(n,-1);
    for(int i=0;i<k;++i){int x=query[i];assert(0<=x&&x<n&&of[x]<0);of[x]=i;}
    auto root=[&](int x){while(p[x]>=0){if(p[p[x]]>=0)p[x]=p[p[x]];x=p[x];}return x;};
    auto link=[&](int x,int y){x=root(x);y=root(y);if(x==y)return false;if(p[x]>p[y])std::swap(x,y);p[x]+=p[y];p[y]=x;return true;};
    std::array<std::array<std::pair<int,int>,15>,15> adj;
    std::array<std::uint16_t,15> degree{},reply_bits{};
    std::array<Edge,14> ret{};
    std::array<float,14> key{};
    for(int i=0;i<k-1;++i){
        const auto [u,v]=oracle[i];assert(0<=u&&u<n&&0<=v&&v<n&&u!=v);
        int a=of[u],b=of[v];assert(0<=a&&0<=b);
        ret[i]={a,b};adj[a][degree[a]++]={b,i};adj[b][degree[b]++]={a,i};
        reply_bits[a]|=std::uint16_t(1U<<b);reply_bits[b]|=std::uint16_t(1U<<a);
        key[i]=merit(u,v);
    }
    std::array<int,14> slots;
    std::array<Edge,14> cut{},cur{};
    int c=0;
    for(int i=0;i<int(tree.size());++i){
        auto [u,v]=tree[i];assert(0<=u&&u<n&&0<=v&&v<n&&u!=v);
        int a=of[u],b=of[v];
        if(a>=0&&b>=0&&!(reply_bits[a]>>b&1U)){
            assert(c<k-1);slots[c]=i;cut[c]=cur[c]={a,b};++c;
        }else {const bool ok=link(u,v);assert(ok);}
    }
    if(!c)return {};
    std::array<int,15> base;
    for(int i=0;i<k;++i)base[i]=root(query[i]);
    std::vector<Move> out;
    out.reserve(c);
    for(int j=0;j<c;++j){
        // Check the current global cut after contracting *all* unchanged paths,
        // including paths through vertices never observed by this question.
        int d[15];std::iota(d,d+k,0);
        auto r=[&](int x){while(d[x]!=x)x=d[x]=d[d[x]];return x;};
        for(int a=0;a<k;++a)for(int b=0;b<a;++b)if(base[a]==base[b])d[r(a)]=r(b);
        for(int i=0;i<c;++i)if(i!=j)d[r(cur[i].first)]=r(cur[i].second);
        const auto [u,v]=cut[j];assert(r(u)!=r(v));
        int mask=0;
        auto find=[&](auto&& self,int x,int parent,int carry)->bool{
            if(x==v){mask=carry;return true;}
            for(int k0=0;k0<degree[x];++k0){
                auto [y,i]=adj[x][k0];
                if(y!=parent&&self(self,y,x,carry|(1<<i)))return true;
            }
            return false;
        };
        const bool found=find(find,u,-1,0);assert(found);
        int best=-1;
        for(unsigned live=unsigned(mask);live;live&=live-1){
            int i=std::countr_zero(live);
            const auto [a,b]=ret[i];
            if(r(a)!=r(b)&&(best<0||std::pair{key[i],i}<std::pair{key[best],best}))best=i;
        }
        assert(best>=0);
        out.push_back({slots[j],best});cur[j]=ret[best];
    }
    return out;
}
} // namespace ahc_query_splice
