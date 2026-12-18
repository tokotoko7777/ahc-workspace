#pragma once
#include "mst-restriction-guard.hpp"
#include <array>
#include <bit>
#include <cassert>
#include <climits>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#include <span>
#include <utility>
#include <vector>

namespace ahc_mst_restriction_guard {
enum class Exact { guaranteed, possible_loss, invalid };
struct ExactAnswer {
    Exact status=Exact::invalid;
    int from=-1,to=-1;
    std::int64_t witness_length=0; // possible assignment in the interval relaxation
    int thresholds=0,block_checks=0;
};

namespace detail {
inline bool simple_path_through_external(const std::array<unsigned,16>& P,int n,int u,int v,unsigned outside){
    // Vertex/block incidence forest. A vertex is on some simple u-v path
    // exactly when it lies in a block on the incidence path from u to v.
    std::array<int,16> dfs_id{},low{};
    std::vector<std::pair<int,int>> edge_stack;
    std::array<unsigned,16> blocks{};
    int clock=0,count=0;
    auto go=[&](auto&& self,int x,int parent)->void{
        dfs_id[x]=low[x]=++clock;
        for(unsigned m=P[x];m;m&=m-1){
            const int y=std::countr_zero(m);
            if(y==parent)continue;
            if(!dfs_id[y]){
                edge_stack.emplace_back(x,y);self(self,y,x);
                low[x]=std::min(low[x],low[y]);
                if(low[y]>=dfs_id[x]){
                    unsigned cur=0;
                    for(;;){
                        assert(!edge_stack.empty());
                        auto [a,b]=edge_stack.back();edge_stack.pop_back();
                        cur|=(1u<<a)|(1u<<b);if(a==x&&b==y)break;
                    }
                    assert(count<16);blocks[count++]=cur;
                }
            }else if(dfs_id[y]<dfs_id[x]){
                edge_stack.emplace_back(x,y);low[x]=std::min(low[x],dfs_id[y]);
            }
        }
    };
    go(go,u,-1);if(!dfs_id[v])return false;
    std::array<std::uint32_t,32> tree{};
    for(int b=0;b<count;++b)for(unsigned m=blocks[b];m;m&=m-1){
        const int x=std::countr_zero(m);tree[x]|=std::uint32_t(1)<<(n+b);tree[n+b]|=std::uint32_t(1)<<x;
    }
    std::array<int,32> prev;prev.fill(-1);prev[u]=u;int q[32],r=0,w=0;q[w++]=u;
    while(r<w&&prev[v]<0){
        const int x=q[r++];
        for(auto s=tree[x];s;s&=s-1){
            int y=std::countr_zero(s);if(prev[y]<0)prev[y]=x,q[w++]=y;
        }
    }
    assert(prev[v]>=0);
    for(int t=v;t!=u;t=prev[t])if(t>=n&&(blocks[t-n]&outside))return true;
    return false;
}
}

// Exact over the relaxation where all undirected integer edge lengths can be
// chosen independently inside their closed intervals, and ties use one unique
// global id per edge. Rectangular geometry may make an interval counterexample
// impossible in reality; possible_loss is not a claim of geometric reachability.
// The score/order of actual returned edges is never guessed.
template<class Edge>
ExactAnswer exact_preserve(std::span<const int> subset,std::span<const int> outsiders,Edge bounds){
    ExactAnswer answer;
    const int k=subset.size(),n=k+outsiders.size();
    if(!k||n>16)return answer;
    std::vector<int> who(subset.begin(),subset.end());who.insert(who.end(),outsiders.begin(),outsiders.end());
    auto all=who;std::sort(all.begin(),all.end());
    if(all[0]<0||std::adjacent_find(all.begin(),all.end())!=all.end())return answer;
    struct E{int a,b;Interval w;};
    std::vector<E> e;std::vector<std::uint64_t> ids;
    for(int a=0;a<n;++a)for(int b=a+1;b<n;++b){
        const auto [j,l]=std::minmax(who[a],who[b]);
        auto w=bounds(j,l);if(w.lo>w.hi)return answer;
        e.push_back({a,b,w});ids.push_back(w.tie);
    }
    std::sort(ids.begin(),ids.end());
    if(std::adjacent_find(ids.begin(),ids.end())!=ids.end())return answer;
    if(k==1||k==n){answer.status=Exact::guaranteed;return answer;}
    for(const auto& target:e)if(target.b<k){
        std::vector<std::int64_t> lengths{target.w.lo};
        for(const auto& f:e)if(f.w.tie!=target.w.tie){
            const int jump=f.w.tie>target.w.tie;
            for(auto w:{f.w.lo,f.w.hi}){
                if(jump&&w==std::numeric_limits<std::int64_t>::max())continue;
                w+=jump;
                if(target.w.lo<w&&w<=target.w.hi)lengths.push_back(w);
            }
        }
        std::sort(lengths.begin(),lengths.end());
        lengths.erase(std::unique(lengths.begin(),lengths.end()),lengths.end());
        for(auto t:lengths){
            ++answer.thresholds;
            const Key threshold{t,target.w.tie};
            std::array<int,16> p;std::iota(p.begin(),p.begin()+n,0);
            auto root=[&](int x){while(x!=p[x])x=p[x]=p[p[x]];return x;};
            for(const auto& f:e)
                if(f.b<k&&f.w.tie!=target.w.tie&&Key{f.w.hi,f.w.tie}<threshold)p[root(f.a)]=root(f.b);
            const int u=root(target.a),v=root(target.b);
            if(u==v)break; // always-earlier connectivity only increases
            std::array<unsigned,16> g{};
            for(const auto& f:e)if(f.w.tie!=target.w.tie&&Key{f.w.lo,f.w.tie}<threshold){
                const int a=root(f.a),b=root(f.b);
                if(a!=b)g[a]|=1u<<b,g[b]|=1u<<a;
            }
            const unsigned outside=((1u<<n)-1)^((1u<<k)-1);
            ++answer.block_checks;
            if(detail::simple_path_through_external(g,n,u,v,outside)){
                answer.status=Exact::possible_loss;answer.from=who[target.a];answer.to=who[target.b];answer.witness_length=t;
                return answer;
            }
        }
    }
    answer.status=Exact::guaranteed;return answer;
}
}
