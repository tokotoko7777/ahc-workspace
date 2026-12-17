#pragma GCC optimize("O3")
#define ANCHOR_MODE 8
#define QF_REPART 1
#define QF_PACK 1
#ifndef QF_PACK
#define QF_PACK 0
#endif
#ifndef QF_TAIL
#define QF_TAIL 0
#endif
#ifndef QF_HOLD
#define QF_HOLD 0
#endif
#ifndef QF_MOVE
#define QF_MOVE 0
#endif
#ifndef QF_EARLY
#define QF_EARLY 0
#endif
#ifndef QF_CORE
#define QF_CORE 0
#endif
#ifndef QF_TAPE
#define QF_TAPE 0
#endif
#ifndef QF_PAIR_RECEIPT
#define QF_PAIR_RECEIPT 0
#endif
#ifndef IQ_PLAN
#define IQ_PLAN 4
#endif
#ifndef IQ_SCOPE
#define IQ_SCOPE 2
#endif
#ifndef IQ_PRESSURE
#define IQ_PRESSURE 4
#endif
#ifndef IQ_FASTER
#define IQ_FASTER 1
#endif
#ifndef IQ_V3
#define IQ_V3 1
#endif
#ifndef IR_REGIONS
#define IR_REGIONS 2200
#endif
#ifndef IR_EARLY
#define IR_EARLY 1
#endif
#ifndef IR_SCOPE
#define IR_SCOPE 1
#endif
#ifndef IR_FAST
#define IR_FAST 1
#endif
#ifndef IR_MODE
#define IR_MODE 5
#endif
// Independent public-only initial grouping experiments for AHC045.
#ifndef IR_SCOPE
#define IR_SCOPE 0
#endif
#ifndef IR_FAST
#define IR_FAST 0
#endif
#ifndef IR_STOP_AT_GROUP
#define IR_STOP_AT_GROUP 0
#endif
#ifndef IR_EARLY
#define IR_EARLY 0
#endif
#ifndef IR_EARLY_CAP
#define IR_EARLY_CAP 64
#endif
#ifndef IR_EARLY_FIT_MS
#define IR_EARLY_FIT_MS 78
#endif
#ifndef IR_GUIDE
#define IR_GUIDE 0
#endif
#ifndef IR_GLOBAL
#define IR_GLOBAL 0
#endif
#ifndef IR_PANEL
#define IR_PANEL 0
#endif
#ifndef IR_PANEL_K
#define IR_PANEL_K 4
#endif
#ifndef IR_MODE
#define IR_MODE 0
#endif
#ifndef IR_FIXED
#define IR_FIXED 0
#endif
#ifndef IR_WARM_MOVES
#define IR_WARM_MOVES 7500
#endif
#ifndef IR_EXTRA_MOVES
#define IR_EXTRA_MOVES 10000
#endif
#ifndef IR_REGIONS
#define IR_REGIONS 460
#endif
#ifndef IR_STAGE_MS
#define IR_STAGE_MS 170
#endif
#ifndef IR_EXACT_MAX
#define IR_EXACT_MAX 12
#endif
#ifndef IR_MAX_REGION_N
#define IR_MAX_REGION_N 280
#endif
#ifndef IR_ORDERS
#define IR_ORDERS 4
#endif
#ifndef IR_TREE_ORDER
#define IR_TREE_ORDER 1
#endif
#ifndef IR_BUILD_TRIALS
#define IR_BUILD_TRIALS 36
#endif
#ifndef IR_BUILD_MS
#define IR_BUILD_MS 85
#endif
// AHC045 own work: optionally reuse exact induced MSTs from already answered queries.
// Pinned independent parent: https://github.com/tokotoko7777/ahc-workspace/blob/d43541d4ae00e9ceda07aabbc6be33318bdc8f11/docs/ahc045-certified-leaf-allocation/src/frozen.cpp
#ifndef D2_REUSE
#define D2_REUSE 1
#endif
// Terminal certified leaf exchange. Original solver control is left unchanged until the end.
// Base: https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc045-boundary-swap/candidate.cpp
#ifndef SB_LATE
#define SB_LATE 1
#endif
#ifndef SB_LATE_LEAVES
#define SB_LATE_LEAVES 1
#endif
#ifndef SB_LATE_PACK
#define SB_LATE_PACK 3
#endif
#ifndef SB_LATE_Q
#define SB_LATE_Q 56
#endif
#ifndef SB_REDIRECT
#define SB_REDIRECT 14
#endif
#ifndef SB_TERMINAL_INIT_TRIALS
#define SB_TERMINAL_INIT_TRIALS 60000
#endif
#ifndef SB_TERMINAL_INIT_STALE
#define SB_TERMINAL_INIT_STALE 6500
#endif
#ifndef SB_LATE_MS
#define SB_LATE_MS 34
#endif
#ifndef FAST_PANEL
#define FAST_PANEL 1
#endif
#ifndef SWAP_MODE
#define SWAP_MODE 2
#endif
#ifndef SWAP_MS
#define SWAP_MS 335
#endif
#ifndef SWAP_PROBES
#define SWAP_PROBES 104
#endif
#ifndef SWAP_WARM
#define SWAP_WARM 8
#endif
#ifndef ADAPT_REFRESH
#define ADAPT_REFRESH 1
#endif
#ifndef ADAPT_SURVIVE
#define ADAPT_SURVIVE 100
#endif
#ifndef ADAPT_CACHE
#define ADAPT_CACHE 1
#endif
#ifndef ADAPT_COMPARE
#define ADAPT_COMPARE 0
#endif
#ifndef ADAPT_BUNDLE
#define ADAPT_BUNDLE 1
#endif
#ifndef ADAPT_MODE
#define ADAPT_MODE 3
#endif
#ifndef ADAPT_MS
#define ADAPT_MS 300
#endif
#ifndef ADAPT_PREFIX
#define ADAPT_PREFIX 60
#endif
#ifndef ADAPT_POOL
#define ADAPT_POOL 1
#endif
#ifndef ADAPT_RESERVE
#define ADAPT_RESERVE 440
#endif
#ifndef ADAPT_SHORTLIST
#define ADAPT_SHORTLIST 4
#endif
#ifndef ADAPT_EQUAL
#define ADAPT_EQUAL 0
#endif
#ifndef GROUP_ENABLE
#define GROUP_ENABLE 1
#endif
#ifndef GROUP_PRIOR
#define GROUP_PRIOR 100
#endif
#ifndef GROUP_MS
#define GROUP_MS 730
#endif
#ifndef LATENT_ENABLE
#define LATENT_ENABLE 1
#endif
#ifndef LATENT_REG
#define LATENT_REG 10
#endif
#ifndef LATENT_PRIOR
#define LATENT_PRIOR 1
#endif
#ifndef LATENT_PARTICLES
#define LATENT_PARTICLES 6
#endif
#ifndef LATENT_STEPS
#define LATENT_STEPS 130
#endif
#ifndef LATENT_BLEND
#define LATENT_BLEND 70
#endif
#ifndef LATENT_FULL
#define LATENT_FULL 1
#endif
// AHC045 replayable, oracle-certified tree exchange; derived from own MIT baseline.
// https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/problems/ahc045/main.cpp
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <functional>
#include <limits>
#include <span>
#include <vector>

namespace quota_region {
// For every nonempty set, choose a leaf of an optimum tree and minimize the
// cost of the remaining tree plus the cheapest attachment of that leaf.
// Complete undirected graph with finite weights, distinct dense IDs.
template<class Weight> std::vector<double> all_subset_msts(int n,Weight w) {
    assert(1<=n&&n<=16);
    const unsigned top=1u<<n;
    std::vector<double> best(top),nearest(size_t(n)*top,std::numeric_limits<double>::infinity());
    for(int u=0;u<n;++u){
        std::array<double,16> ed;
        for(int v=0;v<n;++v)ed[v]=u!=v?double(w(u,v)):std::numeric_limits<double>::infinity();
        auto* row=nearest.data()+size_t(u)*top;
        for(unsigned s=1;s<top;++s){
            const unsigned v=std::countr_zero(s),prev=s&(s-1);
            row[s]=std::min(row[prev],ed[v]);
        }
    }
    for(unsigned s=1;s<top;++s){
        if(std::has_single_bit(s))continue;
        double value=std::numeric_limits<double>::infinity();
        for(unsigned t=s;t;t&=t-1){
            const unsigned v=std::countr_zero(t),old=s^(1u<<v);
            value=std::min(value,best[old]+nearest[size_t(v)*top+old]);
        }
        best[s]=value;
    }
    return best;
}
struct Partition{
    double score=0;
    std::array<unsigned,8> masks{};
    int evaluations=0;
};
// Assign every city to the given positive capacities, no contiguity restriction.
// Same-size labels are interchangeable for the objective.
inline Partition exact_masks(int n,std::span<const int> sizes,std::span<const double> cost) {
    const unsigned K=sizes.size(),top=1u<<n,all=(1u<<K)-1;
    assert(1<=n&&n<=16&&1<=K&&K<=8&&cost.size()==top);
    assert(std::count_if(sizes.begin(),sizes.end(),[](int x){return x>0;})==int(K));
    const double inf=std::numeric_limits<double>::infinity();
    std::vector<double> memo(size_t(all+1)*top,inf);
    std::vector<unsigned> choice(size_t(all+1)*top),slot(size_t(all+1)*top);
    Partition out;
    auto run=[&](auto&& go,unsigned s,unsigned bags)->double {
        if(!bags){assert(!s);return 0;}
        if(std::has_single_bit(bags)){assert(std::popcount(s)==sizes[std::countr_zero(bags)]);return cost[s];}
        size_t key=size_t(bags)*top+s;
        if(memo[key]!=inf)return memo[key];
        ++out.evaluations;
        double best=inf;
        const unsigned lo=s&(~s+1u),tail=s^lo;
        for(unsigned u=tail;;u=(u-1)&tail){
            const int k=std::popcount(u)+1;
            for(unsigned t=bags;t;t&=t-1){
                unsigned b=std::countr_zero(t);
                if(sizes[b]!=k)continue;
                const unsigned hit=u|lo;
                double value=cost[hit]+go(go,s^hit,bags^(1u<<b));
                if(value<best){best=value;choice[key]=hit;slot[key]=b;}
                // All later equal-size groups are equivalent.
                break;
            }
            if(!u)break;
        }
        assert(best!=inf);
        return memo[key]=best;
    };
    unsigned s=top-1,b=all;
    out.score=run(run,s,b);
    while(!std::has_single_bit(b)){
        size_t key=size_t(b)*top+s;
        unsigned t=slot[key];out.masks[t]=choice[key];s^=choice[key];b^=1u<<t;
    }
    out.masks[std::countr_zero(b)]=s;
    return out;
}
struct Ordered{
    double score=0;
    std::array<int,8> slots{};
    int evaluations=0;
};
// Optimal partition of a given vertex order into contiguous pieces of this
// multiset of capacities. Cost(start,length) may memoize repeated intervals.
template<class Cost> Ordered ordered(std::span<const int> sizes,Cost c){
    const unsigned K=sizes.size(),top=1u<<K;
    assert(1<=K&&K<=8);
    std::array<int,256> count{};std::array<unsigned,256> from{};
    std::array<double,256> dp;dp.fill(std::numeric_limits<double>::infinity());dp[0]=0;
    for(unsigned s=1;s<top;++s)count[s]=count[s&(s-1)]+sizes[std::countr_zero(s)];
    int tested=0;
    for(unsigned s=0;s<top-1;++s)if(dp[s]!=std::numeric_limits<double>::infinity()){
        for(unsigned t=(top-1)^s;t;t&=t-1){
            const unsigned j=std::countr_zero(t);
            bool equivalent=false;
            for(unsigned k=0;k<j;++k)if(!(s>>k&1)&&sizes[k]==sizes[j]){equivalent=true;break;}
            if(equivalent)continue;
            ++tested;
            const auto to=s|(1u<<j);
            const double z=dp[s]+c(count[s],sizes[j]);
            if(z<dp[to])dp[to]=z,from[to]=j;
        }
    }
    Ordered res;res.score=dp[top-1];res.evaluations=tested;
    unsigned s=top-1;
    for(unsigned i=K;i>0;--i){res.slots[i-1]=from[s];s^=1u<<from[s];}
    assert(s==0);return res;
}
}


namespace quota_region {
// Two half tables per vertex: same exact minima, O(n*2^(n/2)) temporary
// storage rather than n*2^n. The result vector still uses one entry per set.
template<class Weight> std::vector<double> subset_msts_half(int n,Weight w){
    assert(1<=n&&n<=16);
    const int cut=(n+1)/2;
    const unsigned low=1u<<cut,high=1u<<(n-cut),full=1u<<n;
    const double inf=std::numeric_limits<double>::infinity();
    std::array<std::array<double,512>,16> tbl;
    for(int v=0;v<n;++v){
        auto& row=tbl[v];
        row[0]=row[low]=inf;
        std::array<double,16> e;
        for(int u=0;u<n;++u)e[u]=v==u?inf:double(w(v,u));
        for(unsigned s=1;s<low;++s)row[s]=std::min(row[s&(s-1)],e[std::countr_zero(s)]);
        for(unsigned s=1;s<high;++s)row[low+s]=std::min(row[low+(s&(s-1))],e[cut+std::countr_zero(s)]);
    }
    std::vector<double> best(full);
    for(unsigned s=1;s<full;++s){
        if(std::has_single_bit(s))continue;
        double z=inf;
        for(unsigned t=s;t;t&=t-1){
            int v=std::countr_zero(t);unsigned old=s^(1u<<v);
            const auto& row=tbl[v];
            const auto near=std::min(row[old&(low-1)],row[low+(old>>cut)]);
            z=std::min(z,best[old]+near);
        }
        best[s]=z;
    }
    return best;
}
inline Partition exact_masks_fast(int n,std::span<const int> sizes,std::span<const double> cost){
    const unsigned K=sizes.size(),top=1u<<n,all=(1u<<K)-1;
    assert(1<=n&&n<=16&&1<=K&&K<=8&&cost.size()==top);
    for(int z:sizes)assert(z>=1);
    const double inf=std::numeric_limits<double>::infinity();
    std::vector<double> memo(size_t(all+1)*top,inf);
    std::vector<unsigned> choice(size_t(all+1)*top);
    Partition out;
    auto run=[&](auto&& go,unsigned s,unsigned bags)->double {
        if(!bags){assert(!s);return 0;}
        if(std::has_single_bit(bags)){assert(std::popcount(s)==sizes[std::countr_zero(bags)]);return cost[s];}
        size_t key=size_t(bags)*top+s;
        if(memo[key]!=inf)return memo[key];
        ++out.evaluations;
        double best=inf;unsigned box=0,hit=0;
        const unsigned lo=s&(~s+1u),tail=s^lo;
        unsigned handled=0;
        for(unsigned t=bags;t;t&=t-1){
            unsigned b=std::countr_zero(t);
            int count=sizes[b]-1;
            if(handled>>count&1)continue;
            handled|=1u<<count;
            auto visit=[&](auto&& rec,unsigned avail,int need,unsigned sub)->void{
                if(need==0){
                    double z=cost[sub]+go(go,s^sub,bags^(1u<<b));
                    // Equal costs choose the original descending subset order.
                    if(z<best||(z==best&&sub>hit))best=z,box=b,hit=sub;
                    return;
                }
                while(std::popcount(avail)>=need){
                    auto k=std::bit_floor(avail);
                    avail^=k;
                    rec(rec,avail,need-1,sub|k);
                }
            };
            visit(visit,tail,count,lo);
        }
        assert(best!=inf);
        choice[key]=(box<<n)|hit;
        return memo[key]=best;
    };
    unsigned s=top-1,b=all;
    out.score=run(run,s,b);
    while(!std::has_single_bit(b)){
        unsigned code=choice[size_t(b)*top+s];
        const unsigned t=code>>n,sub=code&(top-1);
        out.masks[t]=sub;s^=sub;b^=1u<<t;
    }
    out.masks[std::countr_zero(b)]=s;
    return out;
}
}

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

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

// Optional maximum-weight matching on a finite bipartite graph.
// O(E log E + sum component_size^3), O(V+E+max component_size^2).
// Edge endpoints are zero-based. Ignore w<=0. Require 0<w<=INT64_MAX/(16*max(1,nl+nr)).
// Return original edge indexes, in input order; among duplicate best endpoints ties favor earlier input.
namespace ahc045_match {
struct Edge { int l,r; std::int64_t w; };
struct DSU {
    std::vector<int> p,s;
    explicit DSU(int n):p(n),s(n,1){std::iota(p.begin(),p.end(),0);}
    int root(int u){while(p[u]!=u)u=p[u]=p[p[u]];return u;}
    void join(int u,int v){u=root(u);v=root(v);if(u==v)return;
        if(s[u]<s[v])std::swap(u,v);p[v]=u;s[u]+=s[v];}
};
inline std::vector<int> solve(int nl,int nr,const std::vector<Edge>& edges,bool component=true) {
    using I=std::int64_t;
    DSU d(nl+nr);
    int m=(int)edges.size();
    for(auto [x,y,w]:edges)if(w>0){
        assert(0<=x&&x<nl&&0<=y&&y<nr);
        assert(w<=std::numeric_limits<I>::max()/(16LL*std::max(1,nl+nr)));
        d.join(x,nl+y);
    }
    std::vector<std::pair<int,int>> ids;
    ids.reserve(m);
    for(int i=0;i<m;++i)if(edges[i].w>0)ids.emplace_back(component?d.root(edges[i].l):0,i);
    std::sort(ids.begin(),ids.end());
    std::vector<int> out;
    for(int b=0,j=0;b<(int)ids.size();b=j){
        while(j<(int)ids.size()&&ids[b].first==ids[j].first)++j;
        if(j==b+1){out.push_back(ids[b].second);continue;}
        std::vector<int> ls,rs;
        for(int k=b;k<j;++k){auto [x,y,w]=edges[ids[k].second];ls.push_back(x);rs.push_back(y);}
        auto uniq=[](auto& a){std::sort(a.begin(),a.end());a.erase(std::unique(a.begin(),a.end()),a.end());};
        uniq(ls);uniq(rs);
        // Square padding with zero entries: missing and dummy edges yield no selected edge.
        const int n=(int)std::max(ls.size(),rs.size());
        std::vector<I> val(n*n);
        std::vector<int> eidx(n*n,-1);
        for(int k=b;k<j;++k){int id=ids[k].second;auto [x,y,w]=edges[id];
            int i=int(std::lower_bound(ls.begin(),ls.end(),x)-ls.begin());
            int h=int(std::lower_bound(rs.begin(),rs.end(),y)-rs.begin());
            if(w>val[i*n+h]){val[i*n+h]=w;eidx[i*n+h]=id;}
        }
        // Rectangular-objective primal dual on the padded square, minimizes -val.
        const I inf=std::numeric_limits<I>::max()/4;
        std::vector<I> u(n+1),v(n+1),dist(n+1);
        std::vector<int> p(n+1),way(n+1);
        std::vector<unsigned char> used(n+1);
        for(int a=1;a<=n;++a){
            p[0]=a;int col=0;
            std::fill(dist.begin(),dist.end(),inf);std::fill(used.begin(),used.end(),0);
            do{
                used[col]=1;
                const int i=p[col];I best=inf;int next=0;
                for(int h=1;h<=n;++h)if(!used[h]){
                    const I x=-val[(i-1)*n+(h-1)]-u[i]-v[h];
                    if(x<dist[h]){dist[h]=x;way[h]=col;}
                    if(dist[h]<best){best=dist[h];next=h;}
                }
                for(int h=0;h<=n;++h)if(used[h])u[p[h]]+=best,v[h]-=best;else dist[h]-=best;
                col=next;
            }while(p[col]);
            while(col){const int prev=way[col];p[col]=p[prev];col=prev;}
        }
        for(int col=1;col<=n;++col)if(eidx[(p[col]-1)*n+col-1]>=0)out.push_back(eidx[(p[col]-1)*n+col-1]);
    }
    std::sort(out.begin(),out.end());
    return out;
}
}

#ifndef AHC045_ARM
#define AHC045_ARM 2
#endif
#include <algorithm>
#include <iterator>
#include <map>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <set>
#include <tuple>
#include <utility>
#include <vector>
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/library/hilbert-order.hpp
#include <cassert>
#include <cstdint>
// Pre-contest public source (created with generative AI):
// https://github.com/tokotoko7777/ahc-precontest-kit/blob/main/library/hilbert-order.hpp

// 2次元の点を、近い点どうしが近い番号になりやすいHilbert順へ変換する。
// x, y は 0 <= x,y < 2^bits、bits は1以上31以下。
// 戻り値の大小で点をsortすれば、空間的にまとまった1次元順序を作れる。
//
// 使い方:
// sort(points.begin(), points.end(), [](auto a, auto b) {
//   return hilbert_order_2d(a.x, a.y, 10) <
//          hilbert_order_2d(b.x, b.y, 10);
// });
inline std::uint64_t hilbert_order_2d(std::uint32_t x, std::uint32_t y,
                                      int bits) {
  assert(1 <= bits && bits <= 31);
  const std::uint32_t size = std::uint32_t{1} << bits;
  assert(x < size && y < size);

  const std::uint32_t mask = size - 1;
  std::uint64_t order = 0;
  for (std::uint32_t side = size >> 1; side > 0; side >>= 1) {
    const std::uint32_t right = (x & side) != 0;
    const std::uint32_t top = (y & side) != 0;
    order += std::uint64_t{side} * side * ((3 * right) ^ top);

    if (top == 0) {
      if (right == 1) {
        x = mask - x;
        y = mask - y;
      }
      const std::uint32_t temporary = x;
      x = y;
      y = temporary;
    }
  }
  return order;
}
#if !defined(AHC045_DISCOUNT_ONLY) && !defined(AHC045_ORDINAL)
#define AHC045_ORDINAL
#endif
#ifdef AHC045_ORDINAL
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/library/bounded-order-projection.hpp
#include <algorithm>
#include <cassert>
#include <type_traits>
#include <utility>
#include <vector>

// Cyclic pair projections for a bounded ordinal fit. Each pair (a,b)
// requests value[a] >= value[b]. This is a bounded-work approximation,
// not a certificate of global feasibility or a least-squares optimum.
template<class Real>
void project_bounded_order(std::vector<Real>& value,const std::vector<Real>& lower,
                           const std::vector<Real>& upper,
                           const std::vector<std::pair<int,int>>& constraints,
                           int sweeps) {
    static_assert(std::is_floating_point_v<Real>);
    assert(value.size()==lower.size() && value.size()==upper.size() && sweeps>=0);
    for(int pass=0;pass<sweeps;++pass) for(auto [a,b]:constraints) {
        assert(0<=a && a<int(value.size()) && 0<=b && b<int(value.size()));
        if(value[a]>=value[b]) continue;
        const Real lo=std::max(lower[a],lower[b]);
        const Real hi=std::min(upper[a],upper[b]);
        if(lo<=hi) value[a]=value[b]=std::clamp((value[a]+value[b])*Real(.5),lo,hi);
    }
}
#endif


#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <limits>
#include <tuple>
#include <utility>
#include <vector>

// Constraints are directed: (e,f) means f is earlier than e in the exact
// canonical complete-graph Kruskal ordering. Each nonempty range must come
// from at least one whole earlier-edge path connecting e's endpoints.
namespace certified_mst {
using Edge = std::pair<int,int>;
using Clock = std::chrono::steady_clock;

inline int edge_id(int a,int b,int n) {
    if(a>b) std::swap(a,b);
    return a*n+b;
}

struct Stats {
    int first_bad=0, swaps=0, inserted_bad=0, remaining=0, exhausted=0, dead=0;
    std::uint64_t checked=0;
};

struct WitnessIndex {
    const std::vector<Edge>& ordered;
    std::vector<int> begin,end;
    inline bool rejected(int x) const {return begin[x]>=0;}
    WitnessIndex(int n,const std::vector<Edge>& sorted)
       :ordered(sorted),begin(n*n,-1),end(n*n,-1) {
        assert(std::is_sorted(sorted.begin(),sorted.end()));
        for(int i=0;i<int(sorted.size());++i) {
            int x=sorted[i].first;
            if(begin[x]<0) begin[x]=i;
            end[x]=i+1;
        }
    }
};

inline Stats repair(int n,const std::vector<int>& members,std::vector<Edge>& edges,
                    const std::vector<float>& cost,const WitnessIndex& witness,
                    Clock::time_point deadline,std::vector<std::pair<int,int>>* history=nullptr) {
    Stats result;
    const int count=members.size();
    if(count<=2) return result;
    assert(int(edges.size())==count-1);
    std::vector<int> index(n,-1),current(edges.size()),bad;
    for(int i=0;i<count;++i) index[members[i]]=i;
    for(int i=0;i<count-1;++i) {
        int e=edge_id(edges[i].first,edges[i].second,n);
        current[i]=e;
        if(witness.rejected(e)) bad.push_back(i);
    }
    result.first_bad=bad.size();
    if(bad.empty()) return result;

    std::vector<int> head(count),to(2*(count-1)),next(to.size()),parent(count),
                     from(count),until(count),cursor(count),stack;
    stack.reserve(count);
    // Even ties strictly decrease the canonical Kruskal-rank sum. A deadline
    // and proposal cap are production safeguards, not correctness assumptions.
    constexpr int swap_limit=8192;
    while(!bad.empty() && result.swaps<swap_limit) {
        if(Clock::now()>=deadline) {++result.exhausted;break;}
        std::fill(head.begin(),head.end(),-1);
        for(int i=0;i<count-1;++i) {
            int a=index[current[i]/n],b=index[current[i]%n];
            assert(a>=0 && b>=0);
            to[2*i]=b;next[2*i]=head[a];head[a]=2*i;
            to[2*i+1]=a;next[2*i+1]=head[b];head[b]=2*i+1;
        }
        parent[0]=-1;from[0]=0;cursor=head;
        int tick=1;
        stack.push_back(0);
        while(!stack.empty()) {
            int v=stack.back(),i=cursor[v];
            if(i<0) {until[v]=tick;stack.pop_back();continue;}
            cursor[v]=next[i];
            int u=to[i];
            if(u==parent[v]) continue;
            parent[u]=v;
            from[u]=tick++;
            stack.push_back(u);
        }
        assert(tick==count);
        std::tuple<int,float,int,int> key={2,0,0,0};
        int slot=-1,repl=-1;
        for(int j=0;j<int(bad.size());++j) {
            int i=bad[j],e=current[i];
            int a=index[e/n],b=index[e%n],child=(parent[a]==b?a:b);
            auto side=[&](int v) {return from[child]<=from[v] && from[v]<until[child];};
            for(int k=witness.begin[e];k<witness.end[e];++k) {
                int f=witness.ordered[k].second;
                ++result.checked;
                int x=index[f/n],y=index[f%n];
                if(x<0 || y<0 || side(x)==side(y)) continue;
                const auto merit=std::tuple(int(witness.rejected(f)),cost[f]-cost[e],f,e);
                if(merit<key) {key=merit;slot=j;repl=f;}
            }
        }
        if(slot<0) {++result.dead;break;}
        int i=bad[slot],e=current[i];
        if(history) history->emplace_back(e,repl);
        current[i]=repl;
        edges[i]={repl/n,repl%n};
        ++result.swaps;
        if(witness.rejected(repl)) ++result.inserted_bad;
        else {bad[slot]=bad.back();bad.pop_back();}
    }
    result.remaining=bad.size();
    return result;
}
}

struct Box {
    int lx,rx,ly,ry;
    int x() const {return (lx+rx)/2;}
    int y() const {return (ly+ry)/2;}
};

using Edges=std::vector<std::pair<int,int>>;
struct Model {
    int n,m,budget,limit,width,used=0,extra_projection=0;
    const certified_mst::Clock::time_point stop=
        certified_mst::Clock::now()+std::chrono::milliseconds(1710);
    bool room() const {return certified_mst::Clock::now()<stop;}
    std::vector<int> sizes;
    std::vector<Box> pos;
    std::vector<float> cost,lower,upper;
    std::vector<unsigned char> hit;
    std::vector<std::pair<int,int>> inequalities;
    std::vector<std::pair<int,int>> safe_inequalities;
    const std::vector<std::pair<int,int>>& safeOrders() const {
        if constexpr(SWAP_MODE<0)return inequalities;
        else return safe_inequalities;
    }

    int edge(int a,int b) const {if(a>b) std::swap(a,b);return a*n+b;}
    float length(int a,int b) const {return cost[edge(a,b)];}
    void measure() {
        cost.resize(n*n);lower.resize(n*n);upper.resize(n*n);hit.resize(n*n);
        for(int a=0;a<n;++a) for(int b=a+1;b<n;++b) {
            const auto& p=pos[a];const auto& q=pos[b];
            auto norm=[](int x,int y) {return std::sqrt(double(1LL*x*x+1LL*y*y));};
            int k=edge(a,b);
            lower[k]=float(std::floor(norm(std::max({0,p.lx-q.rx,q.lx-p.rx}),
                                     std::max({0,p.ly-q.ry,q.ly-p.ry}))));
            upper[k]=float(std::floor(norm(std::max(p.rx-q.lx,q.rx-p.lx),
                                     std::max(p.ry-q.ly,q.ry-p.ly))));
            cost[k]=std::max(lower[k],std::min(upper[k],float(norm(p.x()-q.x(),p.y()-q.y()))));
        }
    }
    std::pair<double,Edges> mst(const std::vector<int>& group,bool export_edges) const {
        const int count=group.size();
        std::vector<float> key(count,std::numeric_limits<float>::infinity());
        std::vector<int> parent(count,-1);
        std::vector<bool> used(count,false);
        Edges result;
        if(export_edges) result.reserve(count-1);
        key[0]=0;
        double sum=0;
        for(int j=0;j<count;++j) {
            int at=-1;
            for(int i=0;i<count;++i) if(!used[i] && (at<0 || key[i]<key[at])) at=i;
            used[at]=true;sum+=key[at];
            if(j && export_edges) result.emplace_back(group[parent[at]],group[at]);
            for(int i=0;i<count;++i) if(!used[i]) {
                float z=length(group[at],group[i]);
                if(z<key[i]) key[i]=z,parent[i]=at;
            }
        }
        return {sum,std::move(result)};
    }
    std::vector<std::vector<int>> groups() const {
        std::vector<std::vector<int>> best;
        double value=std::numeric_limits<double>::infinity();
        for(int mode=0;mode<16;++mode) {
            std::vector<std::pair<std::uint64_t,int>> sorted;
            for(int j=0;j<n;++j) {
                int a=pos[j].x(),b=pos[j].y();
                if(mode&1) std::swap(a,b);
                if(mode&2) a=10000-a;
                if(mode&4) b=10000-b;
                sorted.emplace_back(hilbert_order_2d(a,b,14),j);
            }
            std::sort(sorted.begin(),sorted.end());
            std::vector<int> group_order(m);
            std::iota(group_order.begin(),group_order.end(),0);
            if(mode&8) std::stable_sort(group_order.begin(),group_order.end(),[&](int a,int b) {
                return sizes[a]>sizes[b];
            });
            std::vector<std::vector<int>> own(m);
            double total=0;
            int k=0;
            for(int g:group_order) {
                auto& row=own[g];
                for(int j=0;j<sizes[g];++j) row.push_back(sorted[k++].second);
                total+=mst(row,false).first;
            }
            if(total<value) value=total,best=std::move(own);
        }
        return best;
    }
    struct MemorizedCut {int id;std::vector<int> cities;Edges tree;};
    std::vector<MemorizedCut> cut_tape,qf_tape;
    int qf_small_end=0;
    int anchor_keep=0;
    std::vector<std::vector<int>> deferred;
    Edges query(const std::vector<int>& part,bool train,bool safe=true) {
        ++used;
        std::cout<<"? "<<part.size();
        for(int x:part) std::cout<<' '<<x;
        std::cout<<'\n'<<std::flush;
        const int l=part.size();
        Edges answer;
        for(int j=1,a,b;j<l;++j) {
            if(!(std::cin>>a>>b) || a<0 || b<0) std::exit(1);
            answer.emplace_back(a,b);
            if(train) hit[edge(a,b)]=1;
        }
#ifdef AHC045_ORDINAL
        if(train) {
            std::vector<std::vector<std::pair<int,int>>> branching(l);
            for(auto [a,b]:answer) {
                int i=std::find(part.begin(),part.end(),a)-part.begin();
                int j=std::find(part.begin(),part.end(),b)-part.begin();
                int k=edge(a,b);
                branching[i].emplace_back(j,k);branching[j].emplace_back(i,k);
            }
            for(int from=0;from<l;++from) {
                std::vector<int> path;
                auto visit=[&](auto&& self,int v,int p) -> void {
                    if(v>from && path.size()>1)
                        for(int e:path){
                            auto z=std::pair{edge(part[from],part[v]),e};
                            inequalities.push_back(z);
                            if constexpr(SWAP_MODE>=0)if(safe)safe_inequalities.push_back(z);
                        }
                    for(auto [u,e]:branching[v]) if(u!=p) {
                        path.push_back(e);self(self,u,v);path.pop_back();
                    }
                };
                visit(visit,from,-1);
            }
        }
#else
        (void)train;
#endif
        if constexpr(D2_REUSE>0)if(part.size()>=4)cut_tape.push_back({used,part,answer});
        if constexpr(QF_PACK||QF_TAIL||QF_CORE||QF_TAPE) if(l>=3)qf_tape.push_back({used,part,answer});
        return answer;
    }
    void calibrate() {
        for(int i=0;i<n*n;++i) if(hit[i]) cost[i]=std::max(lower[i],.87f*cost[i]);
#ifdef AHC045_ORDINAL
        std::sort(inequalities.begin(),inequalities.end());
        inequalities.erase(std::unique(inequalities.begin(),inequalities.end()),inequalities.end());
        if constexpr(SWAP_MODE>=0){
            std::sort(safe_inequalities.begin(),safe_inequalities.end());
            safe_inequalities.erase(std::unique(safe_inequalities.begin(),safe_inequalities.end()),safe_inequalities.end());
        }
        project_bounded_order(cost,lower,upper,inequalities,12);
#if AHC045_ARM == 1 || defined(LONG_PROJECTION)
        // Spending the same wall-time allowance on the old fit, same observations.
        // Stop on small residual, cap sweeps rather than intentionally waiting.
        for(int pass=0;pass<244 && room();++pass) {
            double max_violation=0;
            for(auto [a,b]:inequalities) max_violation=std::max(max_violation,double(cost[b])-cost[a]);
            if(max_violation<=.001) break;
            project_bounded_order(cost,lower,upper,inequalities,1);
            ++extra_projection;
        }
#endif
#endif
    }
    void fit(const std::vector<std::vector<int>>& group,std::vector<Edges>& known) {
        std::set<std::vector<int>> seen;
        std::vector<std::vector<int>> windows;
        for(int g=0;g<m;++g) {
            const auto& c=group[g];
            if(c.size()>=3 && int(c.size())<=limit && used<budget) known[g]=query(c,false);
            if(int(c.size())<=limit) continue;
            for(int v:c) {
                std::vector<int> near=c;
                std::partial_sort(near.begin(),near.begin()+limit,near.end(),[&](int a,int b) {
                    return std::pair(length(v,a),a)<std::pair(length(v,b),b);
                });
                near.resize(limit);
                std::sort(near.begin(),near.end());
                if(seen.insert(near).second) windows.push_back(std::move(near));
            }
        }
        std::vector<int> freq(n);
        while(used<budget && !windows.empty()) {
            int best=-1,idx=-1;
            for(int i=0;i<int(windows.size());++i) {
                int score=0;
                for(int v:windows[i]) score+=512/(1+freq[v]);
                if(score>best) best=score,idx=i;
            }
            for(int v:windows[idx]) ++freq[v];
            query(windows[idx],true);
            windows[idx]=std::move(windows.back());
            windows.pop_back();
        }
        calibrate();
    }
};

void latent(Model& model,std::vector<std::vector<std::array<int,2>>>* panel=nullptr,
            certified_mst::Clock::time_point cap=certified_mst::Clock::time_point::max(),
            std::vector<std::vector<std::array<int,2>>>* final_particles=nullptr) {
    const auto began=certified_mst::Clock::now();
    const int n=model.n;
    if(model.inequalities.empty())return;
    struct F{
        float val[2];
        __attribute__((always_inline)) inline float& operator[](int i){return val[i];}
    };
    assert(n>0&&n<=800);
    struct End{uint16_t a,b;float w;};
    std::vector<int> table(n*n,-1);
    std::vector<End> ends;
    std::vector<std::pair<int,int>> compare;
    compare.reserve(model.inequalities.size());
    std::vector<int> deg(n);
    F low[800],high[800],center[800];
    const float scale=1.0f/std::max(1,model.width);
    for(int i=0;i<n;++i){
        const auto a=model.pos[i];low[i]={a.lx*scale,a.ly*scale};high[i]={a.rx*scale,a.ry*scale};
        for(int k=0;k<2;++k)center[i][k]=(low[i][k]+high[i][k])*0.5f;
    }
    auto intern=[&](int code) {
        if(table[code]>=0)return table[code];
        int a=code/n,b=code%n;assert(a<b);
        table[code]=ends.size();
        ends.push_back({uint16_t(a),uint16_t(b),0.0f});
        return table[code];
    };
    for(auto [a,b]:model.inequalities){
        const int u=intern(a),v=intern(b);
        ++deg[ends[u].a];++deg[ends[u].b];++deg[ends[v].a];++deg[ends[v].b];
        compare.emplace_back(u,v);
    }
    std::vector<float> dist_mem(ends.size()),delta_mem(ends.size()),expect_mem(panel?0:n*n);
    auto *dist=dist_mem.data(),*delta=delta_mem.data(),*expect=expect_mem.data();
    F x[800],anchor[800],vel[800],square[800],force[800];
    float precision[800];
    for(int i=0;i<n;++i)precision[i]=(LATENT_REG/100.0f)*__builtin_sqrtf(float(deg[i]));
    std::vector<F> slope_mem(ends.size());auto* slope=slope_mem.data();
    const int ne=int(ends.size()),nc=int(compare.size());
    const auto* er=ends.data();const auto* cp=compare.data();
    std::vector<int> pairs;
    if(!panel){pairs.reserve(n*(n-1)/2);for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)pairs.push_back(i*n+j);}
    uint64_t state=0xa921a8a6931abf11ULL;
    auto random=[&](){
        state^=state<<13;state^=state>>7;state^=state<<17;
        return float((state>>40)&16777215)/16777216.0f;
    };
    int reps=0,steps=0;
    const int particles=panel?8:LATENT_PARTICLES;
    const int step_limit=panel?56:LATENT_STEPS;
    auto reserve=std::chrono::milliseconds(panel?0:120);
    const auto deadline=std::min(model.stop,cap);
    for(int j=0;j<particles;++j){
        if(certified_mst::Clock::now()+reserve>=deadline)break;
        for(int i=0;i<n;++i)for(int k=0;k<2;++k) {
            anchor[i][k]=LATENT_PRIOR ? low[i][k]+(high[i][k]-low[i][k])*random() : center[i][k];
            x[i][k]=anchor[i][k];
        }
        std::fill_n(vel,n,F{});std::fill_n(square,n,F{});
        int frame=0;
        for(int it=0;it<step_limit;++it){
            if(it%4==0&&certified_mst::Clock::now()+reserve>=deadline)break;
            ++frame;
            for(int e=0;e<ne;++e){
                auto [a,b,_]=er[e];
                float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                float d=__builtin_sqrtf(dx*dx+dy*dy+1e-10f);
                dist[e]=d;slope[e]={dx/d,dy/d};
            }
            std::fill_n(delta,ne,0.0f);
            for(int j=0;j<nc;++j){int large=cp[j].first,small=cp[j].second;
                float z=dist[small]-dist[large];
                if(z>0){delta[small]+=z;delta[large]-=z;}
            }
            std::fill_n(force,n,F{});
            for(int e=0;e<int(ends.size());++e) {
                auto [a,b,_]=er[e];
                for(int k=0;k<2;++k){
                    const float f=delta[e]*slope[e][k];
                    force[a][k]+=f;force[b][k]-=f;
                }
            }
            const float eta=0.021f*(1.0f-0.71f*it/step_limit);
            for(int i=0;i<n;++i)for(int k=0;k<2;++k){
                float span=high[i][k]-low[i][k];if(span<0.12f)span=0.12f;
                float f=force[i][k]+precision[i]*(x[i][k]-anchor[i][k])/(span*span);
                vel[i][k]=0.84f*vel[i][k]+0.16f*f;
                square[i][k]=0.96f*square[i][k]+0.04f*f*f;
                float u=x[i][k]-eta*vel[i][k]/(0.00001f+__builtin_sqrtf(square[i][k]));
                x[i][k]=u<low[i][k]?low[i][k]:u>high[i][k]?high[i][k]:u;
            }
        }
        if(frame<12)break;
        if(panel||final_particles){
            std::vector<std::array<int,2>> one(n);
            for(int i=0;i<n;++i){
                auto box=model.pos[i];
                one[i]={std::clamp(int(std::lround(x[i][0]*model.width)),box.lx,box.rx),
                        std::clamp(int(std::lround(x[i][1]*model.width)),box.ly,box.ry)};
            }
            (panel?panel:final_particles)->push_back(std::move(one));
        }
        if constexpr(LATENT_FULL) if(!panel){
            for(int key:pairs){
                int a=key/n,b=key%n;float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                expect[key]+=__builtin_sqrtf(dx*dx+dy*dy);
            }
        }
        steps+=frame;++reps;
    }
    if(!reps||panel)return;
    const float ratio=LATENT_BLEND/100.0f;
    const float mul=model.width/float(reps);
    for(int key:pairs) {
        auto val=model.cost[key]*(1-ratio)+expect[key]*ratio*mul;
        model.cost[key]=std::clamp(val,model.lower[key],model.upper[key]);
    }
    project_bounded_order(model.cost,model.lower,model.upper,model.inequalities,6);
#ifdef AHC045_DIAGNOSTIC
    std::cerr<<"LATENT "<<reps<<' '<<steps<<' '<<ends.size()<<' '<<compare.size()<<' '
        <<std::chrono::duration_cast<std::chrono::microseconds>(certified_mst::Clock::now()-began).count()<<'\n';
#endif
}

#include <algorithm>
#include <array>
#include <cstdint>
#include <tuple>
#include <vector>
namespace multi_cut045 {
constexpr int LIM=15;
struct Edge {int a,b,w; bool operator<(const Edge& y)const{return std::tie(w,a,b)<std::tie(y.w,y.a,y.b);}};
struct Local {
    int l=0,k=0;
    std::array<std::pair<int,int>,LIM> cut{};
    std::array<unsigned,LIM> side{};
};
using Matrix=std::array<int,LIM*LIM>;
struct Reply {
    std::array<Edge,LIM-1> tree{};
    std::array<unsigned char,LIM*LIM> kept{};
    uint64_t code=0;
};
inline Reply predict(const Matrix& w,int l) {
    Reply r;
    uint64_t state=1469598103934665603ULL;
    std::array<int,LIM> key,par;
    key.fill(INT32_MAX);par.fill(-1);
    unsigned used=0;
    key[0]=-1;
    for(int i=0;i<l;++i){
        int best=-1;
        for(int j=0;j<l;++j)if(!(used>>j&1U)&&(best<0||key[j]<key[best]))best=j;
        used|=1U<<best;
        if(i){
            int a=std::min(best,par[best]),b=std::max(best,par[best]);
            r.tree[i-1]={a,b,w[a*LIM+b]};
            r.kept[a*LIM+b]=1;
        }
        for(int j=0;j<l;++j)if(!(used>>j&1U)){
            int a=std::min(j,best),b=std::max(j,best);
            int k=(w[a*LIM+b]<<8)+(a*LIM+b);
            if(k<key[j]){key[j]=k;par[j]=best;}
        }
    }
    for(int a=0;a<l;++a)for(int b=a+1;b<l;++b)if(r.kept[a*LIM+b])
        state=(state^uint64_t(a*LIM+b+1))*1099511628211ULL;
    r.code=state;
    return r;
}
struct Benefit {
    int joint=0,independent=0,refuted=0;
    std::array<int,LIM> gain{};
};
template<bool joint_eval=true>
inline Benefit value(const Local& c,const Matrix& d,const Reply& r,unsigned eligible) {
    Benefit z;
    unsigned active=0;
    int base=0;
    for(int k=0;k<c.k;++k)if(eligible>>k&1U) {
        auto [a,b]=c.cut[k];
        if(r.kept[a*LIM+b])continue;
        active|=1U<<k;
        int x=d[a*LIM+b],best=x;
        for(int j=0;j<c.l-1;++j){
            const auto e=r.tree[j];
            if((c.side[e.a]^c.side[e.b])>>k&1U)best=std::min(best,e.w);
        }
        z.gain[k]=x-best;
        z.independent+=z.gain[k];
        ++z.refuted;
        base+=x;
    }
    if constexpr(!joint_eval)return z;
    if(!active)return z;
    std::array<unsigned,LIM> tag{};
    std::array<int,LIM> comp{},parent{};
    int n=0;
    for(int i=0;i<c.l;++i){
        unsigned id=c.side[i]&active;
        int j=0;while(j<n&&tag[j]!=id)++j;
        if(j==n){tag[n]=id;parent[n]=n;++n;}
        comp[i]=j;
    }
    auto root=[&](int x){while(parent[x]!=x){parent[x]=parent[parent[x]];x=parent[x];}return x;};
    std::array<Edge,2*LIM-2> edges;
    int k=0;
    for(int i=0;i<c.l-1;++i){auto e=r.tree[i];if(comp[e.a]!=comp[e.b])edges[k++]=e;}
    for(int i=0;i<c.k;++i)if(active>>i&1U){
        auto [u,v]=c.cut[i];edges[k++]={u,v,d[u*LIM+v]};
    }
    std::sort(edges.begin(),edges.begin()+k);
    int weight=0,left=n-1;
    for(int i=0;i<k&&left;++i){
        auto e=edges[i];int u=root(comp[e.a]),v=root(comp[e.b]);
        if(u==v)continue;
        parent[u]=v;weight+=e.w;--left;
    }
    z.joint=base-weight;
    return z;
}
}

using CutClock=certified_mst::Clock;
namespace anchored045 {
static std::vector<std::vector<int>> mix_queries(Model&,
   const std::vector<std::vector<int>>&,const std::vector<Edges>&,
   const std::vector<std::vector<std::array<int,2>>>&,certified_mst::Clock::time_point,int);
}
struct Adaptive045 {
    using Positions=std::vector<std::array<int,2>>;
    struct TreeEdge {int a,b,child;};
    struct Window {
        std::vector<int> city;
        std::vector<int> cuts;
        std::array<float,multi_cut045::LIM> importance{},p_reject{};
        float entropy=0,gain=0,refutations=0,denom=0,prescreen=0;
        int tested=0;
    };
    Model& m;
    const std::vector<std::vector<int>>& group;
    std::vector<Edges>& known;
    std::vector<std::vector<int>> windows;
    std::vector<int> freq,tin,tout,tree_key;
    std::vector<TreeEdge> tree;
    std::vector<unsigned char> covered;
    std::vector<float> survival;
    std::set<std::vector<int>> seen;
    std::map<std::vector<int>,float> motif;
    int prefix=0,pool_size=0,measured=0,samples=0,bundles=0,chosen=0,navigated=0,tail_q=0;
    int64_t fixed_nodes=0;
    double picked=0,ebefore=0;
    explicit Adaptive045(Model& m,const std::vector<std::vector<int>>& g,std::vector<Edges>& k)
      :m(m),group(g),known(k),freq(m.n),tin(m.n),tout(m.n),tree_key(m.n*m.n,-1){}
    bool add(std::vector<int> c){
        std::sort(c.begin(),c.end());c.erase(std::unique(c.begin(),c.end()),c.end());
        if(c.size()<2||int(c.size())>m.limit||!seen.insert(c).second)return false;
        windows.push_back(std::move(c));return true;
    }
    int coverage(const std::vector<int>& c)const {
        int q=0;for(int v:c)q+=512/(1+freq[v]);return q;
    }
    void oldStep(){
        int idx=0;
        for(int i=1;i<int(windows.size());++i)if(coverage(windows[i])>coverage(windows[idx]))idx=i;
        for(int u:windows[idx])++freq[u];
        m.query(windows[idx],true);
        windows[idx]=std::move(windows.back());windows.pop_back();
    }
    void initial(){
        if constexpr(!QF_PACK){
            m.qf_small_end=m.used;
            for(int g=0;g<m.m;++g)m.qf_small_end+=known[g].empty()&&3<=group[g].size()&&int(group[g].size())<=m.limit;
            assert(m.qf_small_end<=m.budget);
        }
        for(int g=0;g<m.m;++g){
            auto& c=group[g];
            if(c.size()>=3&&int(c.size())<=m.limit&&m.used<m.budget&&known[g].empty())known[g]=m.query(c,false);
            if(int(c.size())<=m.limit)continue;
            for(int v:c){
                auto near=c;
                std::partial_sort(near.begin(),near.begin()+m.limit,near.end(),[&](int a,int b){
                    return std::pair{m.length(v,a),a}<std::pair{m.length(v,b),b};
                });
                near.resize(m.limit);add(std::move(near));
            }
        }
    }
    void rootTrees(){
        tree.clear();std::fill(tree_key.begin(),tree_key.end(),-1);
        std::vector<std::vector<int>> adj(m.n);
        certified_mst::WitnessIndex ind(m.n,m.safeOrders());
        for(int g=0;g<m.m;++g){
            if(int(group[g].size())<=m.limit)continue;
            auto out=m.mst(group[g],true).second;
            certified_mst::repair(m.n,group[g],out,m.cost,ind,std::min(m.stop,CutClock::now()+std::chrono::milliseconds(8)));
            for(auto[a,b]:out){adj[a].push_back(b);adj[b].push_back(a);}
        }
        int tick=0;
        auto go=[&](auto&& self,int u,int p)->void{
            tin[u]=tick++;
            for(int v:adj[u])if(v!=p){
                const int e=tree.size(),a=std::min(u,v),b=std::max(u,v);
                tree.push_back({a,b,v});
                tree_key[m.edge(u,v)]=e;
                self(self,v,u);
            }
            tout[u]=tick;
        };
        for(int g=0;g<m.m;++g)if(int(group[g].size())>m.limit)go(go,group[g][0],-1);
        covered.resize(tree.size());survival.assign(tree.size(),0.0f);
        for(int i=0;i<int(tree.size());++i)covered[i]=ind.rejected(m.edge(tree[i].a,tree[i].b));
    }
    void extras(CutClock::time_point stop){
        std::vector<int> ids(m.n);
        for(int g=0;g<m.m;++g)for(int v:group[g])ids[v]=g;
        for(int i=0;i<int(tree.size())&&CutClock::now()<stop;++i){
            auto e=tree[i];
            if(covered[i])continue;
            const auto& c=group[ids[e.a]];
            std::vector<int> row;
            for(int v:c)if(v!=e.a&&v!=e.b)row.push_back(v);
            int span=std::min(int(row.size()),m.limit+2);
            auto merit=[&](int v){return std::tuple(std::min(m.length(e.a,v),m.length(e.b,v)),
                            std::max(m.length(e.a,v),m.length(e.b,v)),v);};
            std::partial_sort(row.begin(),row.begin()+span,row.end(),[&](int a,int b){return merit(a)<merit(b);});
            row.resize(span);
            std::vector<int> q{e.a,e.b};
            for(int j=0;j<m.limit-2;++j)q.push_back(row[j]);
            add(q);
            if(m.limit>=4&&i%2==0&&int(row.size())>=m.limit-1){
                q.back()=row[m.limit-2];add(std::move(q));
            }
        }
    }
    int addBundles(const std::vector<Positions>& panel,CutClock::time_point cap){
        struct Path{
            std::vector<int> nodes;
            int group=-1,target=-1;
            float risk=0;
        };
        std::vector<Path> paths;
        std::vector<int> which(m.n),index(m.n);
        for(int g=0;g<m.m;++g)for(int i=0;i<int(group[g].size());++i){
            int v=group[g][i];which[v]=g;index[v]=i;
        }
        std::vector<std::vector<int>> edges(m.m);
        for(int i=0;i<int(tree.size());++i)if(!covered[i])edges[which[tree[i].a]].push_back(i);
        for(auto& sample:panel){
            for(int g=0;g<m.m&&CutClock::now()<cap;++g){
                auto& ids=group[g];
                int n=ids.size();
                if(n<=m.limit||edges[g].empty())continue;
                std::vector<uint64_t> key(n,UINT64_MAX);
                std::vector<int> parent(n,-1),weight(n),depth(n);
                std::vector<unsigned char> vis(n);
                key[0]=0;
                auto dist=[&](int x,int y){
                    auto a=sample[x],b=sample[y];
                    const int dx=a[0]-b[0],dy=a[1]-b[1];
                    return int(std::sqrt(double(dx*dx+dy*dy)));
                };
                for(int i=0;i<n;++i){
                    int v=-1;
                    for(int j=0;j<n;++j)if(!vis[j]&&(v<0||key[j]<key[v]))v=j;
                    vis[v]=1;
                    if(parent[v]>=0){
                        depth[v]=depth[parent[v]]+1;
                        weight[v]=dist(ids[v],ids[parent[v]]);
                    }
                    for(int u=0;u<n;++u)if(!vis[u]){
                        const uint64_t k=(uint64_t(dist(ids[u],ids[v]))<<20)+m.edge(ids[u],ids[v]);
                        if(k<key[u])key[u]=k,parent[u]=v;
                    }
                }
                for(int t:edges[g]){
                    auto e=tree[t];
                    int a=index[e.a],b=index[e.b];
                    if(parent[a]==b||parent[b]==a)continue;
                    std::vector<int> list;
                    int worst=0;
                    while(a!=b&&int(list.size())<m.limit){
                        if(depth[b]>depth[a])std::swap(a,b);
                        list.push_back(ids[a]);
                        worst=std::max(worst,weight[a]);
                        a=parent[a];
                    }
                    if(a!=b||int(list.size())>=m.limit)continue;
                    list.push_back(ids[a]);
                    assert(list.size()>=3);
                    std::sort(list.begin(),list.end());
                    int loss=dist(e.a,e.b)-worst;
                    assert(loss>=0);
                    paths.push_back({std::move(list),g,t,float(loss)+0.045f*m.width});
                }
            }
            if(CutClock::now()>=cap)break;
        }
        auto merit=[](const auto& z){return z.risk/std::sqrt(float(z.nodes.size()));};
        std::stable_sort(paths.begin(),paths.end(),[&](auto& a,auto& b){return merit(a)>merit(b);});
        // Uneven multiplicity comes from repeated support across particles.
        // Cap the catalogue to keep the feature cost independent of N^2.
        if(paths.size()>3600)paths.resize(3600);
        std::vector<std::vector<int>> around(m.n);
        for(int i=0;i<int(paths.size());++i)for(int v:paths[i].nodes)around[v].push_back(i);
        auto fill=[&](std::vector<int> q,int g){
            if(int(q.size())<m.limit){
                std::vector<std::pair<float,int>> rest;
                for(int u:group[g])if(!std::binary_search(q.begin(),q.end(),u)){
                    float best=std::numeric_limits<float>::infinity();
                    for(int v:q)best=std::min(best,m.length(u,v));
                    rest.emplace_back(best,u);
                }
                int need=m.limit-q.size();
                std::partial_sort(rest.begin(),rest.begin()+need,rest.end());
                for(int i=0;i<need;++i)q.push_back(rest[i].second);
                std::sort(q.begin(),q.end());
            }
            return q;
        };
        auto save=[&](std::vector<int> q,int g,float risk) {
            auto c=fill(std::move(q),g);
            auto [p,b]=motif.try_emplace(c,risk);
            if(!b)p->second=std::max(p->second,risk);
            return int(add(std::move(c)));
        };
        std::vector<int> visited(paths.size(),-1);
        int count=0;
        for(int i=0;i<int(paths.size())&&i<1300&&CutClock::now()<cap;++i){
            auto& p=paths[i];
            if constexpr(ADAPT_BUNDLE!=2)count+=save(p.nodes,p.group,p.risk);
            if(int(p.nodes.size())>=m.limit)continue;
            int j=-1;float best=0;
            for(int u:p.nodes)for(int k:around[u]){
                if(visited[k]==i)continue;
                visited[k]=i;
                auto& q=paths[k];
                if(q.target==p.target)continue;
                int sz=0;
                for(int v:q.nodes)sz+=!std::binary_search(p.nodes.begin(),p.nodes.end(),v);
                if(int(p.nodes.size())+sz>m.limit)continue;
                float rank=q.risk/(1+0.5f*sz);
                if(rank>best){j=k;best=rank;}
            }
            if(j>=0){
                std::vector<int> q;
                std::set_union(p.nodes.begin(),p.nodes.end(),paths[j].nodes.begin(),paths[j].nodes.end(),std::back_inserter(q));
                count+=save(std::move(q),p.group,p.risk+paths[j].risk);
            }
        }
        return count;
    }

    multi_cut045::Local shape(Window& w)const{
        multi_cut045::Local o; o.l=w.city.size();
        w.cuts.clear();
        for(int a=0;a<o.l;++a)for(int b=a+1;b<o.l;++b){
            int t=tree_key[m.edge(w.city[a],w.city[b])];
            if(t<0)continue;
            int id=o.k++;o.cut[id]={a,b};w.cuts.push_back(t);
            int child=tree[t].child;
            for(int k=0;k<o.l;++k){
                int u=tin[w.city[k]];if(tin[child]<=u&&u<tout[child])o.side[k]|=1U<<id;
            }
        }
        assert(o.k<o.l);
        return o;
    }
    float potential(Window& w)const{
        shape(w);
        float score=0;
        for(int t:w.cuts)if(!covered[t]){
            auto v=tree[t];int e=m.edge(v.a,v.b);
            score+=0.22f*(m.upper[e]-m.lower[e])+0.35f*m.cost[e];
        }
        if constexpr(ADAPT_BUNDLE>0)if(auto it=motif.find(w.city);it!=motif.end())score+=0.35f*it->second;
        return score+0.12f*m.width*coverage(w.city)/(512.0f*w.city.size());
    }
    void evaluate(Window& w,const std::vector<Positions>& panel) const {
        const auto o=shape(w);
        unsigned eligible=0;
        for(int i=0;i<o.k;++i)if(!covered[w.cuts[i]])eligible|=1U<<i;
        std::array<uint64_t,16> hashes{};
        int nr=0;
        for(auto& s:panel){
            multi_cut045::Matrix d{};
            for(int i=0;i<o.l;++i)for(int j=i+1;j<o.l;++j){
                auto a=s[w.city[i]],b=s[w.city[j]];
                auto dx=a[0]-b[0],dy=a[1]-b[1];
                d[i*multi_cut045::LIM+j]=int(std::sqrt(double(dx*dx+dy*dy)));
            }
            auto r=multi_cut045::predict(d,o.l);
            auto v=multi_cut045::value<(ADAPT_MODE!=2)>(o,d,r,eligible);
            for(int i=0;i<o.k;++i)if((eligible>>i&1U)&&!r.kept[o.cut[i].first*multi_cut045::LIM+o.cut[i].second]){
                w.importance[i]+=v.gain[i]+0.0125f*m.width;
                ++w.p_reject[i];
            }
            w.gain+=(ADAPT_MODE==2?v.independent:v.joint)+0.0125f*m.width*v.refuted;
            w.refutations+=v.refuted;
            for(int i=0;i<nr;++i)w.entropy+=r.code!=hashes[i];
            hashes[nr++]=r.code;
        }
        for(int i=0;i<o.k;++i){w.denom+=w.importance[i];w.p_reject[i]/=nr;}
        w.gain/=nr;w.refutations/=nr;
        w.entropy/=std::max(1,(nr-1)*nr/2);
        w.tested=nr;
    }
    void update(const Window& win,const Edges& response,std::vector<int>* changed=nullptr){
        for(int i=0;i<int(win.cuts.size());++i){
            int t=win.cuts[i];
            if(covered[t])continue;
            auto e=tree[t];
            if(std::find(response.begin(),response.end(),std::pair{e.a,e.b})==response.end()) {
                covered[t]=1;++navigated;if(changed)changed->push_back(t);
            }else if constexpr(ADAPT_SURVIVE>0){
                if(win.p_reject[i]>0){survival[t]+=win.p_reject[i];if(changed)changed->push_back(t);}
            }
        }
    }
    float utility(const Window& w)const{
        const float f=coverage(w.city)/(512.0f*w.city.size());
        if constexpr(ADAPT_MODE==0)return f;
        float lifted=0;
        if(w.tested){
            float keep=0;
            for(int i=0;i<int(w.cuts.size());++i)if(!covered[w.cuts[i]]){
                if constexpr(ADAPT_SURVIVE>0)keep+=w.importance[i]/(1+0.01f*ADAPT_SURVIVE*survival[w.cuts[i]]);
                else keep+=w.importance[i];
            }
            const float alive=w.denom>0?keep/w.denom:0;
            if constexpr(ADAPT_MODE==1)lifted=w.entropy*0.09f*m.width*f;
            else lifted=w.gain*alive + (ADAPT_MODE==4?0.08f:0.026f)*w.entropy*m.width*f;
        }
        return lifted+0.035f*m.width*f;
    }
    void run(){
        initial();
        int to=std::min(m.budget,m.used+int(windows.size()));
        int warm=m.used+(to-m.used)*ADAPT_PREFIX/100;
        while(m.used<warm&&!windows.empty())oldStep();
        prefix=m.used;
        if(m.used>=m.budget||windows.empty()){m.calibrate();return;}
        const auto began=CutClock::now();
        auto final_cutoff=std::min(m.stop-std::chrono::milliseconds(ADAPT_RESERVE),
                              began+std::chrono::milliseconds(ADAPT_MS));
        auto cutoff=ADAPT_REFRESH?std::min(final_cutoff,began+std::chrono::milliseconds(ADAPT_MS*2/3)):final_cutoff;
        if(CutClock::now()>=cutoff){
            while(m.used<m.budget&&!windows.empty())oldStep();
            m.calibrate();return;
        }
        auto previous=m.cost;
        m.calibrate();rootTrees();
        if constexpr(ADAPT_POOL)extras(std::min(cutoff,CutClock::now()+std::chrono::milliseconds(42)));
        std::vector<Positions> panel;
        if constexpr(ADAPT_MODE>0 || ADAPT_BUNDLE>0){
            latent(m,&panel,std::min(cutoff,CutClock::now()+std::chrono::milliseconds(ADAPT_MS/3)));
            samples=panel.size();
            if constexpr(ADAPT_BUNDLE>0)
               bundles=addBundles(panel,std::min(cutoff,CutClock::now()+std::chrono::milliseconds(ADAPT_MS/3)));
        }
        std::vector<Window> choices;
        choices.reserve(windows.size());
        for(auto& w:windows){
            Window q; q.city=std::move(w);q.prescreen=potential(q);
            choices.push_back(std::move(q));
        }
        pool_size=choices.size();
        if constexpr(ADAPT_MODE>0){
            int cap=std::min(int(choices.size()),std::max(96,(m.budget-m.used)*ADAPT_SHORTLIST));
            std::vector<int> ix(choices.size());std::iota(ix.begin(),ix.end(),0);
            std::partial_sort(ix.begin(),ix.begin()+cap,ix.end(),[&](int a,int b){
                return std::pair{-choices[a].prescreen,a}<std::pair{-choices[b].prescreen,b};
            });
            if(samples>=2)for(int i=0;i<cap&&CutClock::now()<cutoff;++i){
               auto& q=choices[ix[i]];evaluate(q,panel);++measured;
               fixed_nodes+=int64_t(q.city.size())*q.city.size()*samples;
            }
        }
        if constexpr(ADAPT_REFRESH)m.cost=previous;
        else m.cost=std::move(previous);
        int final_limit=ADAPT_EQUAL?to:m.budget;
        const int count=choices.size();
        std::vector<int> active(count);
        std::iota(active.begin(),active.end(),0);
        std::vector<std::vector<int>> by_city(m.n),by_cut(tree.size());
        std::vector<unsigned char> dead(count);
        std::vector<float> cache(count);
        std::vector<int> stamp(count,-1),dirty,changed;
        int64_t fast_ns=0,slow_ns=0;
        const auto stage_begin=CutClock::now();
        for(int i=0;i<count;++i)if constexpr(ADAPT_CACHE||ADAPT_COMPARE){
            for(int u:choices[i].city)by_city[u].push_back(i);
            if(choices[i].tested)for(int e:choices[i].cuts)by_cut[e].push_back(i);
            cache[i]=utility(choices[i]);
        }
        if constexpr(ADAPT_COMPARE)
            fast_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(CutClock::now()-stage_begin).count();
        const int pivot=std::clamp((final_limit-m.used)/3,24,58);
        int second_size=0,second_measured=0,second_overlap=0;
        std::vector<std::vector<int>> exchange_q;
        bool exchange_generated=false;
        int exchange_sent=0;
        while(m.used<final_limit&&!active.empty()){
            if constexpr(ANCHOR_MODE>=7)if(m.limit>=4&&m.limit<=8&&m.m>=20&&!tree.empty()&&final_limit-m.used<=6){
                // Capture real, useful original windows, never dummy questions.
                std::vector<int> pending=active;
                const int want=final_limit-m.used;
                std::stable_sort(pending.begin(),pending.end(),[&](int a,int b){
                    return std::pair(-utility(choices[a]),a)<std::pair(-utility(choices[b]),b);
                });
                std::set<std::vector<int>> already;
                for(const auto& r:m.qf_tape){
                    auto c=r.cities;std::sort(c.begin(),c.end());already.insert(std::move(c));
                }
                for(int q:pending){
                    const auto& win=choices[q];
                    if(!already.insert(win.city).second)continue;
                    m.deferred.push_back(win.city);
                    if(int(m.deferred.size())==want)break;
                }
                if(int(m.deferred.size())==want){
#ifdef ANCHOR_AUDIT
                    std::cerr<<"ANCHORDEBT "<<m.used<<' '<<want<<'\n';
#endif
                    m.anchor_keep=36;
                    break;
                }
                m.deferred.clear();
            }
            if constexpr(4<=ANCHOR_MODE&&ANCHOR_MODE<7)if(m.limit<=8&&m.m>1&&final_limit-m.used<=16){
                if(!exchange_generated){
                    exchange_generated=true;
                    auto finish=std::min(m.stop-std::chrono::milliseconds(360),
                                         CutClock::now()+std::chrono::milliseconds(16));
                    if(CutClock::now()+std::chrono::milliseconds(7)<finish){
                        auto T=known;
                        std::vector<int> owners(m.n);
                        for(int h=0;h<m.m;++h)for(int u:group[h])owners[u]=h;
                        for(auto [a,b,c]:tree)T[owners[a]].emplace_back(a,b);
                        assert(T.size()==group.size());
                        exchange_q=anchored045::mix_queries(m,group,T,panel,finish,std::min(12,final_limit-m.used));
                    }
                }
                if constexpr(ANCHOR_MODE!=5)if(exchange_sent<int(exchange_q.size())){
                    Window c;c.city=exchange_q[exchange_sent++];
                    shape(c);
                    auto ret=m.query(c.city,true);
                    ++tail_q;
#ifdef ANCHOR_AUDIT
                    std::cerr<<"ANCHORACTIVE "<<m.used<<' '<<c.city.size();
                    for(int v:c.city)std::cerr<<' '<<v;
                    std::cerr<<'\n';
#endif
                    changed.clear();update(c,ret,&changed);
                    for(int u:c.city)++freq[u];
                    if constexpr(ADAPT_CACHE){
                        dirty.clear();
                        auto notify=[&](int k){
                            if(!dead[k]&&stamp[k]!=tail_q){stamp[k]=tail_q;dirty.push_back(k);}
                        };
                        for(int u:c.city)for(int j:by_city[u])notify(j);
                        for(int e:changed)for(int j:by_cut[e])notify(j);
                        for(int j:dirty)cache[j]=utility(choices[j]);
                    }
                    continue;
                }
            }
            if constexpr(ADAPT_REFRESH>0){
                if(tail_q==pivot&&m.used+12<final_limit&&CutClock::now()+std::chrono::milliseconds(28)<final_cutoff){
                    m.calibrate();
                    std::vector<Positions> next;
                    latent(m,&next,std::min(final_cutoff,CutClock::now()+std::chrono::milliseconds(48)));
                    if(next.size()>=2){
                        std::map<std::pair<int,int>,float> prev;
                        for(int i=0;i<int(tree.size());++i)prev[{tree[i].a,tree[i].b}]=survival[i];
                        rootTrees();
                        for(int i=0;i<int(tree.size());++i){
                            auto p=prev.find({tree[i].a,tree[i].b});
                            if(p!=prev.end()){survival[i]=p->second;++second_overlap;}
                        }
                        second_size=tree.size();
                        for(int id:active){
                            Window q;q.city=std::move(choices[id].city);q.prescreen=potential(q);
                            choices[id]=std::move(q);
                        }
                        auto ix=active;
                        int cap=std::min(int(ix.size()),std::max(72,(final_limit-m.used)*ADAPT_SHORTLIST));
                        std::partial_sort(ix.begin(),ix.begin()+cap,ix.end(),[&](int a,int b){
                            return std::pair{-choices[a].prescreen,a}<std::pair{-choices[b].prescreen,b};
                        });
                        for(int i=0;i<cap&&CutClock::now()<final_cutoff;++i){
                            auto& c=choices[ix[i]];evaluate(c,next);++second_measured;
                            fixed_nodes+=int64_t(c.city.size())*c.city.size()*next.size();
                        }
                        if constexpr(ADAPT_CACHE||ADAPT_COMPARE){
                            by_cut.assign(tree.size(),{});
                            for(int id:active){
                                if(choices[id].tested)for(int e:choices[id].cuts)by_cut[e].push_back(id);
                                cache[id]=utility(choices[id]);
                            }
                        }
                    }
                    m.cost=previous;
                }
            }
            auto choose=[&](bool fast){
                int i=0;float best=std::numeric_limits<float>::lowest();
                for(int j=0;j<int(active.size());++j){
                    int id=active[j];
                    float v=fast?cache[id]:utility(choices[id]);
                    if(v>best)i=j,best=v;
                }
                return i;
            };
            int i=-1;
            if constexpr(ADAPT_COMPARE){
                auto x=CutClock::now();int f=choose(true);auto y=CutClock::now();
                int g=choose(false);auto z=CutClock::now();
                assert(f==g);
                fast_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(y-x).count();
                slow_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(z-y).count();
                i=f;
            }else i=choose(ADAPT_CACHE);
            int id=active[i]; auto& c=choices[id];
            picked+=utility(c);
            ebefore+=c.refutations;
            chosen+=c.tested>0;
            auto ret=m.query(c.city,true);
            ++tail_q;
            changed.clear();
            update(c,ret,&changed);
            for(int u:c.city)++freq[u];
            dead[id]=1;
            active[i]=active.back();active.pop_back();
            if constexpr(ADAPT_CACHE||ADAPT_COMPARE){
                auto x=CutClock::now();
                dirty.clear();
                auto notify=[&](int k){
                    if(!dead[k]&&stamp[k]!=tail_q){stamp[k]=tail_q;dirty.push_back(k);}
                };
                for(int u:c.city)for(int j:by_city[u])notify(j);
                for(int e:changed)for(int j:by_cut[e])notify(j);
                for(int j:dirty)cache[j]=utility(choices[j]);
                if constexpr(ADAPT_COMPARE)fast_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(CutClock::now()-x).count();
            }
        }
        if constexpr(ADAPT_COMPARE)
          std::cerr<<"CACHE045 "<<tail_q<<' '<<slow_ns<<' '<<fast_ns<<'\n';
        m.calibrate();
#ifdef AHC045_DIAGNOSTIC
        std::cerr<<"MULTICUT "<<prefix<<' '<<pool_size<<' '<<measured<<' '<<samples<<' '<<chosen<<' '<<navigated<<' '<<tail_q<<' '
                  <<fixed_nodes<<' '<<int(picked)<<' '<<ebefore<<' '<<to<<' '<<bundles<<' '<<second_size<<' '<<second_overlap<<' '<<second_measured<<'\n';
#endif
    }
};

// Remove one vertex from a known MST, contract unchanged fragments, then add
// the incoming vertex with all spokes. Two exact graphic-matroid updates.
// Public rectangle inputs and incumbent's estimated weights only.
namespace initial_construction045 {
using G=std::vector<std::vector<int>>;
using Clock=certified_mst::Clock;
inline int64_t projection(const Box& x,int d){
    static constexpr int ax[]{1,0,1,1,2,2,1,1},ay[]{0,1,1,-1,1,-1,2,-2};
    return ax[d]*int64_t(x.x())+ay[d]*int64_t(x.y());
}
inline double dense_mst(const std::vector<float>& w,int n,std::span<const int> ids){
    auto K=int(ids.size());
    assert(K>=1&&K<=800);
    if(K==1)return 0;
    if(K==2)return w[ids[0]*n+ids[1]];
    if(K==3){
        double a=w[ids[0]*n+ids[1]],b=w[ids[1]*n+ids[2]],c=w[ids[0]*n+ids[2]];
        return a+b+c-std::max({a,b,c});
    }
    float ks[800];unsigned char used[800];
    std::fill_n(ks,K,1e20f);std::fill_n(used,K,0);ks[0]=0;
    double sum=0;
    for(int a=0;a<K;++a){
        int here=-1;
        for(int b=0;b<K;++b)if(!used[b]&&(here<0||ks[b]<ks[here]))here=b;
        sum+=ks[here];used[here]=1;
        auto* row=w.data()+n*ids[here];
        for(int b=0;b<K;++b)if(!used[b]&&row[ids[b]]<ks[b])ks[b]=row[ids[b]];
    }
    return sum;
}
// Divisive spatial family; quota order and orientation diversify the whole build,
// rather than changing only the order of incumbent contiguous Hilbert buckets.
inline double alternative_build(const Model& m,const std::vector<float>& w,G& g,Clock::time_point stop){
    auto total=[&](const G& C){double s=0;for(auto& x:C)s+=dense_mst(w,m.n,x);return s;};
    const double old=total(g);double best=old;
    std::uint64_t gen=0x81f7ad3a7ce55b2aULL;
    auto draw=[&](unsigned n){gen^=gen<<13;gen^=gen>>7;gen^=gen<<17;return unsigned((gen>>1)%n);};
    std::vector<int> all(m.n),slots(m.m);
    std::vector<int> solitary,pair_slots;
    std::vector<float> regret;
    struct PairEdge{float c;int a,b;};
    std::vector<PairEdge> pair_pool;
    if constexpr(IR_GLOBAL>0){
        for(int i=0;i<m.m;++i){
            if(m.sizes[i]==1)solitary.push_back(i);
            if(m.sizes[i]==2)pair_slots.push_back(i);
        }
        regret.resize(m.n);
        for(int u=0;u<m.n;++u){
            std::array<std::pair<float,int>,5> first;
            first.fill({1e20f,-1});
            for(int v=0;v<m.n;++v)if(v!=u){
                std::pair<float,int> z={w[u*m.n+v],v};
                if(z>=first.back())continue;
                for(auto& e:first)if(z<e)std::swap(z,e);
            }
            regret[u]=0.75f*first[0].first+0.25f*first[1].first;
            if constexpr(IR_GLOBAL>=2)
                for(auto [e,v]:first)if(v>=0)pair_pool.push_back({e,u,v});
        }
        if constexpr(IR_GLOBAL>=2){
            std::sort(pair_pool.begin(),pair_pool.end(),[](auto a,auto b){
                return std::tuple{a.c,a.a,a.b}<std::tuple{b.c,b.a,b.b};
            });
        }
    }
    int done=0;
    for(int mode=0;mode<IR_BUILD_TRIALS&&(IR_FIXED||Clock::now()<stop);++mode){
        all.resize(m.n);slots.resize(m.m);
        std::iota(all.begin(),all.end(),0);std::iota(slots.begin(),slots.end(),0);
        if(m.m>1&&mode%5==0)std::stable_sort(slots.begin(),slots.end(),[&](int a,int b){return m.sizes[a]<m.sizes[b];});
        else if(m.m>1&&mode%5==1)std::stable_sort(slots.begin(),slots.end(),[&](int a,int b){return m.sizes[a]>m.sizes[b];});
        else if(m.m>1)for(int j=m.m;j>1;--j)std::swap(slots[j-1],slots[draw(j)]);
        G next(m.m);
        if constexpr(IR_GLOBAL>0)if(mode%3!=0){
            std::vector<unsigned char> fixed_city(m.n),fixed_slot(m.m);
            // Prefill singleton quota using an isolation score and solve other
            // capacity slots spatially on the residual population. Some builds
            // leave all slots to the earlier hierarchical parent instead.
            if(!solitary.empty()){
                std::vector<std::pair<float,int>> D;
                for(int i:all){
                    const float offset=(int(draw(2048))-1024)*(mode%4)*m.width/30720.0f;
                    D.emplace_back(regret[i]+offset,i);
                }
                std::partial_sort(D.begin(),D.begin()+solitary.size(),D.end(),std::greater<>{});
                for(size_t j=0;j<solitary.size();++j){
                    int k=solitary[j],v=D[j].second;
                    next[k]={v};fixed_slot[k]=fixed_city[v]=1;
                }
            }
            if constexpr(IR_GLOBAL>=2)if(mode%3==2&&!pair_slots.empty()){
                size_t at=0;
                for(auto [value,x,y]:pair_pool){
                    if(at>=pair_slots.size())break;
                    if(fixed_city[x]||fixed_city[y])continue;
                    int a=pair_slots[at++];
                    next[a]={x,y};fixed_slot[a]=1;fixed_city[x]=fixed_city[y]=1;
                }
                if(at<pair_slots.size()){
                    std::vector<int> free;
                    for(int x:all)if(!fixed_city[x])free.push_back(x);
                    for(size_t j=0;at<pair_slots.size();j+=2){
                        assert(j+1<free.size());
                        int a=pair_slots[at++],x=free[j],y=free[j+1];
                        next[a]={x,y};fixed_slot[a]=1;fixed_city[x]=fixed_city[y]=1;
                    }
                }
            }
            all.erase(std::remove_if(all.begin(),all.end(),[&](int x){return fixed_city[x];}),all.end());
            slots.erase(std::remove_if(slots.begin(),slots.end(),[&](int x){return fixed_slot[x];}),slots.end());
        }
        auto build=[&](auto&& rec,int l,int r,int a,int b,int depth)->void{
            if(a+1==b){next[slots[a]]={all.begin()+l,all.begin()+r};return;}
            int n=r-l,take=0,i=a;
            while(i+1<b && (i==a||std::abs(2*(take+m.sizes[slots[i]])-n)<=std::abs(2*take-n)))
                take+=m.sizes[slots[i++]];
            assert(a<i&&i<b&&0<take&&take<n);
            std::array<int64_t,8> spread{};
            for(int d=0;d<8;++d){
                auto lo=std::numeric_limits<int64_t>::max(),hi=-lo;
                for(int j=l;j<r;++j){auto x=projection(m.pos[all[j]],d);lo=std::min(lo,x);hi=std::max(hi,x);}
                constexpr int norm[]{100,100,141,141,224,224,224,224};
                spread[d]=(hi-lo)*1000/norm[d];
            }
            int dir=std::max_element(spread.begin(),spread.end())-spread.begin();
            if(mode%5>=2){
                auto u=spread;u[dir]=-1;
                int near=std::max_element(u.begin(),u.end())-u.begin();
                if(u[near]*3>spread[dir]*2&&((mode+depth)%3==0))dir=near;
            }
            bool reverse=(mode+depth)%2;
            auto less=[&](int u,int v){
                auto p=projection(m.pos[u],dir),q=projection(m.pos[v],dir);
                return reverse?std::pair{-p,u}<std::pair{-q,v}:std::pair{p,u}<std::pair{q,v};
            };
            std::nth_element(all.begin()+l,all.begin()+l+take,all.begin()+r,less);
            rec(rec,l,l+take,a,i,depth+1);
            rec(rec,l+take,r,i,b,depth+1);
        };
        if(!slots.empty())build(build,0,all.size(),0,slots.size(),0);
        else assert(all.empty());
        ++done;
        double z=total(next);
        if(z<best){best=z;g=std::move(next);}
    }
#ifdef IR_AUDIT
    std::cerr<<"IRBUILD "<<done<<' '<<old<<' '<<best<<'\n';
#endif
    return old-best;
}

struct RegionStats {
    int attempts=0,small=0,ordered=0,committed=0,via_small=0,via_order=0,moved=0,mst_calls=0,states=0,max_union=0;
    int64_t mst_work=0;
    double gain=0;
};
// Exact conditional coordinate law of the public official generator. At fixed
// original width, the unclipped end determines x+dx. Every x in the observed
// interval then has exactly one admissible dx, including clipped boxes.
struct PublicPanel {
    static constexpr int S=8;
    const Model& m;
    const std::vector<float>& w;
    std::vector<std::array<std::pair<int,int>,S>> xy;
    std::vector<std::array<uint16_t,S>> d;
    std::vector<unsigned char> seen;
    int trees=0,edges=0;
    static uint64_t hash(uint64_t x){
        x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);
    }
    PublicPanel(const Model& a,const std::vector<float>& weights)
        :m(a),w(weights),xy(m.n),d(m.n*m.n),seen(m.n*m.n){
        for(int u=0;u<m.n;++u){
            const auto b=m.pos[u];
            std::array<int,S> a,c;
            std::iota(a.begin(),a.end(),0);std::iota(c.begin(),c.end(),0);
            for(int j=S;j>1;--j){
                std::swap(a[j-1],a[hash(1+uint64_t(u)*1981+j)%j]);
                std::swap(c[j-1],c[hash(2+uint64_t(u)*7349+j)%j]);
            }
            for(int i=0;i<S;++i){
                const auto x=hash(1+uint64_t(u)*1439+i),y=hash(2+uint64_t(u)*4337+i);
                // Randomized strata, same draws shared across all candidate groups.
                auto count=[](int lo,int hi,int i,uint64_t h){
                    const uint64_t j=(uint64_t(i)<<24)|(h&((1u<<24)-1));
                    return lo+int(uint64_t(hi-lo+1)*j/(uint64_t(S)<<24));
                };
                xy[u][i]={count(b.lx,b.rx,a[i],x),count(b.ly,b.ry,c[i],y)};
            }
        }
    }
    const auto& dist(int a,int b){
        if(a>b)std::swap(a,b);
        int i=a*m.n+b;
        if(!seen[i]){
            seen[i]=1;++edges;
            for(int s=0;s<S;++s){
                auto [x,y]=xy[a][s];auto [u,v]=xy[b][s];
                int dx=x-u,dy=y-v;
                d[i][s]=uint16_t(std::sqrt(double(dx*dx+dy*dy)));
            }
        }
        return d[i];
    }
    double small_group(const std::vector<int>& g){
        const int n=g.size();
        if(n<2)return 0;
        if(n>m.limit)return dense_mst(w,m.n,g);
        ++trees;
        if(n<=3){
            const auto& a=dist(g[0],g[1]);
            int sum=0;
            if(n==2){for(int x:a)sum+=x;}
            else{
                const auto& b=dist(g[0],g[2]);
                const auto& c=dist(g[1],g[2]);
                for(int i=0;i<S;++i)sum+=a[i]+b[i]+c[i]-std::max({a[i],b[i],c[i]});
            }
            return double(sum)/S;
        }
        assert(n<=15);
        const std::array<uint16_t,S>* weight[15*15]{};
        for(int i=0;i<n;++i)for(int j=0;j<i;++j)
            weight[i*15+j]=weight[j*15+i]=&dist(g[i],g[j]);
        int cost=0;
        for(int s=0;s<S;++s){
            int d[15];std::fill_n(d,n,50000);d[0]=0;
            unsigned mark=0;
            for(int j=0;j<n;++j){
                int at=-1;
                for(int k=0;k<n;++k)if(!(mark>>k&1)&&(at<0||d[k]<d[at]))at=k;
                cost+=d[at];mark|=1u<<at;
                for(int k=0;k<n;++k)if(!(mark>>k&1))d[k]=std::min(d[k],int((*weight[at*15+k])[s]));
            }
        }
        return double(cost)/S;
    }
    double expectation(const G& g){double s=0;for(auto& a:g)s+=small_group(a);return s;}
};

struct Candidate{
    G groups;
    double cost=std::numeric_limits<double>::infinity();
    bool exact=false;
};
// A block is either exhaustively re-partitioned (small) or jointly optimized
// over the size sequence along several geometric and tree-based orders (large).
inline Candidate block(const Model& m,const std::vector<float>& w,std::vector<int> nodes,
                       const std::vector<int>& sz,RegionStats& d,Clock::time_point stop,uint64_t seed,
                       std::vector<Candidate>* alternatives=nullptr){
    const int n=nodes.size(),k=sz.size();
    Candidate best;
    auto record=[&](const Candidate& c){
        if(!alternatives)return;
        auto z=c;
        for(auto& g:z.groups)std::sort(g.begin(),g.end());
        for(const auto& a:*alternatives)if(z.groups==a.groups)return;
        alternatives->push_back(std::move(z));
        std::sort(alternatives->begin(),alternatives->end(),[](const auto& a,const auto& b){return a.cost<b.cost;});
        if(alternatives->size()>IR_PANEL_K)alternatives->pop_back();
    };
    if(n<=IR_EXACT_MAX){
        ++d.small;
        auto edge=[&](int a,int b){return w[nodes[a]*m.n+nodes[b]];};
        std::vector<double> c;
        quota_region::Partition r;
        if constexpr(IR_FAST){c=quota_region::subset_msts_half(n,edge);r=quota_region::exact_masks_fast(n,sz,c);}
        else{c=quota_region::all_subset_msts(n,edge);r=quota_region::exact_masks(n,sz,c);}
        ++d.mst_calls;d.states+=r.evaluations;d.mst_work+=int64_t(n)*(1u<<n);
        best.cost=r.score;best.groups.resize(k);best.exact=true;
        for(int a=0;a<k;++a)for(unsigned j=r.masks[a];j;j&=j-1)best.groups[a].push_back(nodes[std::countr_zero(j)]);
        record(best);return best;
    }
    if(n>IR_MAX_REGION_N)return best;
    ++d.ordered;
    std::vector<int> unique=sz;
    std::sort(unique.begin(),unique.end());
    unique.erase(std::unique(unique.begin(),unique.end()),unique.end());
    std::array<std::vector<double>,8> memo;
    for(int j=0;j<(int)unique.size();++j)memo[j].resize(n+1);
    auto attempt=[&](const std::vector<int>& order){
        for(int j=0;j<(int)unique.size();++j)std::fill(memo[j].begin(),memo[j].end(),-1);
        auto fn=[&](int a,int b){
            auto j=std::lower_bound(unique.begin(),unique.end(),b)-unique.begin();
            auto& old=memo[j][a];
            if(old<0){
                old=dense_mst(w,m.n,std::span(order.data()+a,size_t(b)));
                ++d.mst_calls;d.mst_work+=int64_t(b)*b;
            }
            return old;
        };
        auto cost=quota_region::ordered(sz,fn);
        d.states+=cost.evaluations;
        if(cost.score<best.cost||alternatives){
            auto t=order.begin();G a(k);
            for(int i=0;i<k;++i){int j=cost.slots[i];a[j]={t,t+sz[j]};t+=sz[j];}
            assert(t==order.end());
            Candidate next{std::move(a),cost.score,false};
            record(next);
            if(next.cost<best.cost)best=std::move(next);
        }
    };
    std::vector<int> order=nodes;
    for(int i=0;i<IR_ORDERS&&(IR_FIXED||Clock::now()<stop);++i){
        const int axis=(seed+i*3)%8;
        std::sort(order.begin(),order.end(),[&](int a,int b){
            return std::pair{projection(m.pos[a],axis),a}<std::pair{projection(m.pos[b],axis),b};
        });
        attempt(order);
    }
    if(IR_TREE_ORDER&&(IR_FIXED||Clock::now()<stop)){
        // An order following a local metric tree can express zigzag boundaries
        // that cannot be cut by any of the projected coordinate orders above.
        std::vector<int> parent(n,-1);
        std::vector<float> best(n,1e20f);
        std::vector<unsigned char> seen(n);best[seed%n]=0;
        std::vector<std::vector<int>> adj(n);
        for(int k=0;k<n;++k){
            int u=-1;
            for(int v=0;v<n;++v)if(!seen[v]&&(u<0||best[v]<best[u]))u=v;
            seen[u]=1;
            if(parent[u]>=0)adj[parent[u]].push_back(u);
            for(int v=0;v<n;++v)if(!seen[v]){
                auto z=w[nodes[u]*m.n+nodes[v]];
                if(z<best[v])best[v]=z,parent[v]=u;
            }
        }
        order.clear();
        auto dfs=[&](auto&& go,int u)->void{
            order.push_back(nodes[u]);
            std::sort(adj[u].begin(),adj[u].end(),[&](int a,int b){return
                std::pair{projection(m.pos[nodes[a]],seed%8),nodes[a]}<
                std::pair{projection(m.pos[nodes[b]],seed%8),nodes[b]};});
            for(int v:adj[u])go(go,v);
        };
        dfs(dfs,seed%n);
        assert(int(order.size())==n);
        d.mst_work+=int64_t(n)*n;
        attempt(order);
    }
    return best;
}
} // public-only

// Pre-group observation, never an additional global question budget. Public
// rectangle centers build the windows; official oracle replies are the inputs
// to an approximate coordinate fit and a learned-cost variant.
struct EarlyObservation045{
    std::vector<std::vector<std::array<int,2>>> panel;
    std::vector<int> seen;
    int used=0;
};
#ifndef IQ_PLAN
#define IQ_PLAN 1
#endif
#ifndef IQ_PRESSURE
#define IQ_PRESSURE 0
#endif
#ifndef IQ_SCOPE
#define IQ_SCOPE 0
#endif
#ifndef IQ_FASTER
#define IQ_FASTER 0
#endif
#ifndef IQ_PROBE
#define IQ_PROBE 0
#endif
// A dense, *stable* K-neighbour prefix. We only use finite, nonnegative
// scores. Self has a dedicated smallest key, then (value, public vertex id).
// No quantization and no architecture-specific instructions.
namespace iq045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
template<int MaxK, class Cost>
inline void nearest(int n,int a,int k,Cost distance,int* out) {
    assert(0<k&&k<=MaxK&&k<=n&&n<65536);
    static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559);
    std::uint64_t top[MaxK];
    std::fill_n(top,k,~std::uint64_t{});
    for(int i=0;i<n;++i){
        const float f=distance(i);
        // Including negative zero: canonical bit pattern of +0.
        const std::uint64_t hi=i==a?0u:1u+(f==0?0u:std::bit_cast<std::uint32_t>(f));
        const std::uint64_t key=(hi<<16)|unsigned(i);
        int p=k-1;
        if(key>=top[p])continue;
        while(p&&key<top[p-1]){top[p]=top[p-1];--p;}
        top[p]=key;
    }
    for(int i=0;i<k;++i)out[i]=int(top[i]&0xffffu);
}
struct Window {
    std::array<int,15> ids{};
    int base=0;
    bool operator==(const Window&)const=default;
};
struct Stats{
    int centers=0,stored=0,queried=0,first=0,last=0;
    int prep=0,select=0,interact=0;
};
struct Tape{std::vector<Window> all;G ranks,selected;};
// Policy 0: incumbent prefix + rescored greedy, no cut-off in tests.
// Policy 1: bit-identical full candidate set + incremental greedy.
// Policy 2: small, interleaved anchor batches; no all-cities candidate barrier.
// Policy 3: as 2, include well-localized witnesses in ambiguous neighbourhoods.
template<int Policy,class Issue>
Stats plan(const Model& m,const G& coarse,int cap,std::vector<int>& seen,
           Clock::time_point start,Clock::time_point end,Issue issue,Tape* trace=nullptr) {
    const int n=m.n,L=m.limit,K=std::min(n,L+5);
    assert(3<=L&&L<=15);
    std::vector<int> owner(n),ids(n),variance(n);
    std::iota(ids.begin(),ids.end(),0);
    for(int h=0;h<m.m;++h)for(int x:coarse[h])owner[x]=h;
    for(int x=0;x<n;++x){
        auto b=m.pos[x];variance[x]=(b.rx-b.lx+b.ry-b.ly)/2;
    }
    std::set<std::vector<int>> unique;
    std::vector<Window> bank;bank.reserve(n*2);
    std::vector<int> score,alive;
    std::vector<int> touched(n*2,-1),overlap(n*2);
    std::vector<std::vector<int>> incident(n);
    score.reserve(n*2);alive.reserve(n*2);
    Stats stats;
    auto time_us=[&](auto x,auto y){return int(std::chrono::duration_cast<std::chrono::microseconds>(y-x).count());};
    auto add=[&](std::vector<int>& v){
        std::sort(v.begin(),v.end());
        if(!unique.insert(v).second)return;
        int cross=0,slack=0;
        for(int i=0;i<L;++i)for(int j=0;j<i;++j) {
            int x=v[i],y=v[j],e=m.edge(x,y);
            cross+=owner[x]!=owner[y];slack+=int(m.upper[e]-m.lower[e]);
        }
        Window z;std::copy_n(v.begin(),L,z.ids.begin());
        z.base=27*cross+std::min(320,slack/(8*L));
        if constexpr(Policy==3){
            int reliable=0,uncertain=0;
            for(int x:v){reliable+=variance[x]*4<m.width;uncertain+=variance[x]*2>=m.width;}
            z.base+=64*std::min({reliable,uncertain,(L+2)/3});
        }
        const int id=bank.size();bank.push_back(z);alive.push_back(id);
        if constexpr(Policy>0){
            int val=z.base;
            for(int x:v){val+=1024/(1+seen[x]);incident[x].push_back(id);}
            score.push_back(val);
        }
        if(trace)trace->all.push_back(z);
    };
    auto center=[&](int a){
        ++stats.centers;
        if constexpr(Policy==0){
            std::partial_sort(ids.begin(),ids.begin()+K,ids.end(),[&](int u,int v){
                return std::pair{u==a?-1.0f:m.cost[m.edge(a,u)],u}<
                       std::pair{v==a?-1.0f:m.cost[m.edge(a,v)],v};
            });
        }else{
            const float* row=m.cost.data();
            nearest<20>(n,a,K,[&](int x){
                float f=row[x<a?x*n+a:a*n+x];
                if constexpr(Policy==3)if(variance[a]*2>=m.width)
                    f+=0.20f*variance[x];
                return f;
            },ids.data());
        }
        if(trace)trace->ranks.emplace_back(ids.begin(),ids.begin()+K);
        for(int mode=0;mode<(Policy<2||Policy==4?2:1);++mode){
            std::vector<int> v(ids.begin(),ids.begin()+L);
            if(mode==1){
                bool has=std::any_of(v.begin(),v.end(),[&](int x){return owner[x]!=owner[a];});
                if(!has){
                    auto it=std::find_if(ids.begin()+L,ids.begin()+K,[&](int x){return owner[x]!=owner[a];});
                    if(it==ids.begin()+K)continue;
                    v.back()=*it;
                }else if(L<K&&owner[ids[L]]!=owner[a])v.back()=ids[L];
                else continue;
            }
            add(v);
        }
    };
    auto emit=[&](){
        auto now=Clock::now();
        int pos=-1,best=std::numeric_limits<int>::min();
        for(int i=0;i<int(alive.size());++i){
            int id=alive[i],val;
            if constexpr(Policy==0){
                val=bank[id].base;
                for(int j=0;j<L;++j)val+=1024/(1+seen[bank[id].ids[j]]);
            }else val=score[id];
            if(val>best)best=val,pos=i;
        }
        const int who=alive[pos];auto& w=bank[who];
        std::vector<int> q(w.ids.begin(),w.ids.begin()+L);
        if(trace)trace->selected.push_back(q);
        auto before=Clock::now();stats.select+=time_us(now,before);
        if(!stats.queried)stats.first=time_us(start,before);
        issue(q);
        ++stats.queried;auto after=Clock::now();
        stats.interact+=time_us(before,after);stats.last=time_us(start,after);
        for(int x:q){
            const int v=++seen[x];
            if constexpr(Policy>0){
                const int delta=1024/(1+v)-1024/v;
                for(int id:incident[x]){
                    score[id]+=delta;
                    // Charge only newly repeated *pairs*. Overlap k contributes
                    // k(k-1)/2; changing one covered city revises just its row.
                    if constexpr(Policy==4){
                        if(touched[id]!=stats.queried)touched[id]=stats.queried,overlap[id]=0;
                        score[id]-=96*overlap[id]++;
                    }
                }
            }
        }
        alive[pos]=alive.back();alive.pop_back();
        stats.select+=time_us(after,Clock::now());
    };
    if constexpr(Policy<2||Policy==4){
        for(int a=0;a<n&&((a%16)||Clock::now()<end);++a)center(a);
        stats.prep=time_us(start,Clock::now());
    }else{
        // Public inputs only. City IDs are exchangeable under the generator;
        // permute anchors without replacement, interleave choice and issue.
        std::vector<int> stream(n);std::iota(stream.begin(),stream.end(),0);
        uint64_t s=0xe20ef67892f81143ULL;
        for(int i=n;i>1;--i){s^=s<<13;s^=s>>7;s^=s<<17;std::swap(stream[i-1],stream[s%i]);}
        stats.prep=time_us(start,Clock::now());
        int it=0;
        while(stats.queried<cap&&it<n&&Clock::now()<end){
            auto now=Clock::now();
            int add=0;int limit=(stats.queried?5:16);
            while(it<n&&add<limit){
                const int a=stream[it++];
                if(seen[a]&&it+cap<n)continue;
                center(a);++add;
            }
            stats.prep+=time_us(now,Clock::now());
            if(!alive.empty()&&Clock::now()<end)emit();
        }
    }
    while(stats.queried<cap&&!alive.empty()&&Clock::now()<end)emit();
    stats.stored=int(bank.size());
    return stats;
}
inline int budget(const Model& m){
    int compulsory=0;for(int s:m.sizes)compulsory+=3<=s&&s<=m.limit;
    const int cap=std::min({IR_EARLY_CAP,(512+m.limit-1)/m.limit,std::max(0,m.budget-compulsory-30)});
    // Always retain all compulsory small groups, boundary warmups and late phase.
    const int room=std::max(0,m.budget-compulsory-30);
    if constexpr(IQ_PRESSURE==1)return std::min({(2*m.n+m.limit-1)/m.limit,room,192});
    if constexpr(IQ_PRESSURE==2)return std::min(224,(room*2)/3);
    if constexpr(IQ_PRESSURE==3)return std::min(256,room*4/5);
    if constexpr(IQ_PRESSURE==4){
        // If almost all remaining work is in large groups, retain enough
        // late questions for their internal edges.
        int unresolved=0;
        for(int s:m.sizes)if(s>m.limit)unresolved+=s;
        const int reserve=(unresolved+m.limit-2)/(m.limit-1);
        return std::min(240,std::max(0,room-std::max(reserve,room/5)));
    }
    return cap;
}
} // namespace iq045
static EarlyObservation045 initial_observe(Model& m,const std::vector<std::vector<int>>& coarse){
    using Clock=certified_mst::Clock;
    const auto begin=Clock::now();
    const auto max_time=std::min(m.stop-std::chrono::milliseconds(1250),begin+std::chrono::milliseconds(45));
    EarlyObservation045 out;out.seen.resize(m.n);
    const int standard_cap=iq045::budget(m);
    const int big=std::accumulate(m.sizes.begin(),m.sizes.end(),0,[&](int tot,int x){return tot+(x>m.limit?x-1:0);});
    const int moved=std::min({int(QF_MOVE),std::max(0,big/(m.limit-1)),standard_cap});
    const int cap=standard_cap-moved;
    if(cap<=0||m.limit<3)return out;
    const int q0=m.used;
    const auto u=iq045::plan<IQ_PLAN>(m,coarse,cap,out.seen,begin,max_time,[&](const auto& w){m.query(w,true);});
    out.used=u.queried;
    if(out.used>=3){
        const auto fit_end=std::min(m.stop-std::chrono::milliseconds(1130),Clock::now()+std::chrono::milliseconds(IR_EARLY_FIT_MS));
        latent(m,&out.panel,fit_end);
    }
    assert(out.used==m.used-q0);
#ifdef IR_AUDIT
    std::cerr<<"IREARLY "<<out.used<<' '<<out.panel.size()<<' '
        <<std::count_if(out.seen.begin(),out.seen.end(),[](int x){return x>0;})<<' '
        <<m.inequalities.size()<<' '
        <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-begin).count()<<'\n';
    std::cerr<<"IQPLAN "<<cap<<' '<<u.centers<<' '<<u.stored<<' '<<u.first<<' '<<u.last<<' '
        <<u.prep<<' '<<u.select<<' '<<u.interact<<'\n';
#endif
    return out;
}

struct PriorRegroup {
    using C=certified_mst::Clock;
    struct E{
        float w;int a,b;
        bool operator<(const E& x)const{return std::tie(w,a,b)<std::tie(x.w,x.a,x.b);}
    };
    struct T{double total=0;std::vector<E> edges;};
    struct DSU {
        std::vector<int> p;
        explicit DSU(int n):p(n,-1){}
        int root(int a){while(p[a]>=0){if(p[p[a]]>=0)p[a]=p[p[a]];a=p[a];}return a;}
        bool join(int a,int b){a=root(a);b=root(b);if(a==b)return false;if(p[a]>p[b])std::swap(a,b);
            p[a]+=p[b];p[b]=a;return true;}
    };
    Model& m;
    const int n;
    std::vector<float> w;
    std::vector<int> where,index;
    std::vector<T> tree;
    std::vector<std::vector<int>> near;
    PriorRegroup(Model& model):m(model),n(m.n),w(n*n),where(n),index(n),tree(m.m),near(n){}
    E edge(int a,int b)const{if(a>b)std::swap(a,b);return {w[a*n+b],a,b};}
    void matrix(const EarlyObservation045* early=nullptr){
        std::vector<float> not_learned;
        if(early)not_learned.resize(w.size());
        for(int a=0;a<n;++a)for(int b=a+1;b<n;++b){
            auto p=m.pos[a],q=m.pos[b];float x=p.x()-q.x(),y=p.y()-q.y(),dist=m.cost[a*n+b];
            if constexpr(GROUP_PRIOR){
                float px=p.rx-p.lx,qx=q.rx-q.lx,py=p.ry-p.ly,qy=q.ry-q.ly;
                float sx=std::sqrt((px*px+qx*qx)/6),sy=std::sqrt((py*py+qy*qy)/6);
                auto norm=[](float dx,float dy){return std::sqrt(dx*dx+dy*dy);};
                float mean=(norm(x-sx,y)+norm(x+sx,y)+norm(x,y-sy)+norm(x,y+sy))*0.25f;
                dist=dist+(mean-dist)*(GROUP_PRIOR/100.0f);
            }
            if(early)not_learned[a*n+b]=not_learned[b*n+a]=dist;
            if(early && (early->seen[a]||early->seen[b])){
                const int e=a*n+b;
                const bool both=early->seen[a]&&early->seen[b];
                double expect=0;
                for(const auto& s:early->panel){
                    const int dx=s[a][0]-s[b][0],dy=s[a][1]-s[b][1];
                    expect+=std::sqrt(double(dx*dx+dy*dy));
                }
                if(!early->panel.empty()){
                    const double gain=both?0.68:0.36;
                    dist=float((1-gain)*dist+gain*expect/early->panel.size());
                }
                if(m.hit[e])dist=std::max(m.lower[e],0.90f*dist);
                dist=std::clamp(dist,m.lower[e],m.upper[e]);
            }
            w[a*n+b]=w[b*n+a]=dist;
        }
        if(early&&early->used>0){
            project_bounded_order(w,m.lower,m.upper,m.inequalities,6);
            for(int a=0;a<n;++a)for(int b=0;b<a;++b)w[a*n+b]=w[b*n+a];
        }
        if constexpr(IR_EARLY==2)if(early)w.swap(not_learned);
    }
    T mst(const std::vector<int>& ids)const{
        int z=ids.size();T ret;
        std::vector<float> key(z,std::numeric_limits<float>::infinity());
        std::vector<int> lead(z,-1);
        std::vector<unsigned char> used(z);
        key[0]=0;
        for(int t=0;t<z;++t){
            int i=-1;
            for(int j=0;j<z;++j)if(!used[j]&&(i<0||key[j]<key[i]))i=j;
            used[i]=1;
            if(lead[i]>=0){auto e=edge(ids[i],ids[lead[i]]);ret.total+=e.w;ret.edges.push_back(e);}
            for(int j=0;j<z;++j)if(!used[j]){
                float v=w[ids[i]*n+ids[j]];if(v<key[j])key[j]=v,lead[j]=i;
            }
        }
        return ret;
    }
    T removeThenInsert(const std::vector<int>& ids,const T& now,int u,int v)const{
        if(ids.size()==1)return {};
        DSU pieces(n);
        std::vector<E> remain;remain.reserve(ids.size()*2);
        for(auto e:now.edges)if(e.a!=u&&e.b!=u){pieces.join(e.a,e.b);remain.push_back(e);}
        const int degree=int(ids.size())-1-int(remain.size());
        if(degree>0){
            std::vector<std::vector<int>> partition;
            std::vector<int> names(n,-1);
            for(int a:ids)if(a!=u){
                int k=pieces.root(a);
                if(names[k]<0){names[k]=partition.size();partition.push_back({});}
                partition[names[k]].push_back(a);
            }
            std::vector<E> extensions;
            for(int i=0;i<int(partition.size());++i)for(int j=0;j<i;++j){
                E best{std::numeric_limits<float>::infinity(),-1,-1};
                for(int a:partition[i])for(int b:partition[j])best=std::min(best,edge(a,b));
                extensions.push_back(best);
            }
            std::sort(extensions.begin(),extensions.end());
            for(auto e:extensions)if(pieces.join(e.a,e.b))remain.push_back(e);
        }
        for(int a:ids)if(a!=u)remain.push_back(edge(a,v));
        std::sort(remain.begin(),remain.end());
        DSU all(n);T ans;ans.edges.reserve(ids.size()-1);
        for(auto e:remain)if(all.join(e.a,e.b)){
            ans.total+=e.w;ans.edges.push_back(e);
            if(ans.edges.size()+1==ids.size())break;
        }
        assert(ans.edges.size()+1==ids.size());
        return ans;
    }
    std::pair<int,int> refine(std::vector<std::vector<int>>& groups,const EarlyObservation045* early=nullptr) {
        if(m.m<2)return {0,0};
        auto deadline=std::min(m.stop-std::chrono::milliseconds(900),C::now()+std::chrono::milliseconds(GROUP_MS));
        const auto group_started=C::now();
        matrix(early);
        if constexpr(IR_MODE==2||IR_MODE==5)
            initial_construction045::alternative_build(m,w,groups,std::min(deadline,C::now()+std::chrono::milliseconds(IR_BUILD_MS)));
        for(int i=0;i<m.m;++i){
            tree[i]=mst(groups[i]);
            for(int k=0;k<int(groups[i].size());++k){int a=groups[i][k];where[a]=i;index[a]=k;}
        }
        std::vector<int> ids(n);std::iota(ids.begin(),ids.end(),0);
        for(int a=0;a<n;++a){
            auto nodes=ids;
            const int span=std::min(28,n);
            const float* row=w.data()+n*a;
            iq045::nearest<28>(n,-1,span,[&](int i){return row[i];},nodes.data());
            nodes.resize(span);near[a]=std::move(nodes);
        }
        uint64_t random=0xe81a2203f0db02d5ULL;
        auto pick=[&](int k){random^=random<<13;random^=random>>7;random^=random<<17;return int(random%k);};
        int accepted=0,tried=0,stable=0;
        const auto warm=IR_MODE==0||IR_MODE==2?deadline:deadline-std::chrono::milliseconds(IR_STAGE_MS);
        auto single=[&](int iter){

            int a=pick(n),A=where[a],b=-1;
            for(int j=0;j<8;++j){int q=near[a][pick(near[a].size())];if(where[q]!=A){b=q;break;}}
            if(b<0&&iter%5==0)b=pick(n);
            if(b<0)return;
            int B=where[b];if(A==B)return;
            if(groups[A].size()==1&&groups[B].size()==1)return;
            ++tried;
            auto x=removeThenInsert(groups[A],tree[A],a,b);
            auto y=removeThenInsert(groups[B],tree[B],b,a);
            if(x.total+y.total+0.005<tree[A].total+tree[B].total){
                const int aPos=index[a],bPos=index[b];
                groups[A][aPos]=b;groups[B][bPos]=a;
                std::swap(where[a],where[b]);std::swap(index[a],index[b]);
                tree[A]=std::move(x);tree[B]=std::move(y);
                ++accepted;stable=0;
            }else ++stable;
        };
        for(int iter=0;iter<(IR_FIXED?IR_WARM_MOVES:SB_TERMINAL_INIT_TRIALS)&&(IR_FIXED||iter%16||C::now()<warm);++iter){
            single(iter);
            if(stable>=SB_TERMINAL_INIT_STALE&&tried>=4500)break;
        }
        int warm_tried=tried,warm_accepted=accepted;
        double before=0;for(auto& t:tree)before+=t.total;
        initial_construction045::RegionStats d;
        std::unique_ptr<initial_construction045::PublicPanel> panel;
        int panel_compared=0,panel_changed=0,panel_rejected=0,panel_candidates=0;
        const auto second_started=C::now();
        const auto end=std::min(deadline,second_started+std::chrono::milliseconds(IR_STAGE_MS));
        if constexpr(IR_MODE==3){
            // Same allowance as regional repartition. Extra exact single-swap
            // work and occasionally a true kick followed by more greedy repair.
            auto champion=groups;double champion_cost=before;
            for(int j=0;j<(IR_FIXED?IR_EXTRA_MOVES:SB_TERMINAL_INIT_TRIALS)&&(IR_FIXED||j%16||C::now()<end);++j){
                single(j);
                if(j%128==0||stable>=1350){
                    double z=0;for(auto& t:tree)z+=t.total;
                    if(z+0.005<champion_cost)champion_cost=z,champion=groups;
                    if(stable>=1350){
                        // Reset acceptance streak; let extra strong probes differ
                        // from the deterministic warm pass even when it converged.
                        stable=0;
                        int a=pick(n),A=where[a],b=near[a][pick(near[a].size())],B=where[b];
                        if(A!=B){
                            auto x=removeThenInsert(groups[A],tree[A],a,b),y=removeThenInsert(groups[B],tree[B],b,a);
                            if(x.total+y.total-tree[A].total-tree[B].total < 0.035*m.width){
                                std::swap(groups[A][index[a]],groups[B][index[b]]);
                                std::swap(where[a],where[b]);std::swap(index[a],index[b]);
                                tree[A]=std::move(x);tree[B]=std::move(y);
                            }
                        }
                    }
                }
            }
            double z=0;for(auto& t:tree)z+=t.total;
            if(z>champion_cost+0.005){
                groups=std::move(champion);
                for(int i=0;i<m.m;++i){
                    tree[i]=mst(groups[i]);
                    for(int j=0;j<(int)groups[i].size();++j)where[groups[i][j]]=i,index[groups[i][j]]=j;
                }
            }
        }
        if constexpr(IR_MODE==1||IR_MODE==4||IR_MODE==5){
            if constexpr(IR_PANEL>0)panel=std::make_unique<initial_construction045::PublicPanel>(m,w);
            struct Seed{float opportunity;int a,b;};
            std::vector<Seed> frontier;
            int guide_try=0,guide_accepted=0;
            auto rebuild=[&]{
                frontier.clear();
                std::vector<float> outer(n);
                for(int i=0;i<n;++i){
                    outer[i]=1e9f;
                    for(int j:near[i])if(where[i]!=where[j]){outer[i]=w[i*n+j];break;}
                }
                for(int i=0;i<m.m;++i) for(auto e:tree[i].edges)
                    frontier.push_back({e.w-std::min(outer[e.a],outer[e.b]),e.a,e.b});
                const int K=std::min<int>(112,frontier.size());
                std::partial_sort(frontier.begin(),frontier.begin()+K,frontier.end(),[](auto a,auto b){
                    return std::tuple{-a.opportunity,a.a,a.b}<std::tuple{-b.opportunity,b.a,b.b};});
                frontier.resize(K);
            };
            for(int step=0;step<IR_REGIONS&&(IR_FIXED||C::now()<end);++step){
                int a=pick(n),other=-1;
                if constexpr(IR_GUIDE>0){
                    if(step%32==0)rebuild();
                    if(step%3!=0&&!frontier.empty()){
                        auto z=frontier[pick(frontier.size())];
                        if(where[z.a]==where[z.b]){
                            a=z.a;other=z.b;
                        }
                    }
                }
                const bool guided=other>=0;
                const int A=where[a];
                std::vector<int> regions{A},nodes;
                int total=groups[A].size();
                const int target=2+(step%5!=0)+(step%4==2)+(IR_GUIDE>0&&guided&&step%5==2);
                for(int j=0;j<19&&(int)regions.size()<target;++j){
                    int pivot=(guided&&j%4==0)?other:(j%2?a:groups[regions[pick(regions.size())]][0]);
                    int x=near[pivot][pick(near[pivot].size())],B=where[x];
                    if(std::find(regions.begin(),regions.end(),B)!=regions.end())continue;
                    int t=groups[B].size();
                    if(total+t>IR_MAX_REGION_N)continue;
                    regions.push_back(B);total+=t;
                }
                if(regions.size()<2)continue;
                double old=0;std::vector<int> sizes;
                for(int i:regions){
                    old+=tree[i].total;
                    nodes.insert(nodes.end(),groups[i].begin(),groups[i].end());
                    sizes.push_back(groups[i].size());
                }
                if(old<=0.005)continue;
                ++d.attempts;guide_try+=guided;d.max_union=std::max(d.max_union,total);
                std::vector<initial_construction045::Candidate> short_list;
                auto ans=initial_construction045::block(m,w,std::move(nodes),sizes,d,end,random,IR_PANEL?&short_list:nullptr);
                const auto pre_panel=ans.cost;
                if constexpr(IR_PANEL>0){
                    int small=0;
                    for(int k:sizes)small+=k<=m.limit&&k>=2;
                    if(small&&!short_list.empty()&&(IR_FIXED||C::now()<end)){
                        initial_construction045::G current;
                        for(int i:regions)current.push_back(groups[i]);
                        const double price0=panel->expectation(current);
                        double wins=price0;
                        const initial_construction045::Candidate* choice=nullptr;
                        ++panel_compared;
                        for(const auto& next:short_list){
                            double v=panel->expectation(next.groups);++panel_candidates;
                            if(v+0.005<wins){wins=v;choice=&next;}
                        }
                        const bool diff=choice?std::abs(choice->cost-pre_panel)>0.004:pre_panel+0.005<old;
                        panel_changed+=diff;panel_rejected+=!choice&&pre_panel+0.005<old;
                        if constexpr(IR_PANEL==1){
                            if(!choice)continue;
                            ans=*choice;
                            if(ans.cost>old+0.035*m.width)continue;
                        }
                    }else if(ans.cost+0.005>=old)continue;
                    if constexpr(IR_PANEL==2)if(ans.cost+0.005>=old)continue;
                }else if(ans.cost+0.005>=old)continue;
                int move=0;
                for(int i=0;i<(int)regions.size();++i){
                    const int k=regions[i];
                    assert(ans.groups[i].size()==groups[k].size());
                    for(int x:ans.groups[i])move+=where[x]!=k;
                }
                if(!move)continue;
                ++d.committed;guide_accepted+=guided;d.via_small+=ans.exact;d.via_order+=!ans.exact;d.moved+=move;d.gain+=old-ans.cost;
                if constexpr(IR_MODE!=4){
                    for(int i=0;i<(int)regions.size();++i){
                        const int k=regions[i];
                        groups[k]=std::move(ans.groups[i]);
                        tree[k]=mst(groups[k]);
                        for(int j=0;j<(int)groups[k].size();++j)where[groups[k][j]]=k,index[groups[k][j]]=j;
                    }
                }
            }
#ifdef IR_AUDIT
            if constexpr(IR_GUIDE>0)std::cerr<<"IRGUIDE "<<guide_try<<' '<<guide_accepted<<'\n';
#endif
        }
#ifdef IR_AUDIT
        double after=0;for(const auto& t:tree)after+=t.total;
        if(panel)std::cerr<<"IRPANEL "<<panel_compared<<' '<<panel_changed<<' '<<panel_rejected<<' '
          <<panel_candidates<<' '<<panel->trees<<' '<<panel->edges<<'\n';
        std::cerr<<"IRGROUP "<<warm_tried<<' '<<warm_accepted<<' '<<tried<<' '<<accepted<<' '
           <<d.attempts<<' '<<d.small<<' '<<d.ordered<<' '<<d.committed<<' '<<d.via_small<<' '<<d.via_order<<' '
           <<d.moved<<' '<<d.states<<' '<<d.mst_calls<<' '<<d.mst_work<<' '<<d.max_union<<' '
           <<before<<' '<<after<<' '<<d.gain<<' '
           <<std::chrono::duration_cast<std::chrono::microseconds>(C::now()-group_started).count()<<'\n';
#endif
        return {tried,accepted};
    }
};

struct Boundary045 {
    using Clock=certified_mst::Clock;
    using Point=std::array<int,2>;
    using Panel=std::vector<std::vector<Point>>;
    using Sizes=std::vector<std::vector<int>>;
    struct Batch {
        int n;
        const Panel& xy;
        std::vector<std::array<uint16_t,8>> dist;
        std::vector<unsigned char> present;
        Batch(int n,const Panel& xy):n(n),xy(xy),dist(n*n),present(n*n) {
            assert(!xy.empty()&&xy.size()<=8);
        }
        const auto& get(int a,int b){
            if(a>b)std::swap(a,b);
            const int z=a*n+b;
            if(!present[z]){
                present[z]=1;
                for(int j=0;j<(int)xy.size();++j){
                    const auto x=xy[j][a],y=xy[j][b];
                    const int dx=x[0]-y[0],dy=x[1]-y[1];
                    dist[z][j]=uint16_t(std::sqrt(double(dx*dx+dy*dy)));
                }
            }
            return dist[z];
        }
        std::array<int,8> mst(const std::vector<int>& g,bool fast=FAST_PANEL){
            std::array<int,8> ans{};
            const int n=g.size();
            if(n<2)return ans;
            if(fast&&n<=3){
                const auto& a=get(g[0],g[1]);
                if(n==2){for(int r=0;r<(int)xy.size();++r)ans[r]=a[r];return ans;}
                const auto& b=get(g[0],g[2]);const auto& c=get(g[1],g[2]);
                for(int r=0;r<(int)xy.size();++r){
                    int x=a[r],y=b[r],z=c[r];
                    ans[r]=x+y+z-std::max({x,y,z});
                }
                return ans;
            }
            std::array<const std::array<uint16_t,8>*,225> w{};
            for(int i=0;i<n;++i)for(int j=0;j<i;++j)
                w[i*15+j]=w[j*15+i]=&get(g[i],g[j]);
            for(int s=0;s<(int)xy.size();++s){
                int d[15];std::fill(d,d+n,20000);
                d[0]=0;unsigned seen=0;
                for(int j=0;j<n;++j){
                    int u=-1;
                    for(int v=0;v<n;++v)if(!(seen>>v&1U)&&(u<0||d[v]<d[u]))u=v;
                    seen|=1U<<u;ans[s]+=d[u];
                    for(int v=0;v<n;++v)if(!(seen>>v&1U))d[v]=std::min(d[v],int((*w[u*15+v])[s]));
                }
            }
            return ans;
        }
    };
    struct Move {
        int A,B,a,b,a2=-1,b2=-1;
        float rough=0,priority=0;
    };
    struct Choice {Move x;float score=0,model=0,lo=0,variation=0;};
    struct Probe {std::vector<int> ids;float value;int A,B;};
    Model& m;
    Sizes& g;
    std::vector<Edges>& known;
    const std::vector<float>& weight;
    std::vector<int> owner,index;
    std::vector<float> value;
    Clock::time_point stop;
    int eval=0,baseline_count=0,doubled=0,coal=0,kept=0,launched=0,warmed=0,cleared=0,panels=0;
    float expected=0,prior_delta=0;
    int64_t work=0;
    Boundary045(Model& m,Sizes& g,std::vector<Edges>& known,const std::vector<float>& cost)
      :m(m),g(g),known(known),weight(cost),owner(m.n),index(m.n),value(m.m),
       stop(std::min(m.stop-std::chrono::milliseconds(640),Clock::now()+std::chrono::milliseconds(SWAP_MS))){}
    template<class W> static float mstWeight(const std::vector<int>& g,W weight){
        int n=g.size();
        if(n<2)return 0;
        float d[15];std::fill(d,d+n,1e9f);d[0]=0;
        unsigned seen=0;float ans=0;
        for(int j=0;j<n;++j){
            int u=-1;
            for(int v=0;v<n;++v)if(!(seen>>v&1U)&&(u<0||d[v]<d[u]))u=v;
            ans+=d[u];seen|=1U<<u;
            for(int v=0;v<n;++v)if(!(seen>>v&1U))d[v]=std::min(d[v],weight(g[u],g[v]));
        }
        return ans;
    }
    bool eligible(int h)const {return g[h].size()<=size_t(m.limit);}
    float est(int a,int b)const{return weight[a*m.n+b];}
    auto replace(const Move& x)const{
        auto a=g[x.A],b=g[x.B];
        assert(a[index[x.a]]==x.a&&b[index[x.b]]==x.b);
        a[index[x.a]]=x.b;b[index[x.b]]=x.a;
        if(x.a2>=0){
            assert(x.a2!=x.a&&x.b2!=x.b);
            assert(a[index[x.a2]]==x.a2&&b[index[x.b2]]==x.b2);
            a[index[x.a2]]=x.b2;b[index[x.b2]]=x.a2;
        }
        return std::pair{std::move(a),std::move(b)};
    }
    Panel prior()const{
        constexpr int K=8;
        Panel panel(K,std::vector<Point>(m.n));
        uint64_t s=0x503156175d424c41ULL;
        auto rng=[&](){s^=s<<13;s^=s>>7;s^=s<<17;return s;};
        for(int v=0;v<m.n;++v)for(int k=0;k<2;++k){
            auto b=m.pos[v];
            int l=k?b.ly:b.lx,r=k?b.ry:b.rx;
            int seq[K];std::iota(seq,seq+K,0);
            for(int i=K-1;i>0;--i)std::swap(seq[i],seq[rng()%(i+1)]);
            for(int j=0;j<K;++j)panel[j][v][k]=std::min(r,l+((r-l+1)*(2*seq[j]+1))/(2*K));
        }
        return panel;
    }
    std::vector<Move> catalog(){
        std::vector<Move> ret;
        std::vector<int> cities;
        for(int h=0;h<m.m;++h){
            for(int i=0;i<int(g[h].size());++i){int a=g[h][i];owner[a]=h;index[a]=i;}
            if(eligible(h)){
                value[h]=mstWeight(g[h],[&](int a,int b){return est(a,b);});
                cities.insert(cities.end(),g[h].begin(),g[h].end());
            }
        }
        std::vector<unsigned char> seen(m.n*m.n);
        for(int a:cities){
            if(CutClock::now()>=stop)break;
            auto b=cities;
            const int take=std::min(28,int(b.size()));
            std::partial_sort(b.begin(),b.begin()+take,b.end(),[&](int x,int y){return std::pair{est(a,x),x}<std::pair{est(a,y),y};});
            for(int j=0;j<take;++j){
                int u=a,v=b[j],A=owner[u],B=owner[v];
                if(A==B||(g[A].size()==1&&g[B].size()==1))continue;
                if(A>B){std::swap(A,B);std::swap(u,v);}
                if(seen[u*m.n+v]++)continue;
                Move x{A,B,u,v};
                auto [left,right]=replace(x);
                x.rough=value[A]+value[B]-mstWeight(left,[&](int a,int b){return est(a,b);})-
                    mstWeight(right,[&](int a,int b){return est(a,b);});
                auto r=m.pos[u];auto s=m.pos[v];
                const int span=(r.rx-r.lx+r.ry-r.ly+s.rx-s.lx+s.ry-s.ly)/4;
                if(x.rough<-std::max(48.0f,1.5f*float(span)))continue;
                x.priority=x.rough+0.3f*span;
                ret.push_back(x);
            }
        }
        std::sort(ret.begin(),ret.end(),[](const Move& a,const Move& b){
            return std::tuple(-a.priority,a.A,a.B,a.a,a.b)<std::tuple(-b.priority,b.A,b.B,b.a,b.b);
        });
        if(ret.size()>3400)ret.resize(3400);
        baseline_count=ret.size();
        return ret;
    }
    auto baseCosts(Batch& s){
        std::vector<std::array<int,8>> base(m.m);
        for(int h=0;h<m.m;++h)if(eligible(h))base[h]=s.mst(g[h]);
        return base;
    }
    std::array<int,8> gains(Batch& s,const std::vector<std::array<int,8>>& before,const Move& x){
        auto [a,b]=replace(x);
        auto x1=s.mst(a),x2=s.mst(b);
        std::array<int,8> out{};
        work+=s.xy.size()*(a.size()*a.size()+b.size()*b.size());
        for(int i=0;i<(int)s.xy.size();++i)out[i]=before[x.A][i]+before[x.B][i]-x1[i]-x2[i];
        return out;
    }
    std::vector<int> window(const Move& x)const{
        std::vector<int> ids{ x.a,x.b },other;
        auto add=[&](int h,int removed){
            for(int v:g[h])if(v!=removed)other.push_back(v);
        };
        add(x.A,x.a);add(x.B,x.b);
        // Reserve a witness near each threatened member when possible.
        for(auto [h,a]:{std::pair{x.A,x.a},std::pair{x.B,x.b}}){
            if((int)ids.size()>=m.limit||g[h].size()<2)break;
            auto best=std::pair{1e9f,-1};
            for(int u:g[h])if(u!=a&&std::find(ids.begin(),ids.end(),u)==ids.end())
               best=std::min(best,std::pair{est(u,a),u});
            if(best.second>=0)ids.push_back(best.second);
        }
        std::sort(other.begin(),other.end(),[&](int a,int b){
            return std::pair{std::min(est(a,x.a),est(a,x.b)),a}<std::pair{std::min(est(b,x.a),est(b,x.b)),b};
        });
        for(int u:other)if(int(ids.size())<m.limit&&std::find(ids.begin(),ids.end(),u)==ids.end())ids.push_back(u);
        std::sort(ids.begin(),ids.end());
        return ids;
    }
    float probeValue(Batch& prior,const std::vector<std::array<int,8>>& base,const Move& x,std::vector<int>& ids){
        auto gg=gains(prior,base,x);
        constexpr int P=8;
        float mu=std::accumulate(gg.begin(),gg.end(),0)/float(P);
        std::array<uint64_t,P> id{};
        std::array<float,P> sum{};
        std::array<int,P> cnt{};
        int used=0,n=ids.size();
        for(int s=0;s<P;++s){
            multi_cut045::Matrix w{};
            for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)w[i*15+j]=prior.get(ids[i],ids[j])[s];
            auto q=multi_cut045::predict(w,n).code;
            int j=0;while(j<used&&id[j]!=q)++j;
            if(j==used){id[j]=q;++used;}
            sum[j]+=gg[s];++cnt[j];
        }
        float obs=0;
        for(int j=0;j<used;++j)obs+=cnt[j]*std::max(0.0f,(sum[j]+mu)/(cnt[j]+1.0f));
        obs=std::max(0.0f,obs/P-std::max(mu,0.0f));
        float disp=0;for(int v:gg)disp+=(v-mu)*(v-mu);
        return 1.7f*obs+0.12f*std::max(0.0f,mu)+0.04f*std::sqrt(disp/P);
    }
    std::vector<Probe> makeProbes(const std::vector<Move>& moves,Batch& pp,const std::vector<std::array<int,8>>& base){
        std::map<std::vector<int>,int> seen;
        std::vector<Probe> probes;
        const auto end=std::min(stop,CutClock::now()+std::chrono::milliseconds(78));
        for(int j=0;j<std::min(920,int(moves.size()));++j){
            if(CutClock::now()>=end)break;
            auto& x=moves[j];
            auto ids=window(x);if(ids.size()<3)continue;
            float q=probeValue(pp,base,x,ids);
            auto [i,ok]=seen.try_emplace(ids,int(probes.size()));
            if(ok)probes.push_back({std::move(ids),q,x.A,x.B});
            else if(q>probes[i->second].value)probes[i->second].value=q;
        }
        return probes;
    }
    void ask(std::vector<Probe>& p){
        int exact=0;
        for(int h=0;h<m.m;++h)exact+=(g[h].size()>=3&&int(g[h].size())<=m.limit);
        const int lim=std::max(0,std::min({SWAP_PROBES,m.m/3+5,m.budget-m.used-exact-22}));
        std::vector<int> freq(m.n),by(m.m);
        for(int tick=0;tick<lim&&!p.empty();++tick){
            if(CutClock::now()+std::chrono::milliseconds(52)>=stop)break;
            int best=0;float bs=-1;
            for(int j=0;j<(int)p.size();++j){
                const auto& x=p[j];float sum=0;
                for(int u:x.ids)sum+=1.0f/(1+freq[u]);
                float v=(x.value+0.012f*m.width*sum/x.ids.size())/
                         (1+0.37f*(by[x.A]+by[x.B]));
                if(v>bs)bs=v,best=j;
            }
            auto& x=p[best];for(int u:x.ids)++freq[u];
            for(int z:{x.A,x.B})++by[z];
            if constexpr(SWAP_WARM>0){
                if(tick%4==0&&warmed<SWAP_WARM)
                    for(int z:{x.A,x.B})if(warmed<SWAP_WARM&&g[z].size()>=3&&known[z].empty()){
                        known[z]=m.query(g[z],true,false);++warmed;
                    }
            }
            m.query(x.ids,true,false);++launched;
            if(best+1!=(int)p.size())p[best]=std::move(p.back());
            p.pop_back();
        }
    }
    Choice evaluate(const Move& x,Batch& observed,Batch& prior,
                    const std::vector<std::array<int,8>>& obase,const std::vector<std::array<int,8>>& pbase) {
        auto obs=gains(observed,obase,x);auto pp=gains(prior,pbase,x);
        float mean=0,mp=0,spread=0,minpos=0;
        const int N=observed.xy.size(),K=prior.xy.size();
        for(int i=0;i<N;++i){mean+=obs[i];minpos+=obs[i]>0;}
        mean/=N;
        for(int i=0;i<K;++i)mp+=pp[i];
        mp/=K;
        for(int i=0;i<N;++i){float d=obs[i]-mean;spread+=d*d;}
        const float se=std::sqrt(spread)/N;
        float merit=(0.74f*mean+0.18f*mp+0.08f*x.rough)-0.38f*se;
        if(minpos*2<=N)merit-=0.035f*m.width;
        return {x,merit,mean,mp,se};
    }
    void run(){
        if(m.m<2||weight.empty())return;
        const auto moves=catalog();
        if(moves.empty()||CutClock::now()+std::chrono::milliseconds(25)>=stop)return;
        Panel p=prior();
        Batch pbank(m.n,p);
        const auto pbase=baseCosts(pbank);
        if constexpr(SWAP_MODE!=4){
            auto probes=makeProbes(moves,pbank,pbase);
            coal=probes.size();ask(probes);
        }
        Panel q;
        if constexpr(SWAP_MODE==1||SWAP_MODE==2){
            if(launched>=2)latent(m,&q,std::min(stop-std::chrono::milliseconds(25),CutClock::now()+std::chrono::milliseconds(102)));
        }
        panels=q.size();
        if constexpr(SWAP_MODE==0) {
#ifdef AHC045_DIAGNOSTIC
            std::cerr<<"BOUNDARY "<<baseline_count<<' '<<coal<<' '<<launched<<' '<<warmed<<" 0 0 0 0 0 0 0\n";
#endif
            return;
        }
        Batch qbank(m.n,q.size()>=2?q:p);
        const auto qbase=baseCosts(qbank);
        std::vector<Choice> scored;
        for(auto& x:moves){
            if(CutClock::now()>=stop)break;
            auto c=evaluate(x,qbank,pbank,qbase,pbase);
            scored.push_back(c);++eval;
        }
        if constexpr(SWAP_MODE==2||SWAP_MODE==5){
            std::map<std::pair<int,int>,std::vector<int>> list;
            const int single=scored.size();
            for(int i=0;i<single;++i){
                const auto& x=scored[i].x;
                if(g[x.A].size()<2||g[x.B].size()<2)continue;
                auto& a=list[{x.A,x.B}];
                using R=std::pair<float,int>;
                auto it=std::ranges::lower_bound(a,R{-scored[i].score,i},std::less{},[&](int j){return R{-scored[j].score,j};});
                a.insert(it,i);
                if(a.size()>7)a.pop_back();
            }
            for(auto& [k,a]:list){
                if(CutClock::now()>=stop)break;
                if(a.size()<2||scored[a[0]].score<-0.12f*m.width)continue;
                for(int j=0;j<(int)a.size();++j)for(int i=0;i<j;++i){
                    auto z=scored[a[i]].x,h=scored[a[j]].x;
                    if(z.a==h.a||z.b==h.b)continue;
                    z.a2=h.a;z.b2=h.b;
                    auto [l,r]=replace(z);
                    z.rough=value[z.A]+value[z.B]-mstWeight(l,[&](int a,int b){return est(a,b);})-
                        mstWeight(r,[&](int a,int b){return est(a,b);});
                    auto y=evaluate(z,qbank,pbank,qbase,pbase);
                    if(y.score>std::max(scored[a[0]].score,0.0f))scored.push_back(y);
                }
            }
        }
        std::sort(scored.begin(),scored.end(),[](const Choice& a,const Choice& b){
            const auto x=a.x,y=b.x;
            return std::tuple(-a.score,x.A,x.B,x.a,x.b,x.a2,x.b2)<std::tuple(-b.score,y.A,y.B,y.a,y.b,y.a2,y.b2);
        });
        std::vector<unsigned char> changed(m.m);
        for(auto& c:scored){
            if(c.score<=0.013f*m.width+2)break;
            auto x=c.x;
            if(changed[x.A]||changed[x.B])continue;
            auto [a,b]=replace(x);
            cleared+=!known[x.A].empty();cleared+=!known[x.B].empty();
            known[x.A].clear();known[x.B].clear();
            g[x.A]=std::move(a);g[x.B]=std::move(b);
            changed[x.A]=changed[x.B]=1;
            ++kept;doubled+=x.a2>=0;expected+=c.model;prior_delta+=c.lo;
        }
#ifdef AHC045_DIAGNOSTIC
        std::cerr<<"BOUNDARY "<<baseline_count<<' '<<coal<<' '<<launched<<' '<<warmed<<' '
                 <<panels<<' '<<eval<<' '<<kept<<' '<<doubled<<' '<<cleared<<' '
                 <<int(expected)<<' '<<int(prior_delta)<<' '<<work<<'\n';
#endif
    }
};

static void terminal_reuse_cuts(Model& m,std::vector<std::vector<int>>& g,std::vector<Edges>& known,
                               std::vector<unsigned char>& exclude){
    using Clock=certified_mst::Clock;using Mask=uint32_t;
    if(m.limit<4)return;
    const auto begin=Clock::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(4),begin+std::chrono::milliseconds(10));
    std::vector<int> owner(m.n,-1);
    for(int a=0;a<m.m;++a)for(int x:g[a])owner[x]=a;
    std::vector<unsigned char> seen(size_t(m.m)*m.m);
    std::vector<unsigned char> cnt(m.m);
    std::vector<int> whole,touched;
    struct Offer{
        int a,b,qi,x,y;
        std::vector<int> A,B;
        Edges tree_a,tree_b;
        float merit;
    };
    std::vector<Offer> offers;
    int overlap=0,exact=0,superset=0;
    std::vector<std::pair<int,int>> local;
    std::vector<int> ids;
    std::vector<int> index(m.n,-1);
    for(const auto& obs:m.cut_tape){
        if(Clock::now()>=stop)break;
        whole.clear();touched.clear();
        for(int x:obs.cities){
            int a=owner[x];assert(a>=0);
            if(!cnt[a]++)touched.push_back(a);
            if(cnt[a]==g[a].size()&&cnt[a]>=2&&(exclude.empty()||!exclude[a]))whole.push_back(a);
        }
        for(int a:touched)cnt[a]=0;
        std::sort(whole.begin(),whole.end());
        for(int i=0;i<int(whole.size());++i)for(int j=i+1;j<int(whole.size());++j){
            const int a=whole[i],b=whole[j];
            const int na=g[a].size();
            const auto key=size_t(a)*m.m+b;
            if(seen[key])continue;
            assert(size_t(na+g[b].size())<=obs.cities.size()&&obs.cities.size()<=size_t(m.limit));
            ++overlap;
            ids.assign(g[a].begin(),g[a].end());ids.insert(ids.end(),g[b].begin(),g[b].end());
            for(int k=0;k<int(ids.size());++k)index[ids[k]]=k;
            local.clear();
            std::array<int,29> edge_idx;
            for(int k=0;k<int(obs.tree.size());++k){
                const auto [x,y]=obs.tree[k];
                if(index[x]<0||index[y]<0)continue;
                edge_idx[local.size()]=k;
                local.emplace_back(index[x],index[y]);
            }
            for(int x:ids)index[x]=-1;
            // The answer is a tree: n−1 internal edges means induced connectivity.
            if(local.size()+1!=ids.size())continue;
            seen[key]=1;++exact;superset+=ids.size()<obs.cities.size();
            auto opts=ahc045_treecut_flat::options(ids.size(),na,local);
            if(opts.empty())continue;
            const Mask old=(Mask(1)<<na)-1;
            auto compare=[&](auto cut){
                auto [x,y]=obs.tree[edge_idx[cut.edge]];
                return std::tuple{m.cost[m.edge(x,y)],-std::popcount(cut.a^old),-cut.edge};
            };
            auto opt=*std::max_element(opts.begin(),opts.end(),[&](auto x,auto y){return compare(x)<compare(y);});
            auto [x,y]=obs.tree[edge_idx[opt.edge]];
            Offer z{a,b,obs.id,x,y,{}, {}, {}, {},0};
            for(int j=0;j<int(ids.size());++j)((opt.a>>j&1)?z.A:z.B).push_back(ids[j]);
            double now=0,base=0;
            auto orig=[&](int h){
                if(g[h].size()==2)return double(m.cost[m.edge(g[h][0],g[h][1])]);
                assert(known[h].size()+1==g[h].size());
                double price=0;for(auto [u,v]:known[h])price+=m.cost[m.edge(u,v)];
                return price;
            };
            base=orig(a)+orig(b);
            for(int j=0;j<int(local.size());++j)if(j!=opt.edge){
                auto [x0,y0]=local[j];assert((opt.a>>x0&1)==(opt.a>>y0&1));
                const auto [u,v]=obs.tree[edge_idx[j]];
                ((opt.a>>x0&1)?z.tree_a:z.tree_b).emplace_back(u,v);
                now+=m.cost[m.edge(u,v)];
            }
            assert(z.A.size()==g[a].size()&&z.B.size()==g[b].size());
            assert(z.tree_a.size()+1==z.A.size()&&z.tree_b.size()+1==z.B.size());
            z.merit=float(std::max(0.0,base-now));
            offers.push_back(std::move(z));
        }
    }
    std::sort(offers.begin(),offers.end(),[](const auto& a,const auto& b){
        return std::tuple{-a.merit,a.a,a.b,a.qi}<std::tuple{-b.merit,b.a,b.b,b.qi};
    });
    std::vector<unsigned char> used(m.m);
    int actions=0;
    for(auto& z:offers){
        if(used[z.a]||used[z.b])continue;
        if(Clock::now()>=stop)break;
        used[z.a]=used[z.b]=1;++actions;
        if constexpr(D2_REUSE==1){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
            std::cerr<<"D2REUSE "<<z.a<<' '<<z.b<<' '<<z.qi<<' '<<z.x<<' '<<z.y<<' '<<g[z.a].size();
            for(int k:g[z.a])std::cerr<<' '<<k;std::cerr<<'\n';
#endif
            g[z.a]=std::move(z.A);g[z.b]=std::move(z.B);
            known[z.a]=std::move(z.tree_a);known[z.b]=std::move(z.tree_b);
            if(exclude.size()==size_t(m.m))exclude[z.a]=exclude[z.b]=1;
        }
    }
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
    std::cerr<<"D2REUSERS "<<m.cut_tape.size()<<' '<<overlap<<' '<<exact<<' '<<superset<<' '
             <<offers.size()<<' '<<actions<<' '<<std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-begin).count()<<'\n';
#endif
}

static void late_pair_rescue(Model& m,std::vector<std::vector<int>>& g,std::vector<Edges>& known,std::vector<unsigned char>* changed=nullptr){
    using C=certified_mst::Clock;
    const auto began=C::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(3+m.anchor_keep),began+std::chrono::milliseconds(SB_LATE_MS));
    if(C::now()>=stop)return;
    std::vector<int> a,b;
    for(int h=0;h<m.m;++h)if(g[h].size()==1)a.push_back(h);else if(g[h].size()==2||(SB_LATE_LEAVES&&g[h].size()<=size_t(m.limit)&&!known[h].empty()))b.push_back(h);
    if(a.empty()||b.empty())return;
    auto ix=m.inequalities;std::sort(ix.begin(),ix.end());ix.erase(std::unique(ix.begin(),ix.end()),ix.end());
    struct Triangle{int A,B,u,v,w,old,left,right,r;float value;};
    struct Offer{int A,B,city,in_pair,why;float score;};
    std::vector<Offer> moves;
    std::vector<Triangle> ask;
    auto compare=[&](int x,int y){return std::binary_search(ix.begin(),ix.end(),std::pair{x,y});};
    auto append=[&](const Triangle& t,bool left,bool right,int why){
        const float curr=m.cost[t.old];
        if(left||right){
            int v=left&&(!right||m.cost[t.left]<=m.cost[t.right])?t.w:t.v;
            int k=v==t.w?t.left:t.right;
            // All these offers are proved non-worsening. A positive ranking signal may
            // come from the canonical witness when calibrated distances are tied.
            const float merit=std::max(0.0f,curr-m.cost[k])+1.0f;
            moves.push_back({t.A,t.B,t.u,v,why,merit});
        }
    };
    bool can_use_larger=false;
    for(int B:b){
        if(C::now()>=stop)break;
        const bool pair=g[B].size()==2;
        can_use_larger|=!pair;
        std::vector<std::pair<int,int>> endpoints;
        if(pair)endpoints.emplace_back(g[B][0],g[B][1]);
        else {
            std::vector<int> degree(m.n);
            for(auto [x,y]:known[B]){++degree[x];++degree[y];}
            for(auto [x,y]:known[B]){
                if(degree[x]==1)endpoints.emplace_back(y,x);
                if(degree[y]==1)endpoints.emplace_back(x,y);
            }
        }
        std::vector<Triangle> near;
        for(auto [v,w]:endpoints){
        if(C::now()>=stop)break;
        const int old=m.edge(v,w);
        for(int A:a){
            int u=g[A][0],left=m.edge(u,v),right=m.edge(u,w);
            // Rectangular bounds are honest even before any query.
            const bool lknown=m.upper[left]<m.lower[old]||compare(old,left);
            const bool rknown=pair&&(m.upper[right]<m.lower[old]||compare(old,right));
            if(lknown||rknown){append({A,B,u,v,w,old,left,right,0,0},lknown,rknown,0);continue;}
            const bool lbad=m.lower[left]>=m.upper[old]||compare(left,old);
            const bool rbad=!pair||m.lower[right]>=m.upper[old]||compare(right,old);
            if(lbad&&rbad)continue;
            const float x=lbad?1e9:m.cost[left],y=rbad?1e9:m.cost[right];
            const float close=std::min(x,y),both=std::max(m.cost[left],m.cost[right]);
            const float uncertainty=m.upper[old]-m.lower[old]+m.upper[close==x?left:right]-m.lower[close==x?left:right];
            const float merit=(m.cost[old]-close)+0.24f*(m.cost[old]-both)+0.16f*uncertainty;
            if(merit<-0.12f*m.width)continue;
            near.push_back({A,B,u,v,w,old,left,right,0,merit});
        }
        }
        std::sort(near.begin(),near.end(),[](auto x,auto y){
            return std::tuple{-x.value,x.A,x.v,x.w}<std::tuple{-y.value,y.A,y.v,y.w};});
        for(int i=0;i<std::min(pair?5:8,int(near.size()));++i)ask.push_back(near[i]);
    }
    std::vector<int> seen_a(m.m),seen_b(m.m);
    const int initial=m.used, prior=moves.size();
    int left_abs=0;
    const int end_total=std::min(m.budget,m.used+SB_LATE_Q);
    const int reserve=can_use_larger?std::min(16,(end_total-m.used)/5):0;
    const int end_query=end_total-reserve;
    while(m.used<end_query&&!ask.empty()&&C::now()<stop){
        int choice=0;
        auto value=[&](const Triangle& z){return z.value-m.width*(0.12f*seen_a[z.A]+0.19f*seen_b[z.B]);};
        for(int j=1;j<(int)ask.size();++j)if(value(ask[j])>value(ask[choice]))choice=j;
        std::vector<Triangle> pack;
        auto take=[&](int i){
            auto z=ask[i];pack.push_back(z);++seen_a[z.A];
            if(i+1!=(int)ask.size())ask[i]=ask.back();ask.pop_back();
        };
        take(choice);
        const auto t=pack.front();
        const int k=std::min({m.limit-2,SB_LATE_PACK,5});
        while((int)pack.size()<k){
            int a=-1;
            for(int i=0;i<(int)ask.size();++i)if(ask[i].B==t.B&&ask[i].v==t.v&&ask[i].w==t.w)
                if(a<0||value(ask[i])>value(ask[a]))a=i;
            if(a<0||value(ask[a])<-0.16f*m.width)break;
            take(a);
        }
        ++seen_b[t.B];
        std::vector<int> vertices{t.v,t.w};
        for(auto z:pack)vertices.push_back(z.u);
        auto resp=m.query(vertices,false,false);
        std::array<std::vector<int>,8> adj;
        for(auto [x,y]:resp){
            int i=std::find(vertices.begin(),vertices.end(),x)-vertices.begin();
            int j=std::find(vertices.begin(),vertices.end(),y)-vertices.begin();
            assert(i<(int)vertices.size()&&j<(int)vertices.size());
            adj[i].push_back(j);adj[j].push_back(i);
        }
        int par[8];std::fill(par,par+8,-1);
        auto dfs=[&](auto&& rec,int i,int p)->void{
            par[i]=p;for(auto j:adj[i])if(j!=p)rec(rec,j,i);
        };
        dfs(dfs,0,-2);
        assert(par[1]>=0);
        if(par[1]!=0){
            int last=par[1],first=last;
            while(par[first]!=0)first=par[first];
            assert(first>=2&&last>=2);
            ++left_abs;
            if(g[t.B].size()>2)append(pack[first-2],true,false,1);
            else if(first==last)append(pack[first-2],true,true,1);
            else {append(pack[first-2],true,false,1);append(pack[last-2],false,true,1);}
        }
    }
    if(moves.empty()){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
        std::cerr<<"LATEPAIR "<<prior<<' '<<m.used-initial<<' '<<left_abs<<" 0 0 0\n";
#endif
        return;
    }
    // A fresh clock check guards the optimizer when little wall time is left.
    if(C::now()>=m.stop-std::chrono::milliseconds(1))return;
    std::sort(moves.begin(),moves.end(),[](const auto& x,const auto& y){
        return std::tuple{-x.score,x.A,x.B,x.in_pair}<std::tuple{-y.score,y.A,y.B,y.in_pair};
    });
    std::vector<ahc045_match::Edge> edges;
    std::vector<int> greedy;std::vector<unsigned char> busy(m.m);
    for(int i=0;i<(int)moves.size();++i){
        auto& z=moves[i];
        edges.push_back({z.A,z.B,std::max<int64_t>(1,std::llround(1024*z.score))});
        if(!busy[z.A]&&!busy[z.B]){busy[z.A]=busy[z.B]=1;greedy.push_back(i);}
    }
    auto exact=ahc045_match::solve(m.m,m.m,edges,true);
    auto sum=[&](const std::vector<int>& r){
        int64_t z=0;for(int i:r)z+=edges[i].w;return z;
    };
    assert(sum(exact)>=sum(greedy));
    const std::vector<int>& chosen=SB_LATE==3?greedy:exact;
    int applied=0,certs=0;
    for(int i:chosen){
        auto z=moves[i];
        assert(g[z.A].size()==1&&g[z.A][0]==z.city);
        int j=std::find(g[z.B].begin(),g[z.B].end(),z.in_pair)-g[z.B].begin();
        assert(j<(int)g[z.B].size());
        const bool pair=g[z.B].size()==2;
        Edges replacement;
        if(!pair){
            if(m.used>=end_total||C::now()+std::chrono::milliseconds(2)>=m.stop)continue;
            auto trial=g[z.B];trial[j]=z.city;
            // Membership changes only after its own full MST query. In the shadow,
            // perform the same query but leave memberships and all tree outputs unchanged.
            replacement=m.query(trial,false,false);++certs;
        }
        if constexpr(SB_LATE==1||SB_LATE==3){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
            std::cerr<<"LATEACTION "<<z.A<<' '<<z.B<<' '<<z.city<<' '<<z.in_pair<<' '
                     <<g[z.B].size()<<' '<<z.why<<'\n';
#endif
            if(changed)(*changed)[z.A]=(*changed)[z.B]=1;
        std::swap(g[z.A][0],g[z.B][j]);
            known[z.B]=std::move(replacement);known[z.A].clear();++applied;
        }
    }
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
    std::cerr<<"LATEPAIR "<<prior<<' '<<m.used-initial<<' '<<left_abs<<' '<<greedy.size()<<' '
      <<exact.size()<<' '<<chosen.size()<<' '<<sum(greedy)<<' '<<sum(exact)<<' '
      <<std::chrono::duration_cast<std::chrono::nanoseconds>(C::now()-began).count()<<' '
      <<applied<<' '<<certs<<'\n';
#endif
}

// AHC045 query allocation: provenance-preserving small group compression,
// and spending saved (or diverted) queries on multi-edge certifications.
namespace qflow045 {
using G=std::vector<std::vector<int>>;
using P=std::vector<std::vector<std::array<int,2>>>;
using Clock=certified_mst::Clock;
struct Flow{
    int early=0,boundary=0,small=0,adapt=0,late=0,tree=0;
    int target0=0,free_before=0,reserve=0,mandatory=0;
    int passive=0,far_queries=0,packed_far=0,near_q=0,near_solved=0,near_changes=0,direct=0;
    int cat=0,scored=0,windows=0,refuted=0,changed=0,shadow=0,core_q=0,core_changes=0;
    int64_t prepared=0,priced=0,tree_us=0;
};
struct DSU{
    int p[15];
    DSU(){std::iota(p,p+15,0);}
    int r(int v){while(v!=p[v])v=p[v]=p[p[v]];return v;}
    bool link(int a,int b){a=r(a);b=r(b);if(a==b)return false;p[a]=b;return true;}
};
static Edges restrict_tree(const Edges& T,const std::vector<int>& S){
    Edges E;E.reserve(S.size()-1);
    for(auto [a,b]:T)if(std::binary_search(S.begin(),S.end(),a)&&std::binary_search(S.begin(),S.end(),b))E.emplace_back(a,b);
    if(E.size()+1!=S.size())E.clear();
    return E;
}
static bool strict_separation(const Model& m,const std::vector<int>& A,const std::vector<int>& B,float threshold){
    if(A.size()+B.size()>size_t(m.limit))return false;
    for(int x:A)for(int y:B)if(m.lower[m.edge(x,y)]<=threshold)return false;
    return true;
}
static float upper_bottleneck(const Model& m,const std::vector<int>& S){
    float d[15],out=0;
    const int n=S.size();assert(n<=m.limit&&n>=1);
    std::fill_n(d,n,1e9f);d[0]=0;
    unsigned used=0;
    for(int j=0;j<n;++j){
        int at=-1;
        for(int i=0;i<n;++i)if(!(used>>i&1)&&(at<0||d[i]<d[at]))at=i;
        used|=1u<<at;out=std::max(out,d[at]);
        for(int i=0;i<n;++i)if(!(used>>i&1))d[i]=std::min(d[i],m.upper[m.edge(S[at],S[i])]);
    }
    return out;
}
struct Split{bool valid=false;uint32_t mask=0;int edge=-1;float merit=0;};
static Split pair_split(const Model& m,const Edges& ret,const std::vector<int>& U,int na,
                        unsigned base){
    const int n=U.size(),nb=n-na;
    assert(n<=m.limit&&n>=4&&na>=2&&nb>=2);
    std::array<std::pair<int,int>,15> edges{};
    int local_id[15],at[15],i0=0,i1=na;
    for(int i=0;i<n;++i){
        int t=(base>>i&1U)?i0++:i1++;
        local_id[i]=t;at[t]=i;
    }
    assert(i0==na&&i1==n);
    for(int i=0;i<int(ret.size());++i){
        auto [u,v]=ret[i];
        int x=int(std::lower_bound(U.begin(),U.end(),u)-U.begin());
        int y=int(std::lower_bound(U.begin(),U.end(),v)-U.begin());
        assert(x<n&&y<n&&x!=y&&U[x]==u&&U[y]==v);
        edges[i]={local_id[x],local_id[y]};
    }
    auto cuts=ahc045_treecut_flat::options(n,na,std::span<const std::pair<int,int>>(edges.data(),n-1));
    Split best;int hm=std::numeric_limits<int>::max();
    for(auto c:cuts){
        auto [a,b]=edges[c.edge];
        assert((a<na)!=(b<na));
        unsigned mask=0;
        for(int i=0;i<n;++i)if(c.a>>i&1U)mask|=1U<<at[i];
        assert(mask!=base);
        const float w=m.length(U[at[a]],U[at[b]]);
        int h=std::popcount(base^mask);
        if(!best.valid||std::tuple{w,-h,-c.edge}>std::tuple{best.merit,-hm,-best.edge}){best={true,mask,c.edge,w};hm=h;}
    }
    return best;
}
static void small(Model& m,G& G0,std::vector<Edges>& known,Flow& f){
    int n=m.n,mm=m.m,L=m.limit,missing=f.mandatory;
    G sets=G0;
    for(auto& s:sets)std::sort(s.begin(),s.end());
    const auto t0=Clock::now();
    const auto until=std::min(m.stop-std::chrono::milliseconds(360),t0+std::chrono::milliseconds(36));
    auto eligible=[&](int g){return sets[g].size()>=3&&int(sets[g].size())<=L&&known[g].empty();};
    auto store=[&](int i,Edges e){
        assert(eligible(i) && e.size()+1==sets[i].size() && missing>0);
        known[i]=std::move(e);--missing;
    };
    if constexpr(QF_PACK!=0){
        std::vector<int> who(n);
        for(int g=0;g<mm;++g)for(int x:sets[g])who[x]=g;
        std::vector<int> cnt(mm),gs;
        for(const auto& r:m.qf_tape){
            gs.clear();
            for(int v:r.cities){int g=who[v];if(!cnt[g]++)gs.push_back(g);}
            for(int g:gs){
                if(eligible(g)&&cnt[g]==int(sets[g].size())){
                    auto T=restrict_tree(r.tree,sets[g]);
                    if(!T.empty()){++f.passive;store(g,std::move(T));}
                }
                cnt[g]=0;
            }
        }
        auto group_near=[&](int a,int b){
            float z=1e9;
            for(int u:sets[a])for(int v:sets[b])z=std::min(z,m.length(u,v));
            return z;
        };
        if constexpr(QF_PACK>=2){
            // Near pair: cut the *true* union tree at a cardinality preserving
            // edge crossing the old partition. This is a proved improvement,
            // not just a guess about which groups should join.
            const auto narrow=std::min(until,Clock::now()+std::chrono::milliseconds(17));
            using Pair=std::tuple<float,int,int>;
            std::vector<Pair> pair;
            std::vector<std::array<float,2>> stat(mm,{1e9f,0.f});
            for(int g=0;g<mm;++g)if(eligible(g)&&sets[g].size()+3<=size_t(L)){
                auto [val,T]=m.mst(sets[g],true);float z=0;
                for(auto [u,v]:T)z=std::max(z,m.length(u,v));
                stat[g]={float(val),z};
            }
            for(int i=0;i<mm&&Clock::now()<narrow;++i)if(stat[i][0]<1e8f)
                for(int j=0;j<i;++j)if(stat[j][0]<1e8f&&sets[i].size()+sets[j].size()<=size_t(L)){
                    const float d=group_near(i,j);
                    if(d>1.25f*m.width)continue;
                    // Only spend a query on potential repartitions with a plausible
                    // long cut; a distant certifiable pair belongs in the far arm.
                    float rank=std::max(stat[i][1],stat[j][1])-d+.2f*std::min(stat[i][1],stat[j][1]);
                    if(rank>0)pair.emplace_back(-rank,i,j);
                }
            std::sort(pair.begin(),pair.end());
            std::vector<unsigned char> done(mm);
            const int cap=QF_PACK==3?mm:std::max(8,missing/4);
            int failed=0;
            for(auto [rank,a,b]:pair){
                if(f.near_q>=cap||failed>std::max(3,f.near_q/5)||Clock::now()>=narrow||m.used+missing>=m.budget)break;
                if(done[a]||done[b]||!eligible(a)||!eligible(b))continue;
                done[a]=done[b]=1;
                std::vector<int> U;
                std::set_union(sets[a].begin(),sets[a].end(),sets[b].begin(),sets[b].end(),std::back_inserter(U));
                unsigned old=0;
                for(int i=0;i<int(U.size());++i)if(std::binary_search(sets[a].begin(),sets[a].end(),U[i]))old|=1u<<i;
                const int before=missing;
                const auto res=m.query(U,false);
                ++f.near_q;
                const auto cut=pair_split(m,res,U,sets[a].size(),old);
                if(cut.valid){
                    std::vector<int> A,B;Edges x,y;
                    for(int i=0;i<int(U.size());++i)((cut.mask>>i&1)?A:B).push_back(U[i]);
                    for(int i=0;i<int(res.size());++i)if(i!=cut.edge){
                        auto [u,v]=res[i];bool k=std::binary_search(A.begin(),A.end(),u);
                        assert(k==std::binary_search(A.begin(),A.end(),v));
                        (k?x:y).push_back({u,v});
                    }
#ifdef QFLOW_AUDIT
                    auto [x0,y0]=res[cut.edge];
                    std::cerr<<"QFPAIR "<<m.used<<' '<<a<<' '<<b<<' '<<old<<' '<<cut.mask<<' '<<x0<<' '<<y0<<'\n';
#endif
                    store(a,std::move(x));store(b,std::move(y));
                    if(A!=sets[a])++f.near_changes;
                    sets[a]=A;sets[b]=B;G0[a]=std::move(A);G0[b]=std::move(B);
                }else{
                    for(int g:{a,b}){
                        auto E=restrict_tree(res,sets[g]);
                        if(!E.empty())store(g,std::move(E));
                    }
                }
                f.near_solved+=before-missing;failed+=before==missing;
            }
        }
        // Robust compression: every one of the groups is internally connected
        // by its bottleneck upper bound *before* any cross edge is eligible.
        if(L>=6){
            std::vector<int> left;
            std::vector<float> bottleneck(mm);
            for(int i=0;i<mm;++i)if(eligible(i)&&sets[i].size()+3<=size_t(L)){
                left.push_back(i);bottleneck[i]=upper_bottleneck(m,sets[i]);
            }
            std::stable_sort(left.begin(),left.end(),[&](int a,int b){
                return std::pair{-int(sets[a].size()),a}<std::pair{-int(sets[b].size()),b};
            });
            for(int root:left){
                if(Clock::now()>=until)break;
                if(!eligible(root))continue;
                std::vector<int> pick{root};
                int total=sets[root].size();
                for(int j:left)if(total+3<=L&&j!=root&&eligible(j)&&total+int(sets[j].size())<=L){
                    if(std::find(pick.begin(),pick.end(),j)!=pick.end())continue;
                    if(std::all_of(pick.begin(),pick.end(),[&](int i){
                        return strict_separation(m,sets[i],sets[j],std::max(bottleneck[i],bottleneck[j]));
                    })){
                        pick.push_back(j);total+=sets[j].size();
                    }
                }
                if(pick.size()<2)continue;
                std::vector<int> U;
                for(int g:pick)U.insert(U.end(),sets[g].begin(),sets[g].end());
                std::sort(U.begin(),U.end());assert(m.used+missing<=m.budget);
                const auto T=m.query(U,false);
#ifdef QFLOW_AUDIT
                std::cerr<<"QFPACK "<<m.used;
                for(int i:pick)std::cerr<<' '<<sets[i].size();
                std::cerr<<'\n';
#endif
                for(int i:pick){
                    auto e=restrict_tree(T,sets[i]);assert(!e.empty());
                    store(i,std::move(e));
                }
                ++f.far_queries;f.packed_far+=pick.size();
            }
        }
    }
    // The mandatory work cannot be traded for exploratory probes.
    for(int g=0;g<mm;++g)if(eligible(g)){
        assert(m.used<m.budget);
        store(g,m.query(G0[g],false));++f.direct;
    }
    assert(!missing);
    f.small=m.used;
    f.prepared=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-t0).count();
}

struct Win{
    int h=-1;
    std::vector<int> s,slot;
    float fast=0,val=0,cut=0;
};
static P simple_panel(const Model& m){
    P out(4,std::vector<std::array<int,2>>(m.n));
    uint64_t state=0xef555146f4a5cdd3ULL;
    auto step=[&](){state^=state<<13;state^=state>>7;state^=state<<17;return state;};
    for(int i=0;i<m.n;++i){
        const auto box=m.pos[i];
        int L[2]{box.lx,box.ly},R[2]{box.rx,box.ry};
        for(int xy=0;xy<2;++xy){
            int a[4]{1,3,5,7};
            for(int j=3;j>0;--j)std::swap(a[j],a[step()%(j+1)]);
            for(int j=0;j<4;++j)out[j][i][xy]=L[xy]+(R[xy]-L[xy])*a[j]/8;
        }
    }
    return out;
}
static void eval(Win& w,const Model& m,const Edges& e,const P& panel){
    std::array<std::pair<int,int>,15> local{};
    const int n=w.s.size();int E=w.slot.size();
    for(int i=0;i<E;++i){
        auto [x,y]=e[w.slot[i]];
        int a=std::lower_bound(w.s.begin(),w.s.end(),x)-w.s.begin();
        int b=std::lower_bound(w.s.begin(),w.s.end(),y)-w.s.begin();
        if(a>b)std::swap(a,b);
        assert(0<=a&&a<b&&b<n&&w.s[a]==std::min(x,y)&&w.s[b]==std::max(x,y));
        local[i]={a,b};
    }
    float aggregate=0,positive=0,cuts=0;
    for(auto& s:panel){
        multi_cut045::Matrix d{};
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
            const auto a=s[w.s[i]],b=s[w.s[j]];
            int dx=a[0]-b[0],dy=a[1]-b[1];
            d[i*15+j]=int(std::sqrt(double(dx*dx+dy*dy)));
        }
        auto ans=multi_cut045::predict(d,n);
        int sum=0,k=0;
        for(int j=0;j<E;++j){
            auto [a,b]=local[j];
            sum+=d[a*15+b];k+=!ans.kept[a*15+b];
        }
        for(int j=0;j<n-1;++j)sum-=ans.tree[j].w;
        assert(sum>=0);
        aggregate+=sum;positive+=sum>0;cuts+=k;
    }
    w.val=aggregate/panel.size();w.cut=cuts/panel.size();
    if constexpr(QF_TAIL==2)w.val+=0.007f*m.width*std::max(0.0f,w.cut-1);
}
static void treelets(Model& m,const G& g,std::vector<Edges>& known,Flow& f,const P& cached){
    const int n=m.n,L=m.limit;
    const auto start=Clock::now();
    const auto until=std::min(m.stop-std::chrono::milliseconds(8),start+std::chrono::milliseconds(55));
    if(m.used>=m.budget||start+std::chrono::milliseconds(3)>=until)return;
    std::set<std::vector<int>> seen;
    for(const auto& r:m.qf_tape){
        auto s=r.cities;std::sort(s.begin(),s.end());seen.insert(std::move(s));
    }
    std::vector<std::vector<std::pair<int,int>>> adj(n);
    std::vector<int> parent(n,-1),depth(n),pslot(n,-1),mark(n,-1);
    for(int h=0;h<m.m;++h)if(int(g[h].size())>L){
        assert(known[h].size()+1==g[h].size());
        for(int j=0;j<int(known[h].size());++j){
            auto [a,b]=known[h][j];adj[a].emplace_back(b,j);adj[b].emplace_back(a,j);
        }
        auto go=[&](auto&& recurse,int u,int p,int k)->void{
            parent[u]=p;pslot[u]=k;
            for(auto [v,j]:adj[u])if(v!=p){depth[v]=depth[u]+1;recurse(recurse,v,u,j);}
        };
        go(go,g[h][0],-1,-1);
    }
    const auto prep=std::min(until,start+std::chrono::milliseconds(22));
    std::vector<Win> W;
    int tag=0;
    auto grow=[&](int h,int a,std::vector<int> s,float v){
        ++tag;
        for(int u:s)mark[u]=tag;
        std::vector<int> border;
        for(int u:s)for(auto [p,j]:adj[u])if(mark[p]!=tag)border.push_back(p);
        float extra=0;
        while(int(s.size())<L&&!border.empty()){
            auto merit=[&](int x){return std::pair{m.length(a,x),x};};
            auto it=std::min_element(border.begin(),border.end(),[&](int x,int y){return merit(x)<merit(y);});
            int u=*it;*it=border.back();border.pop_back();
            if(mark[u]==tag)continue;
            float chord=1e9f,longest=0;
            for(int p:s)chord=std::min(chord,m.lower[m.edge(p,u)]);
            for(auto [p,j]:adj[u])if(mark[p]==tag)longest=std::max(longest,m.length(p,u));
            extra+=std::max(0.f,longest-chord);
            mark[u]=tag;s.push_back(u);
            for(auto [p,j]:adj[u])if(mark[p]!=tag)border.push_back(p);
        }
        if(s.size()!=size_t(L))return;
        std::sort(s.begin(),s.end());
        if(!seen.insert(s).second)return;
        Win q;q.h=h;q.s=std::move(s);q.slot.reserve(L-1);
        for(int u:q.s)for(auto [v,j]:adj[u])if(mark[v]==tag&&u<v)q.slot.push_back(j);
        assert(q.slot.size()==size_t(L-1));
        q.fast=v+0.25f*extra;
        W.push_back(std::move(q));
    };
    for(int h=0;h<m.m&&Clock::now()<prep;++h)if(int(g[h].size())>L){
        auto& s=g[h];
        for(int a:s){
            if(Clock::now()>=prep)break;
            grow(h,a,{a},0.0f);
            const int k=std::min(9,int(s.size()));
            int near[12];
            iq045::nearest<12>(s.size(),-1,k,[&](int i){return m.length(a,s[i]);},near);
            std::vector<int> best;
            float best_v=0;
            for(int i=0;i<k;++i){
                int b=s[near[i]];if(b==a||parent[a]==b||parent[b]==a)continue;
                int x=a,y=b;float worst=0;
                std::vector<int> path;
                while(x!=y&&int(path.size())<L){
                    if(depth[x]<depth[y])std::swap(x,y);
                    path.push_back(x);
                    assert(parent[x]>=0);
                    worst=std::max(worst,m.upper[m.edge(x,parent[x])]);x=parent[x];
                }
                if(x!=y||int(path.size())>=L)continue;
                path.push_back(x);
                const float score=(worst-m.lower[m.edge(a,b)])/(1.f+0.14f*path.size());
                if(score>best_v)best_v=score,best=std::move(path);
            }
            if(!best.empty())grow(h,a,std::move(best),best_v);
        }
    }
    f.cat=W.size();
    if(W.empty())return;
    std::sort(W.begin(),W.end(),[](auto& a,auto& b){
        if(a.fast!=b.fast)return a.fast>b.fast;
        return a.s<b.s;
    });
    const auto fit0=Clock::now();
    P hold;const P& panel=cached.size()>=2?cached:(hold=simple_panel(m));
    const auto fit_end=std::min(until-std::chrono::milliseconds(5),fit0+std::chrono::milliseconds(24));
    int cap=std::min(int(W.size()),std::max(128,(m.budget-m.used)*20));
    for(int i=0;i<cap&&Clock::now()<fit_end;++i){
        eval(W[i],m,known[W[i].h],panel);++f.scored;
    }
    W.resize(f.scored);
    std::sort(W.begin(),W.end(),[](auto& a,auto& b){
        if(a.val!=b.val)return a.val>b.val;
        if(a.cut!=b.cut)return a.cut>b.cut;
        return a.s<b.s;
    });
    std::vector<unsigned char> used(n);
    for(auto& w:W){
        if(m.used>=m.budget||Clock::now()>=until||w.val<2)break;
        if(std::any_of(w.s.begin(),w.s.end(),[&](int v){return used[v]!=0;}))continue;
        for(int v:w.s)used[v]=1;
        auto ret=m.query(w.s,false);
        auto& T=known[w.h];
        int gone=0;
        for(int j:w.slot){
            const auto [a,b]=T[j];
            gone+=std::none_of(ret.begin(),ret.end(),[&](auto e){return e==std::pair{a,b}||e==std::pair{b,a};});
        }
        ++f.windows;f.refuted+=gone;f.changed+=gone>0;
#ifdef QFLOW_AUDIT
        std::cerr<<"QFTREE "<<w.h<<' '<<m.used<<' '<<gone;
        for(int j:w.slot)std::cerr<<' '<<T[j].first<<' '<<T[j].second;
        std::cerr<<'\n';
#endif
        for(int i=0;i<int(w.slot.size());++i)T[w.slot[i]]=ret[i];
    }
    f.priced=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-fit0).count();
    f.tree_us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
}
}

// Exact small-forest change paid for by saved questions, not by dropping
// any mandatory MST or accepting a proxy improvement as fact.
namespace qf_repart045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
using P=std::vector<std::vector<std::array<int,2>>>;
struct Offer {
    int a,b;std::vector<int> cities;
    unsigned old=0;
    float near=0,expected=0;
    int matches=0,tested=0;
};
static std::vector<int> pack(const std::vector<int>& A,const std::vector<int>& B){
    std::vector<int> q=A;q.insert(q.end(),B.begin(),B.end());std::sort(q.begin(),q.end());
    return q;
}
template<class W> static float predicted(Offer& w,const Model& m,int sa,W scale,bool local){
    const int n=w.cities.size();
    multi_cut045::Matrix matrix{};
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)matrix[15*i+j]=scale(w.cities[i],w.cities[j]);
    auto h=multi_cut045::predict(matrix,n);
    Edges E;
    for(int i=0;i<n-1;++i)E.emplace_back(w.cities[h.tree[i].a],w.cities[h.tree[i].b]);
    auto s=qflow045::pair_split(m,E,w.cities,sa,w.old);
    if(!s.valid)return 0;
    // Predicted cost of both *original* trees on the same coordinates,
    // never accumulated from the sampled union answer.
    int s0=0,s1=0;
    for(int h0=0;h0<2;++h0){
        int v[15],sz=0;
        for(int i=0;i<n;++i)if((w.old>>i&1U)==unsigned(h0))v[sz++]=i;
        int d[15],p=0;std::fill_n(d,sz,20000);d[0]=0;
        for(int i=0;i<sz;++i){
            int k=-1;
            for(int j=0;j<sz;++j)if(!(p>>j&1)&&(k<0||d[j]<d[k]))k=j;
            p|=1<<k;s0+=d[k];
            for(int j=0;j<sz;++j)if(!(p>>j&1)){
                int a=std::min(v[j],v[k]),b=std::max(v[j],v[k]);
                d[j]=std::min(d[j],matrix[15*a+b]);
            }
        }
    }
    const int mx=h.tree[s.edge].w;
    for(int i=0;i<n-1;++i)s1+=h.tree[i].w;
    assert(s0+mx>=s1);
    w.matches+=s0+mx>s1;
    return float(s0+mx-s1);
}
static int apply(Model& m,G& g,std::vector<Edges>& known,const P& cached,
                 std::vector<unsigned char>& excluded,qflow045::Flow& f){
    const auto start=Clock::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(9+m.anchor_keep),start+std::chrono::milliseconds(64));
    if(m.used>=m.budget||start+std::chrono::milliseconds(7)>=stop||m.limit<4)return 0;
    std::vector<int> who(m.n),pool;
    for(int h=0;h<m.m;++h)if(!excluded[h]&&g[h].size()>=2&&g[h].size()+2<=size_t(m.limit))
        for(int v:g[h]){who[v]=h;pool.push_back(v);}
    if(pool.size()<4)return 0;
    std::set<std::vector<int>> seen;
    for(const auto& o:m.qf_tape){
        auto s=o.cities;std::sort(s.begin(),s.end());seen.insert(std::move(s));
    }
    std::vector<unsigned char> made(size_t(m.m)*m.m);
    std::vector<Offer> offers;
    const auto fast=std::min(stop-std::chrono::milliseconds(5),start+std::chrono::milliseconds(18));
    for(int x:pool){
        if(Clock::now()>=fast)break;
        const int a=who[x];
        const int K=std::min(14,int(pool.size()));int near[14];
        iq045::nearest<14>(pool.size(),-1,K,[&](int j){return m.length(x,pool[j]);},near);
        for(int i=0;i<K;++i){
            const int y=pool[near[i]],b=who[y];
            if(a==b||g[a].size()+g[b].size()>size_t(m.limit))continue;
            const int u=std::min(a,b),v=std::max(a,b),id=u*m.m+v;
            if(made[id])continue;made[id]=1;
            Offer q{u,v,pack(g[u],g[v]),0,m.length(x,y),0,0,0};
            if(seen.contains(q.cities))continue;
            for(int k=0;k<int(q.cities.size());++k)
                if(who[q.cities[k]]==u)q.old|=1u<<k;
            q.expected=predicted(q,m,g[u].size(),[&](int a,int b){return int(m.length(a,b));},true);
            q.matches=0;
            offers.push_back(std::move(q));
        }
    }
    std::sort(offers.begin(),offers.end(),[](const auto& a,const auto& b){
        return std::tuple{-a.expected,a.near,a.a,a.b}<std::tuple{-b.expected,b.near,b.a,b.b};
    });
    P tmp;const auto& P0=cached.size()>=2?cached:(tmp=qflow045::simple_panel(m));
    const auto price_end=std::min(stop-std::chrono::milliseconds(7),Clock::now()+std::chrono::milliseconds(24));
    int tested=0;
    for(auto& z:offers){
        if(Clock::now()>=price_end||tested==std::max(120,(m.budget-m.used)*8))break;
        ++tested;
        float e=0;
        for(const auto& sample:P0){
            e+=predicted(z,m,g[z.a].size(),[&](int a,int b){
                const int dx=sample[a][0]-sample[b][0],dy=sample[a][1]-sample[b][1];
                return int(std::sqrt(double(dx*dx+dy*dy)));
            },true);
        }
        z.tested=P0.size();z.expected=e/P0.size();
    }
    const int proposed=offers.size();
    offers.resize(tested);
    std::sort(offers.begin(),offers.end(),[](const auto& a,const auto& b){
        return std::tuple{-a.expected,-a.matches,a.near,a.a,a.b}<std::tuple{-b.expected,-b.matches,b.near,b.a,b.b};
    });
    int probes=0,changes=0,limit=std::min(m.budget,m.used+64);
    for(auto& q:offers){
        if(m.used>=limit||Clock::now()>=stop||q.expected<std::max(10.f,0.027f*m.width))break;
        if(excluded[q.a]||excluded[q.b])continue;
        if(q.matches*2<q.tested)continue;
        auto ret=m.query(q.cities,false);
        ++probes;
        auto choice=qflow045::pair_split(m,ret,q.cities,g[q.a].size(),q.old);
        if(!choice.valid)continue;
        assert(choice.mask!=q.old);
        const auto [x,y]=ret[choice.edge];
        G of(2);std::array<Edges,2> T;
        for(int j=0;j<int(q.cities.size());++j)
            of[1-(choice.mask>>j&1U)].push_back(q.cities[j]);
        for(int j=0;j<int(ret.size());++j)if(j!=choice.edge){
            auto [a,b]=ret[j];
            int h=std::binary_search(of[0].begin(),of[0].end(),a)?0:1;
            assert(std::binary_search(of[h].begin(),of[h].end(),b));
            T[h].emplace_back(a,b);
        }
#ifdef QFLOW_AUDIT
        std::cerr<<"QFREPART "<<m.used<<' '<<q.a<<' '<<q.b<<' '<<q.old<<' '<<choice.mask<<' '<<x<<' '<<y<<'\n';
#endif
        for(int j=0;j<2;++j){
            const int h=j?q.b:q.a;
            assert(of[j].size()==g[h].size()&&T[j].size()+1==of[j].size());
            g[h]=std::move(of[j]);known[h]=std::move(T[j]);excluded[h]=1;
        }
        ++changes;
    }
    f.core_changes+=changes;
#ifdef QFLOW_AUDIT
    std::cerr<<"QF2INFO "<<proposed<<' '<<tested<<' '<<probes<<' '<<changes<<'\n';
#endif
    return probes;
}
}

// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-query-flow
// MIT. A fixed-quota three-piece rearrangement certified by one MST reply.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <span>
#include <tuple>
#include <utility>
#include <vector>
namespace ahc_three_cut {
struct Choice {
    int a=-1,b=-1;
    std::array<unsigned,3> mask{};
};
inline Choice choose(std::span<const std::pair<int,int>> tree,
                  const std::array<unsigned,3>& old,std::span<const float> key) {
    int n=tree.size()+1;
    assert(3<=n&&n<=15&&tree.size()==key.size());
    const unsigned total=(1U<<n)-1;
    assert((old[0]|old[1]|old[2])==total&&std::popcount(old[0])+std::popcount(old[1])+std::popcount(old[2])==n);
    int which[15],degree[15]{},q[3]{},id[14]{};
    std::array<std::array<std::pair<int,int>,15>,15> adj;
    std::array<unsigned,14> cut{};
    for(int i=0;i<n;++i)for(int j=0;j<3;++j)if(old[j]>>i&1U){which[i]=j;++q[j];}
    for(int j=0;j<n-1;++j){
        auto [a,b]=tree[j];assert(0<=a&&a<n&&0<=b&&b<n&&a!=b);
        adj[a][degree[a]++]={b,j};adj[b][degree[b]++]={a,j};
        const int x=which[a],y=which[b];
        if(x!=y)id[j]=1<<(x+y-1);
    }
    auto dfs=[&](auto&& self,int a,int p)->unsigned{
        unsigned s=1U<<a;
        for(int i=0;i<degree[a];++i){
            auto [b,j]=adj[a][i];if(b==p)continue;
            cut[j]=self(self,b,a);s|=cut[j];
        }
        return s;
    };
    const unsigned seen=dfs(dfs,0,-1);assert(seen==total);
    Choice best;float rank=-1;int closeness=-1;
    for(int i=0;i<n-1;++i)if(id[i])for(int j=0;j<i;++j)if(id[j]&&id[j]!=id[i]){
        const unsigned x=cut[i],y=cut[j],z=x&y;
        std::array<unsigned,3> cc;
        if(!z)cc={x,y,total^x^y};
        else if(z==x)cc={x,y^x,total^y};
        else {assert(z==y);cc={y,x^y,total^x};}
        int have[3];for(int i=0;i<3;++i)have[i]=std::popcount(cc[i]);
        const float v=key[i]+key[j];
        if(best.a>=0&&v<rank)continue;
        int perm[3]{0,1,2};
        do{
            if(have[perm[0]]!=q[0]||have[perm[1]]!=q[1]||have[perm[2]]!=q[2])continue;
            std::array<unsigned,3> s{cc[perm[0]],cc[perm[1]],cc[perm[2]]};
            if(s==old)continue;
            const int order=std::popcount(s[0]&old[0])+std::popcount(s[1]&old[1])+std::popcount(s[2]&old[2]);
            if(best.a<0||v>rank||(v==rank&&order>closeness)){rank=v;closeness=order;best={j,i,s};}
        }while(std::next_permutation(perm,perm+3));
    }
    return best;
}
} // namespace ahc_three_cut
namespace qf_three045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
using P=std::vector<std::vector<std::array<int,2>>>;
struct Offer{
    std::array<int,3> g;
    std::array<unsigned,3> old{};
    std::vector<int> ids;
    float near=0,value=0;
    int gain=0;
};
template<class Cost>
static float price(Offer& o,const std::vector<Edges>& known,Cost w,bool sample){
    const auto& u=o.ids;
    const int n=u.size();multi_cut045::Matrix m{};
    for(int a=0;a<n;++a)for(int b=a+1;b<n;++b)m[a*15+b]=w(u[a],u[b]);
    const auto R=multi_cut045::predict(m,n);
    std::pair<int,int> q[15];float t[15];
    int W=0,prior=0;
    for(int i=0;i<n-1;++i){auto z=R.tree[i];q[i]={z.a,z.b};t[i]=z.w;W+=z.w;}
    auto x=ahc_three_cut::choose({q,size_t(n-1)},o.old,{t,size_t(n-1)});
    if(x.a<0)return 0;
    for(int j=0;j<3;++j)for(auto [a,b]:known[o.g[j]])prior+=w(a,b);
    const int z=prior-W+int(t[x.a])+int(t[x.b]);
    assert(z>=0);
    o.gain+=sample&&z>0;
    return float(z);
}
static int run(Model& m,G& g,std::vector<Edges>& known,const P& cached,std::vector<unsigned char>& excluded,
               qflow045::Flow& f){
    const auto start=Clock::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(12+m.anchor_keep),start+std::chrono::milliseconds(45));
    if(m.used>=m.budget||m.limit<6||start+std::chrono::milliseconds(8)>=stop)return 0;
    std::vector<int> groups;
    std::vector<std::pair<int,int>> centroid(m.m);
    for(int j=0;j<m.m;++j)if(!excluded[j]&&g[j].size()>=2&&g[j].size()+4<=size_t(m.limit)){
        groups.push_back(j);
        assert(known[j].size()+1==g[j].size()||g[j].size()==2);
        if(known[j].empty())known[j]={{g[j][0],g[j][1]}};
        int a=0,b=0;for(int u:g[j]){a+=m.pos[u].x();b+=m.pos[u].y();}
        centroid[j]={a/int(g[j].size()),b/int(g[j].size())};
    }
    if(groups.size()<3)return 0;
    std::set<std::array<int,3>> seen;
    std::set<std::vector<int>> answered;
    for(const auto& z:m.qf_tape){
        auto t=z.cities;std::sort(t.begin(),t.end());answered.insert(std::move(t));
    }
    const auto pre=std::min(stop-std::chrono::milliseconds(6),start+std::chrono::milliseconds(17));
    std::vector<Offer> catalogue;
    for(int h:groups){
        if(Clock::now()>=pre)break;
        int ids[8];int k=std::min(8,int(groups.size()));
        iq045::nearest<8>(groups.size(),-1,k,[&](int i){
            auto [a,b]=centroid[h];auto [x,y]=centroid[groups[i]];int dx=a-x,dy=b-y;
            return float(dx*dx+dy*dy);
        },ids);
        auto dist=[&](int h0,int h1){
            auto [a,b]=centroid[h0];auto [x,y]=centroid[h1];return float(std::hypot(a-x,b-y));
        };
        for(int i=0;i<k;++i)if(groups[ids[i]]!=h)for(int j=0;j<i;++j)if(groups[ids[j]]!=h){
            int A=groups[ids[i]],B=groups[ids[j]];
            if(g[h].size()+g[A].size()+g[B].size()>size_t(m.limit))continue;
            std::array<int,3> c{h,A,B};std::sort(c.begin(),c.end());
            if(!seen.insert(c).second)continue;
            Offer o;o.g=c;
            for(int z:c)o.ids.insert(o.ids.end(),g[z].begin(),g[z].end());
            std::sort(o.ids.begin(),o.ids.end());
            if(answered.contains(o.ids))continue;
            for(int a=0;a<3;++a)for(int u:g[c[a]])o.old[a]|=1u<<int(std::lower_bound(o.ids.begin(),o.ids.end(),u)-o.ids.begin());
            o.near=dist(h,A)+dist(h,B);
            o.value=price(o,known,[&](int a,int b){return int(m.length(a,b));},false);
            catalogue.push_back(std::move(o));
        }
    }
    std::sort(catalogue.begin(),catalogue.end(),[](auto& a,auto& b){
        return std::tuple{-a.value,a.near,a.g}<std::tuple{-b.value,b.near,b.g};
    });
    P tmp;const auto& P0=cached.size()>=2?cached:(tmp=qflow045::simple_panel(m));
    const auto fit=std::min(stop-std::chrono::milliseconds(5),Clock::now()+std::chrono::milliseconds(20));
    int t=0;
    for(auto& o:catalogue){
        if(t>=240||Clock::now()>=fit)break;
        ++t;float z=0;
        for(const auto& s:P0)z+=price(o,known,[&](int a,int b){
            int x=s[a][0]-s[b][0],y=s[a][1]-s[b][1];
            return int(std::sqrt(double(x*x+y*y)));
        },true);
        o.value=z/P0.size();
    }
    const int proposed=catalogue.size();
    catalogue.resize(t);
    std::sort(catalogue.begin(),catalogue.end(),[](auto& a,auto& b){
        return std::tuple{-a.value,-a.gain,a.near,a.g}<std::tuple{-b.value,-b.gain,b.near,b.g};
    });
    int q=0,ok=0;
    for(auto& o:catalogue){
        if(m.used>=m.budget||q>=24||Clock::now()>=stop||o.value<std::max(12.f,0.041f*m.width))break;
        if(o.gain*2<int(P0.size())||std::any_of(o.g.begin(),o.g.end(),[&](int g){return excluded[g]!=0;}))continue;
        auto ans=m.query(o.ids,false);
        ++q;
        std::pair<int,int> E[15];float key[15];
        const int n=o.ids.size();
        auto id=[&](int u){return int(std::lower_bound(o.ids.begin(),o.ids.end(),u)-o.ids.begin());};
        for(int i=0;i<n-1;++i){auto [a,b]=ans[i];E[i]={id(a),id(b)};key[i]=m.length(a,b);}
        const auto u=ahc_three_cut::choose({E,size_t(n-1)},o.old,{key,size_t(n-1)});
        if(u.a<0)continue;
        std::array<Edges,3> dst;
        for(int i=0;i<n-1;++i)if(i!=u.a&&i!=u.b){
            auto [a,b]=E[i];
            for(int j=0;j<3;++j)if(u.mask[j]>>a&1U){assert(u.mask[j]>>b&1U);dst[j].push_back(ans[i]);break;}
        }
        for(int j=0;j<3;++j){
            int h=o.g[j];assert(dst[j].size()+1==g[h].size());
            g[h].clear();
            for(int i=0;i<n;++i)if(u.mask[j]>>i&1U)g[h].push_back(o.ids[i]);
            known[h]=std::move(dst[j]);excluded[h]=1;
        }
#ifdef QFLOW_AUDIT
        auto [a,b]=ans[u.a];auto [c,d]=ans[u.b];
        std::cerr<<"QFTHREE "<<m.used;
        for(auto x:o.g)std::cerr<<' '<<x;
        for(auto x:o.old)std::cerr<<' '<<x;
        for(auto x:u.mask)std::cerr<<' '<<x;
        std::cerr<<' '<<a<<' '<<b<<' '<<c<<' '<<d<<'\n';
#endif
        ++f.core_changes;++ok;
    }
#ifdef QFLOW_AUDIT
    std::cerr<<"QF3INFO "<<proposed<<' '<<t<<' '<<q<<' '<<ok<<'\n';
#endif
    return q;
}
}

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

namespace anchored045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
using P=std::vector<std::vector<std::array<int,2>>>;
struct Patch {
    std::vector<int> v;
    Edges e;
    int group=-1,root=-1;
    float weight=0;
};
struct Offer {
    int a=-1,b=-1;
    std::vector<int> u;
    unsigned old=0,fa=0,fb=0;
    float value=0,pre=0;
    int tested=0,positive=0;
};
struct Plan {
    std::vector<Patch> part;
    std::vector<Offer> buy;
    int total=0,approx=0,got=0,can=0;
};
static int ix(const std::vector<int>& ids,int v){
    int i=std::lower_bound(ids.begin(),ids.end(),v)-ids.begin();
    assert(i<int(ids.size())&&ids[i]==v);return i;
}
static ahc_anchored_recut::Cut cut(const Offer& x,const Edges& T,const Model& m){
    if(T.size()+1!=x.u.size())return {};
    std::pair<int,int> e[15];float w[15];
    for(int j=0;j<int(T.size());++j){
        auto [a,b]=T[j];e[j]={ix(x.u,a),ix(x.u,b)};w[j]=m.length(a,b);
    }
    return ahc_anchored_recut::choose({e,T.size()},x.old,x.fa,x.fb,[&](int j){return w[j];});
}
template<class W>
static float price(Offer& o,const Patch& a,const Patch& b,W w){
    const int n=o.u.size();multi_cut045::Matrix d{};
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)d[15*i+j]=w(o.u[i],o.u[j]);
    const auto R=multi_cut045::predict(d,n);
    std::pair<int,int> e[15];
    int tot=0,prior=0;
    for(int i=0;i<n-1;++i){auto z=R.tree[i];e[i]={z.a,z.b};tot+=z.w;}
    auto c=ahc_anchored_recut::choose({e,size_t(n-1)},o.old,o.fa,o.fb,[&](int j){return R.tree[j].w;});
    if(c.edge<0)return 0;
    for(const auto* p:{&a,&b})for(auto [x,y]:p->e)prior+=w(x,y);
    const int g=prior-tot+R.tree[c.edge].w;
    assert(g>=0);
    return float(g);
}
static Plan plan(const Model& m,const G& G0,const std::vector<Edges>& T,
                 const std::vector<unsigned char>& exclude,const P& cached,Clock::time_point stop){
    Plan p; if(m.m<2||m.limit>8||Clock::now()>=stop)return p;
    const int cut_cap=m.limit-2;
    std::vector<int> owner(m.n);
    std::vector<std::vector<int>> adj(m.n),by_city(m.n);
    std::vector<std::vector<std::vector<int>>> branch(m.n);
    for(int g=0;g<m.m;++g)for(int x:G0[g])owner[x]=g;
    auto add=[&](int g,int root,std::vector<int> v){
        if(root>=0)v.push_back(root);
        std::sort(v.begin(),v.end());Patch z;
        z.group=g;z.root=root;z.v=std::move(v);
        if(z.v.size()==1){}
        else if(z.v.size()==2)z.e={{z.v[0],z.v[1]}};
        else for(int x:z.v)for(int y:adj[x])if(x<y&&std::binary_search(z.v.begin(),z.v.end(),y))z.e.emplace_back(x,y);
        assert(z.e.size()+1==z.v.size());
        for(auto [a,b]:z.e)z.weight+=m.length(a,b);
        const int ix=p.part.size();
        for(int v:z.v)by_city[v].push_back(ix);
        p.part.push_back(std::move(z));
    };
    std::vector<int> in(m.n),out(m.n),order;order.reserve(m.n);
    int large=0,eligible_groups=0;
    for(int g=0;g<m.m;++g)if(!exclude[g]){
        auto& A=G0[g];int s=A.size();
        if(s>m.limit){
            ++large;++eligible_groups;
            assert(T[g].size()+1==A.size());
            for(auto [a,b]:T[g]){adj[a].push_back(b);adj[b].push_back(a);}
            auto walk=[&](auto&& self,int u,int par)->void{
                in[u]=order.size();order.push_back(u);
                for(int v:adj[u])if(v!=par)self(self,v,u);
                out[u]=order.size();
                if(par<0)return;
                if(out[u]-in[u]<=cut_cap)
                    branch[par].emplace_back(order.begin()+in[u],order.begin()+out[u]);
                const int other=s-(out[u]-in[u]);
                if(other<=cut_cap){
                    std::vector<int> x;
                    for(int v:A)if(std::find(order.begin()+in[u],order.begin()+out[u],v)==order.begin()+out[u])x.push_back(v);
                    assert(int(x.size())==other);
                    branch[u].push_back(std::move(x));
                }
            };
            walk(walk,A.front(),-1);
            for(int a:A){
                auto& base=branch[a];
                for(auto& b:base)add(g,a,b);
                // A fan is several original branches having the *same* core
                // root. Removing it changes all cross-facing attachments.
                const int cand=std::min(7,int(base.size()));
                for(int j=0;j<cand;++j)for(int k=0;k<j;++k)if(base[j].size()+base[k].size()<=size_t(cut_cap)){
                    auto v=base[j];v.insert(v.end(),base[k].begin(),base[k].end());add(g,a,std::move(v));
                }
            }
        }else if(s<=cut_cap){
            ++eligible_groups;
            if(s>=3)for(auto [a,b]:T[g]){adj[a].push_back(b);adj[b].push_back(a);}
            add(g,-1,A);
        }
    }
    if(large<1||eligible_groups<2||Clock::now()>=stop)return p;
    for(auto& v:by_city)if(v.size()>10){
        std::partial_sort(v.begin(),v.begin()+10,v.end(),[&](int a,int b){
            const auto& x=p.part[a];const auto& y=p.part[b];
            return std::tuple{-x.weight/float(std::max(size_t(1),x.v.size()-1)),x.v.size(),a}
                  <std::tuple{-y.weight/float(std::max(size_t(1),y.v.size()-1)),y.v.size(),b};
        });
        v.resize(10);
    }
    using PC=std::tuple<float,int,int>;
    std::vector<PC> maybe;
    std::set<uint64_t> seen;
    const auto stop_scan=std::min(stop-std::chrono::milliseconds(4),Clock::now()+std::chrono::milliseconds(8));
    for(int x=0;x<m.n&&Clock::now()<stop_scan;++x)if(!by_city[x].empty()){
        int near[10];const int K=std::min(10,m.n);
        iq045::nearest<10>(m.n,-1,K,[&](int y){
            return owner[x]!=owner[y]&&!by_city[y].empty()?m.length(x,y):1e8f;
        },near);
        for(int k=0;k<K;++k){
            int y=near[k];
            if(owner[y]==owner[x]||by_city[y].empty())continue;
            const float q=m.length(x,y);
            for(int a:by_city[x])for(int b:by_city[y]){
                const auto& A=p.part[a];const auto& B=p.part[b];
                if(A.v.size()+B.v.size()>size_t(m.limit)||(A.root<0&&B.root<0))continue;
                if(x==A.root&&y==B.root)continue;
                const float depth=std::max(A.weight,B.weight);
                if(q>depth+.18f*m.width)continue;
                const int lo=std::min(a,b),hi=std::max(a,b);
                const uint64_t id=uint64_t(lo)*p.part.size()+hi;
                if(seen.insert(id).second)maybe.emplace_back(q-depth,lo,hi);
            }
        }
    }
    p.total=maybe.size();
    if(maybe.empty())return p;
    constexpr int CAP=500;
    int best=std::min(CAP,int(maybe.size()));
    std::partial_sort(maybe.begin(),maybe.begin()+best,maybe.end());
    for(int j=0;j<best&&Clock::now()<stop-std::chrono::milliseconds(2);++j){
        auto [q,a,b]=maybe[j];const auto& A=p.part[a];const auto& B=p.part[b];
        assert(A.group!=B.group);
        Offer o;o.a=a;o.b=b;o.pre=q;
        std::set_union(A.v.begin(),A.v.end(),B.v.begin(),B.v.end(),std::back_inserter(o.u));
        for(int i=0;i<int(o.u.size());++i)if(owner[o.u[i]]==A.group)o.old|=1U<<i;
        if(A.root>=0)o.fa=1U<<ix(o.u,A.root);
        if(B.root>=0)o.fb=1U<<ix(o.u,B.root);
        o.value=price(o,A,B,[&](int x,int y){return int(m.length(x,y));});
        p.buy.push_back(std::move(o));
    }
    auto sort=[](const auto& a,const auto& b){
        const auto L=std::tuple{-a.value,-a.positive,a.pre};const auto R=std::tuple{-b.value,-b.positive,b.pre};
        if(L!=R)return L<R;
        if(a.u!=b.u)return a.u<b.u;
        return std::tie(a.a,a.b)<std::tie(b.a,b.b);
    };
    p.approx=p.buy.size();
    if(p.buy.size()>150){
        std::partial_sort(p.buy.begin(),p.buy.begin()+150,p.buy.end(),sort);
        p.buy.resize(150);
    }
    P tmp;const auto& points=cached.size()>=2?cached:(tmp=qflow045::simple_panel(m));
    for(auto& o:p.buy){
        if(Clock::now()>=stop)break;
        float val=0;
        for(const auto& r:points){
            const float z=price(o,p.part[o.a],p.part[o.b],[&](int a,int b){
                int x=r[a][0]-r[b][0],y=r[a][1]-r[b][1];return int(std::sqrt(double(x*x+y*y)));
            });
            val+=z;o.positive+=z>0;
        }
        o.tested=points.size();o.value=val/o.tested;++p.got;
        p.can+=o.positive*2>=o.tested&&o.value>=std::max(5.f,.020f*m.width);
    }
    std::sort(p.buy.begin(),p.buy.end(),sort);
    return p;
}
static Edges restricted(const Edges& T,const std::vector<int>& u){
    Edges x;
    for(auto [a,b]:T)if(std::binary_search(u.begin(),u.end(),a)&&std::binary_search(u.begin(),u.end(),b))
        x.emplace_back(a,b);
    if(x.size()+1!=u.size())x.clear();
    return x;
}
static bool commit(const Model& m,const Plan& p,const Offer& o,const Edges& T,int reply,
                   G& G0,std::vector<Edges>& known,std::vector<unsigned char>& busy){
    if(T.empty())return false;
    auto c=cut(o,T,m);if(c.edge<0)return false;
    const auto [ce0,ce1]=T[c.edge];
    auto hand=[&](const Patch& a, unsigned new_mask){
        auto& g=G0[a.group];auto& E=known[a.group];const auto old_size=g.size();
        g.erase(std::remove_if(g.begin(),g.end(),[&](int v){return std::binary_search(a.v.begin(),a.v.end(),v);}),g.end());
        auto in=[&](int v){return std::binary_search(a.v.begin(),a.v.end(),v);};
        E.erase(std::remove_if(E.begin(),E.end(),[&](auto e){return in(e.first)&&in(e.second);}),E.end());
        for(int j=0;j<int(o.u.size());++j)if(new_mask>>j&1U)g.push_back(o.u[j]);
        std::sort(g.begin(),g.end());assert(g.size()==old_size&&std::adjacent_find(g.begin(),g.end())==g.end());
        for(int j=0;j<int(T.size());++j)if(j!=c.edge){
            auto [x,y]=T[j];const int a0=ix(o.u,x),b0=ix(o.u,y);
            if(new_mask>>a0&1U){assert(new_mask>>b0&1U);E.emplace_back(x,y);}
        }
        assert(g.size()==E.size()+1);
    };
    const auto& a=p.part[o.a];const auto& b=p.part[o.b];
    for(int u:o.u){assert(!busy[u]);busy[u]=1;}
    hand(a,c.side);hand(b,((1U<<o.u.size())-1)^c.side);
#ifdef ANCHOR_AUDIT
    std::cerr<<"ANCHORMOVE "<<reply<<' '<<a.group<<' '<<b.group<<' '<<a.root<<' '<<b.root<<' '
      <<o.old<<' '<<c.side<<' '<<ce0<<' '<<ce1<<' '<<o.u.size();
    for(int v:o.u)std::cerr<<' '<<v;
    for(const auto* x:{&a,&b})for(auto [u,v]:x->e)std::cerr<<' '<<u<<' '<<v;
    std::cerr<<'\n';
#endif
    return true;
}
// Reuse any existing mixed response, irrespective of whether a posterior
// sampler would have shortlisted the same shape.
static int reduce_tape(Model& m,G& g,std::vector<Edges>& T,const std::vector<unsigned char>& done,
                       std::vector<unsigned char>& busy,Clock::time_point stop,int& found,int& compatible){
    using Triple=std::tuple<Offer,Edges,int>;
    std::vector<Triple> found_moves;
    Plan p;
    std::vector<int> owner(m.n),degree(m.n);
    std::vector<std::vector<int>> adj(m.n);
    for(int h=0;h<m.m;++h)for(int x:g[h])owner[x]=h;
    for(const auto& E:T)for(auto [u,v]:E){++degree[u];++degree[v];adj[u].push_back(v);adj[v].push_back(u);}
    for(int h=0;h<m.m;++h)if(g[h].size()==2&&T[h].empty()){
        int a=g[h][0],b=g[h][1];T[h]={{a,b}};++degree[a];++degree[b];adj[a].push_back(b);adj[b].push_back(a);
    }
    std::set<std::tuple<int,int,std::vector<int>,unsigned>> checked;
    for(const auto& q:m.qf_tape){
        if(Clock::now()>=stop)break;
        auto ids=q.cities;std::sort(ids.begin(),ids.end());
        std::array<int,8> who{};std::array<unsigned,8> mask{};int k=0;
        for(int j=0;j<int(ids.size());++j){
            int h=owner[ids[j]];if(done[h])continue;
            int at=0;while(at<k&&who[at]!=h)++at;
            if(at==k)who[k++]=h;mask[at]|=1U<<j;
        }
        if(k<2)continue;
        std::array<std::vector<std::pair<unsigned,int>>,8> pp;
        auto make=[&](int j){
            auto S=mask[j];
            for(unsigned z=S;z;z=(z-1)&S){
                const int h=who[j],n=std::popcount(z);
                if(n==int(g[h].size())){pp[j].push_back({z,-1});continue;}
                if(n<2||int(g[h].size())<=m.limit)continue;
                int root=-1,e=0;bool bad=false;
                unsigned bits=z;
                while(bits){
                    int u=ids[std::countr_zero(bits)];bits&=bits-1;
                    int ns=0;unsigned N=z;
                    while(N){
                        const int v=ids[std::countr_zero(N)];N&=N-1;
                        ns+=std::find(adj[u].begin(),adj[u].end(),v)!=adj[u].end();
                    }
                    if(ns<degree[u]){
                        if(root>=0){bad=true;break;}
                        root=u;
                    }
                    e+=ns;
                }
                if(!bad&&root>=0&&e==2*(n-1))pp[j].push_back({z,root});
            }
        };
        for(int j=0;j<k;++j)make(j);
        for(int j=0;j<k;++j)for(int v=0;v<j;++v){
            if(g[who[j]].size()<=size_t(m.limit)&&g[who[v]].size()<=size_t(m.limit))continue;
            for(auto [U,a]:pp[j])for(auto [V,b]:pp[v]){
                Offer o;unsigned mask=U|V;
                for(int x=0;x<int(ids.size());++x)if(mask>>x&1U){
                    if(U>>x&1U)o.old|=1U<<o.u.size();
                    o.u.push_back(ids[x]);
                }
                if(!checked.emplace(who[j],who[v],o.u,o.old).second&&int(o.u.size())==int(ids.size()))continue;
                ++found;
                if(a>=0)o.fa=1U<<ix(o.u,a);
                if(b>=0)o.fb=1U<<ix(o.u,b);
                auto E=restricted(q.tree,o.u);
                auto c=cut(o,E,m);
                if(c.edge<0)continue;
                ++compatible;
                auto part=[&](int h,unsigned set,int root){
                    Patch z;z.group=h;z.root=root;
                    for(int x=0;x<int(ids.size());++x)if(set>>x&1U)z.v.push_back(ids[x]);
                    for(int u:z.v)for(int v:adj[u])if(u<v&&std::binary_search(z.v.begin(),z.v.end(),v))
                        z.e.emplace_back(u,v);
                    assert(z.e.size()+1==z.v.size());
                    for(auto [u,v]:z.e)z.weight+=m.length(u,v);
                    int id=p.part.size();p.part.push_back(std::move(z));return id;
                };
                o.a=part(who[j],U,a);o.b=part(who[v],V,b);
                o.value=p.part[o.a].weight+p.part[o.b].weight;
                for(int x=0;x<int(E.size());++x)if(x!=c.edge)o.value-=m.length(E[x].first,E[x].second);
                found_moves.emplace_back(std::move(o),std::move(E),q.id);
            }
        }
    }
    std::sort(found_moves.begin(),found_moves.end(),[](const Triple& a,const Triple& b){
        const auto& v=std::get<0>(a);const auto& w=std::get<0>(b);
        const auto L=std::tuple{-v.value,std::get<2>(a)};const auto R=std::tuple{-w.value,std::get<2>(b)};
        if(L!=R)return L<R;
        if(v.u!=w.u)return v.u<w.u;
        return v.old<w.old;
    });
    int moved=0;
    for(auto& [o,E,i]:found_moves){
        if(Clock::now()>=stop)break;
        if(std::any_of(o.u.begin(),o.u.end(),[&](int u){return busy[u];}))continue;
        const bool ok=commit(m,p,o,E,i,g,T,busy);assert(ok);moved+=ok;
    }
    return moved;
}

static int run(Model& m,G& g,std::vector<Edges>& E,const P& cached,
               const std::vector<unsigned char>& done){
    const auto start=Clock::now();
    const auto deadline=std::min(start+std::chrono::milliseconds(28),m.stop-std::chrono::milliseconds(7));
    const int used=m.used,room=m.budget-m.used;
    if(start+std::chrono::milliseconds(7)>=deadline||m.limit>8||m.m<2)return 0;
    if constexpr(ANCHOR_MODE>=3){
        int found=0,compatible=0;
        std::vector<unsigned char> busy(m.n);
        const int applied=reduce_tape(m,g,E,done,busy,deadline,found,compatible);
#ifdef ANCHOR_AUDIT
        std::cerr<<"ANCHORINFO "<<used<<' '<<room<<" 0 "<<found<<" 0 0 "<<compatible<<" 0 "<<compatible<<' '
          <<applied<<" 0 0 "<<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count()<<'\n';
#endif
        return 0;
    }
    auto p=plan(m,g,E,done,cached,deadline-std::chrono::milliseconds(4));
    std::vector<std::vector<int>> tape(m.n);
    for(int j=0;j<int(m.qf_tape.size());++j)for(int v:m.qf_tape[j].cities)tape[v].push_back(j);
    std::vector<unsigned char> busy(m.n);
    std::set<std::vector<int>> paid;
    int logged=0,present=0,reuse=0,asked=0,good=0;
    for(const auto& o:p.buy){
        if(Clock::now()>=deadline)break;
        const auto& a=p.part[o.a];const auto& b=p.part[o.b];
        if(!o.tested)continue;
        if(o.positive*2<o.tested||o.value<std::max(5.f,.020f*m.width))continue;
        int smallest=o.u[0];
        for(int v:o.u)if(tape[v].size()<tape[smallest].size())smallest=v;
        int who=-1;Edges w;
        for(int j:tape[smallest]){
            const auto& q=m.qf_tape[j];
            if(q.cities.size()<o.u.size()||!std::all_of(o.u.begin(),o.u.end(),[&](int v){
                return std::find(q.cities.begin(),q.cities.end(),v)!=q.cities.end();
            }))continue;
            w=restricted(q.tree,o.u);
            if(!w.empty()){who=q.id;break;}
            if(q.cities.size()==o.u.size())assert(false);
        }
        present+=who>=0;
#if ANCHOR_MODE==0
        if(logged<40){
#ifdef ANCHOR_AUDIT
            std::cerr<<"ANCHORTRY "<<who<<' '<<a.group<<' '<<b.group<<' '<<a.root<<' '<<b.root<<' '<<o.old<<' '
              <<o.positive<<' '<<o.tested<<' '<<int(o.value*100)<<' '<<o.u.size();
            for(int v:o.u)std::cerr<<' '<<v;
            std::cerr<<'\n';
#endif
            ++logged;
        }
#else
        if(std::any_of(o.u.begin(),o.u.end(),[&](int u){return busy[u];}))continue;
        if(who>=0){
            if(commit(m,p,o,w,who,g,E,busy))++reuse;
            continue;
        }
        if constexpr(ANCHOR_MODE==2)if(asked<16&&m.used<m.budget&&paid.insert(o.u).second){
            w=m.query(o.u,false);++asked;
            if(commit(m,p,o,w,m.used,g,E,busy))++good;
        }
#endif
    }
#ifdef ANCHOR_AUDIT
    std::cerr<<"ANCHORINFO "<<used<<' '<<room<<' '<<p.part.size()<<' '<<p.total<<' '<<p.approx<<' '<<p.got<<' '
      <<p.can<<' '<<logged<<' '<<present<<' '<<reuse<<' '<<asked<<' '<<good<<' '
      <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count()<<'\n';
#endif
    return asked;
}
static std::vector<std::vector<int>> mix_queries(Model& m,const G& G0,const std::vector<Edges>& T,
                                                const P& panel,Clock::time_point stop,int n){
    if(n<=0||m.limit>8||Clock::now()+std::chrono::milliseconds(7)>=stop)return {};
    const std::vector<unsigned char> none(m.m);
    auto d=plan(m,G0,T,none,panel,stop);
    std::set<std::vector<int>> asked;
    for(const auto& o:m.qf_tape){auto v=o.cities;std::sort(v.begin(),v.end());asked.insert(std::move(v));}
    if constexpr(ANCHOR_MODE==6)
        std::stable_sort(d.buy.begin(),d.buy.end(),[](const auto& a,const auto& b){
            const auto L=std::tuple{a.pre,-a.value};const auto R=std::tuple{b.pre,-b.value};
            if(L!=R)return L<R;
            return a.u<b.u;
        });
    std::vector<unsigned char> used(m.n);
    std::vector<std::vector<int>> requests;
    for(const auto& o:d.buy){
        if(int(requests.size())>=n)break;
        if(!o.tested||o.positive*2<o.tested||o.value<std::max(12.f,.033f*m.width))continue;
        if(std::any_of(o.u.begin(),o.u.end(),[&](int u){return used[u];})||!asked.insert(o.u).second)continue;
        for(int u:o.u)used[u]=1;
        requests.push_back(o.u);
    }
#ifdef ANCHOR_AUDIT
    std::cerr<<"ANCHORPLAN "<<m.used<<' '<<d.part.size()<<' '<<d.total<<' '<<d.got<<' '<<d.can<<' '<<requests.size()<<'\n';
#endif
    return requests;
}

static int delayed(Model& m,G& g,std::vector<Edges>& E,const P& cached,
                   const std::vector<unsigned char>& done){
    const auto start=Clock::now();
    const auto deadline=std::min(start+std::chrono::milliseconds(24),m.stop-std::chrono::milliseconds(5));
    const int used=m.used,room=m.budget-m.used;
    assert(room>=int(m.deferred.size()));
    std::vector<unsigned char> busy(m.n);
    std::vector<int> owner(m.n);
    for(int h=0;h<m.m;++h)for(int v:g[h])owner[v]=h;
    std::set<std::vector<int>> already;
    for(const auto& q:m.qf_tape){auto c=q.cities;std::sort(c.begin(),c.end());already.insert(std::move(c));}
    Plan p=plan(m,g,E,done,cached,deadline-std::chrono::milliseconds(6));
    int tested=0,asked=0,active=0,moved=0,repaired=0;
    if constexpr(ANCHOR_MODE==7){
       for(const auto& o:p.buy){
         if(asked>=int(m.deferred.size())||Clock::now()>=deadline-std::chrono::milliseconds(4))break;
         if(!o.tested||o.positive*2<o.tested||o.value<std::max(8.f,.027f*m.width))continue;
         if(std::any_of(o.u.begin(),o.u.end(),[&](int v){return busy[v];})||!already.insert(o.u).second)continue;
         auto R=m.query(o.u,false);
         ++asked;++active;
#ifdef ANCHOR_AUDIT
         std::cerr<<"ANCHORDEFER "<<m.used<<" 1 "<<o.u.size();
         for(int v:o.u)std::cerr<<' '<<v;
         std::cerr<<'\n';
#endif
         if(commit(m,p,o,R,m.used,g,E,busy)){
             ++moved;
             for(int h:{p.part[o.a].group,p.part[o.b].group})for(int v:g[h])owner[v]=h;
         }
       }
    }
    for(const auto& S:m.deferred){
        if(asked>=int(m.deferred.size())||Clock::now()>=m.stop-std::chrono::milliseconds(4))break;
        if(!already.insert(S).second)continue;
        auto reply=m.query(S,false);++asked;
#ifdef ANCHOR_AUDIT
        std::cerr<<"ANCHORDEFER "<<m.used<<" 0 "<<S.size();
        for(int v:S)std::cerr<<' '<<v;
        std::cerr<<'\n';
#endif
        int h=owner[S[0]];
        if(done[h]||g[h].size()<=size_t(m.limit)||std::any_of(S.begin(),S.end(),[&](int u){
            return busy[u]||owner[u]!=h;
        }))continue;
        auto old=restricted(E[h],S);
        if(old.empty()||old==reply)continue;
        auto& T=E[h];
        auto inside=[&](int v){return std::binary_search(S.begin(),S.end(),v);};
        T.erase(std::remove_if(T.begin(),T.end(),[&](auto e){return inside(e.first)&&inside(e.second);}),T.end());
        T.insert(T.end(),reply.begin(),reply.end());
        assert(g[h].size()==T.size()+1);
        for(int v:S)busy[v]=1;
        ++repaired;
#ifdef ANCHOR_AUDIT
        std::cerr<<"ANCHORBACKMOVE "<<m.used<<' '<<h<<' '<<S.size();
        for(auto [u,v]:old)std::cerr<<' '<<u<<' '<<v;
        std::cerr<<'\n';
#endif
    }
#ifdef ANCHOR_AUDIT
    std::cerr<<"ANCHORINFO "<<used<<' '<<room<<' '<<p.part.size()<<' '<<p.total<<' '<<p.approx<<' '<<p.got<<' '
      <<p.can<<" 0 0 0 "<<asked<<' '<<moved<<' '
      <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count()<<'\n';
    std::cerr<<"ANCHORFILL "<<m.deferred.size()<<' '<<active<<' '<<asked-active<<' '<<repaired<<'\n';
#endif
    return asked;
}

} // namespace anchored045

#ifndef AHC045_UNIT
int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Model model;
    if(!(std::cin>>model.n>>model.m>>model.budget>>model.limit>>model.width)) return 1;
    model.sizes.resize(model.m);
    model.pos.resize(model.n);
    for(auto& i:model.sizes) std::cin>>i;
    for(auto& p:model.pos) std::cin>>p.lx>>p.rx>>p.ly>>p.ry;
    model.measure();
    auto group=model.groups();
    EarlyObservation045 early;
#ifdef IQ_AUDIT
    std::vector<int> init_flat;init_flat.reserve(model.n);
#endif
    if constexpr(IR_EARLY>0){
        int near_queryable=0;
        for(int k:model.sizes)if(k>=2&&k<=model.limit)near_queryable+=k;
        const bool use=!IR_SCOPE||2*near_queryable>=model.n||
            (IQ_SCOPE==1&&model.m>=64&&model.limit>=7)||
            (IQ_SCOPE==2&&model.limit>=7);
#ifdef IR_AUDIT
        std::cerr<<"IRSCOPE "<<near_queryable<<' '<<(2*near_queryable>=model.n)<<'\n';
#endif
        if(use)early=initial_observe(model,group);
    }
    qflow045::Flow f;
    f.early=model.used;
    std::vector<float> prior_costs;
    if constexpr(GROUP_ENABLE){
      PriorRegroup position_model(model);
      auto [tried,changed]=position_model.refine(group,IR_EARLY>0&&early.used?&early:nullptr);
      if constexpr(SWAP_MODE>=0)prior_costs=std::move(position_model.w);
#ifdef AHC045_DIAGNOSTIC
      std::cerr<<"GROUP "<<tried<<' '<<changed<<'\n';
#endif
    }
    if constexpr(IR_STOP_AT_GROUP){
        for(auto& a:group){
            for(int v:a)std::cout<<v<<' ';
            std::cout<<'\n';
        }
        return 0;
    }
#ifdef IQ_AUDIT
    for(auto& a:group)for(int x:a)init_flat.push_back(x);
#endif
    std::vector<Edges> known(model.m);
    if constexpr(SWAP_MODE>=0)Boundary045(model,group,known,prior_costs).run();
    const int strict_q=model.budget;
    f.boundary=model.used;
    int big=0;
    for(int h=0;h<model.m;++h){
        int s=group[h].size();
        f.mandatory+=known[h].empty()&&s>=3&&s<=model.limit;
        if(s>model.limit)big+=s-1;
    }
    f.target0=f.boundary+f.mandatory;
    assert(f.target0<=strict_q);
    if constexpr(QF_PACK)qflow045::small(model,group,known,f);
    f.free_before=f.mandatory+f.boundary-model.used;
    if constexpr(!QF_PACK)f.free_before=0;
    if constexpr(QF_TAIL||QF_HOLD||QF_CORE||QF_REPART==2){
        constexpr int min_l=3;
        if(model.limit>=min_l && (big>0||QF_REPART==2)){
            int lend=QF_HOLD>0?int(QF_HOLD):std::max(0,f.free_before);
            lend+=int(QF_MOVE);
            int exact=QF_PACK?0:f.mandatory;
            f.reserve=std::min({lend,36,QF_REPART==2?16:std::max(0,big/(model.limit-1)),std::max(0,strict_q-model.used-exact)});
            model.budget-=f.reserve;
        }
    }
    if constexpr(SB_REDIRECT>0) {
        int singles=0,eligible=0,certify=0;
        for(int h=0;h<model.m;++h){
            const int k=group[h].size();
            singles+=(k==1);
            eligible+=(k>=2&&k<=model.limit);
            certify+=(k>=3&&k<=model.limit&&known[h].empty());
        }
        const int transfer=std::min({SB_REDIRECT,singles,eligible, std::max(0,model.budget-model.used-certify)});
        if(singles>=2&&eligible>=2)model.budget-=transfer;
    }
    if constexpr(ADAPT_MODE<0)model.fit(group,known);
    else Adaptive045(model,group,known).run();
    f.adapt=model.used;
    if constexpr(!QF_PACK) f.small=model.qf_small_end;
    assert(f.small<=f.adapt);
    model.budget=strict_q-f.reserve-int(model.deferred.size());
    qflow045::P final_particles;
    if constexpr(LATENT_ENABLE)latent(model,nullptr,certified_mst::Clock::time_point::max(),
              (QF_TAIL||QF_CORE||QF_REPART) && model.used<strict_q?&final_particles:nullptr);
    certified_mst::Stats sum;
#if AHC045_ARM == 2
    certified_mst::WitnessIndex witness(model.n,model.safeOrders());
    for(int g=0;g<model.m;++g) if(known[g].empty() && group[g].size()>1) {
        known[g]=model.mst(group[g],true).second;
        const auto stats=certified_mst::repair(model.n,group[g],known[g],model.cost,witness,model.stop-std::chrono::milliseconds(model.anchor_keep));
        sum.first_bad+=stats.first_bad;
        sum.swaps+=stats.swaps;
        sum.inserted_bad+=stats.inserted_bad;
        sum.remaining+=stats.remaining;
        sum.exhausted+=stats.exhausted;
        sum.dead+=stats.dead;
        sum.checked+=stats.checked;
    }
#endif
    std::vector<unsigned char> done(model.m);
    if constexpr(D2_REUSE==1||D2_REUSE==2){
        if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known,&done);
        terminal_reuse_cuts(model,group,known,done);
    }else if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);
    f.late=model.used;
    model.budget=strict_q-int(model.deferred.size());
    f.core_q=qf_three045::run(model,group,known,final_particles,done,f);
    if constexpr(QF_REPART)f.core_q+=qf_repart045::apply(model,group,known,final_particles,done,f);
    if constexpr(QF_TAIL)qflow045::treelets(model,group,known,f,final_particles);
    f.tree=model.used;
    model.budget=strict_q;
    if(model.deferred.empty())anchored045::run(model,group,known,final_particles,done);
    else anchored045::delayed(model,group,known,final_particles,done);
    std::cout<<"!\n";
    for(int g=0;g<model.m;++g) {
        const auto& c=group[g];
        for(int i=0;i<int(c.size());++i) std::cout<<c[i]<<(i+1==int(c.size())?'\n':' ');
        if(known[g].empty()) known[g]=model.mst(c,true).second;
        for(auto [a,b]:known[g]) std::cout<<a<<' '<<b<<'\n';
    }
    std::cout<<std::flush;
#ifdef QFLOW_AUDIT
    std::cerr<<"QFLOW "<<f.early<<' '<<f.boundary<<' '<<f.small<<' '<<f.adapt<<' '<<f.late<<' '<<f.tree
      <<' '<<f.reserve<<' '<<f.mandatory<<' '<<f.passive<<' '<<f.far_queries<<' '<<f.packed_far
      <<' '<<f.near_q<<' '<<f.near_solved<<' '<<f.near_changes<<' '<<f.direct<<' '<<f.cat
      <<' '<<f.scored<<' '<<f.windows<<' '<<f.refuted<<' '<<f.changed<<' '<<f.prepared<<' '<<f.priced<<' '<<f.tree_us
      <<' '<<f.core_q<<' '<<f.core_changes<<'\n';
#endif
#ifdef IQ_AUDIT
    std::string stamp="IQINIT";
    for(int x:init_flat)stamp+=" "+std::to_string(x);
    std::cerr<<stamp<<'\n';
#endif
#ifdef AHC045_DIAGNOSTIC
    std::cerr<<"CERT "<<model.used<<' '<<model.inequalities.size()<<' '
             <<model.extra_projection<<' '<<sum.first_bad<<' '<<sum.swaps<<' '
             <<sum.inserted_bad<<' '<<sum.remaining<<' '<<sum.exhausted<<' '
             <<sum.dead<<' '<<sum.checked<<'\n';
#endif
}

#endif
