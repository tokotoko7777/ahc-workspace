// Independently tested terminal planning for AHC045.
// Frozen base: https://github.com/tokotoko7777/ahc-workspace/blob/d43541d4ae00e9ceda07aabbc6be33318bdc8f11/docs/ahc045-certified-leaf-allocation/src/frozen.cpp
#ifndef D2_DEDUP
#define D2_DEDUP 0
#endif
#ifndef D2_UNION
#define D2_UNION 0
#endif
#ifndef D2_UNION_REQUERY
#define D2_UNION_REQUERY 0
#endif
#ifndef D2_UNION_AUDIT_ASSERT
#define D2_UNION_AUDIT_ASSERT 0
#endif
#ifndef D2_RANK
#define D2_RANK 0
#endif
#ifndef D2_BICUT
#define D2_BICUT 0
#endif
#ifndef D2_REUSE
#define D2_REUSE 0
#endif
#ifndef D2_CUT_FAST
#define D2_CUT_FAST 0
#endif
#ifndef D2_CUT_GEN
#define D2_CUT_GEN 0
#endif
#ifndef D2_CUT_BOUNDCAP
#define D2_CUT_BOUNDCAP 240
#endif
#ifndef D2_CUT_FIXED
#define D2_CUT_FIXED 0
#endif
#ifndef D2_CUT_AFTER
#define D2_CUT_AFTER 0
#endif
#ifndef D2_CUT_CAP
#define D2_CUT_CAP 12
#endif
#ifndef D2_CUT_MS
#define D2_CUT_MS 13
#endif
#ifndef D2_QUOTA
#define D2_QUOTA 1
#endif
#ifndef D2_FORCE_FLOW
#define D2_FORCE_FLOW 0
#endif
#ifndef D2_EXTEND
#define D2_EXTEND 0
#endif
#ifndef D2_MORE
#define D2_MORE 0
#endif
#ifndef D2_MAX_EXTEND
#define D2_MAX_EXTEND 8
#endif
#ifndef D2_SHADOW_TAPE
#define D2_SHADOW_TAPE 0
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
#pragma GCC optimize("O3")
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <tuple>
#include <utility>
#include <vector>

// Maximum weight optional one-to-one matching. Right vertices marked limited
// share a common total quota. Missing edges and nonpositive offers are not used.
// Precondition: |w| <= 2^45 and nLeft+nRight < 2^14.
namespace ahc045_quota {
using I=std::int64_t;
struct Edge {int left,right; I w;};
inline std::vector<int> match(int nl,int nr,const std::vector<Edge>& in,
                              const std::vector<unsigned char>& limited,int quota) {
    assert(0<=nl&&0<=nr&&int(limited.size())==nr&&quota>=0&&nl+nr<16384);
    constexpr I inf=I(1)<<61;
    const int source=nl+nr, tier=source+1, sink=tier+1, N=sink+1;
    struct Arc{int to,rev,cap;I cost;};
    std::vector<std::vector<Arc>> graph(N);
    auto arc=[&](int a,int b,int capacity,I w){
        const int i=graph[a].size(),j=graph[b].size();
        graph[a].push_back({b,j,capacity,w});
        graph[b].push_back({a,i,0,-w});
        return i;
    };
    std::vector<I> potential(N,0);
    std::vector<unsigned char> left(nl),right(nr);
    std::vector<std::pair<int,int>> track(in.size(),{-1,-1});
    for(int e=0;e<(int)in.size();++e){
        const auto [a,b,w]=in[e];
        assert(a>=0&&a<nl&&b>=0&&b<nr&&w<(I(1)<<45));
        if(w<=0||(limited[b]&&quota==0))continue;
        const int x=b+nl;
        track[e]={a,arc(a,x,1,-w)};
        potential[x]=std::min(potential[x],-w);left[a]=right[b]=1;
    }
    for(int a=0;a<nl;++a)if(left[a])arc(source,a,1,0);
    for(int b=0;b<nr;++b)if(right[b]){
        int x=b+nl;
        arc(x,limited[b]?tier:sink,1,0);
        auto &p=potential[limited[b]?tier:sink];p=std::min(p,potential[x]);
    }
    arc(tier,sink,quota,0);
    potential[sink]=std::min(potential[tier],potential[sink]);
    std::vector<I> dist(N);
    std::vector<int> from(N),previous(N);
    using Node=std::pair<I,int>;
    for(;;){
        std::fill(dist.begin(),dist.end(),inf);dist[source]=0;
        std::priority_queue<Node,std::vector<Node>,std::greater<Node>> q;
        q.emplace(0,source);
        while(!q.empty()){
            auto [d,v]=q.top();q.pop();
            if(d!=dist[v])continue;
            for(int i=0;i<(int)graph[v].size();++i){
                auto e=graph[v][i];if(e.cap<=0)continue;
                const I delta=e.cost+potential[v]-potential[e.to];
                assert(delta>=0);
                if(d+delta<dist[e.to]){
                    dist[e.to]=d+delta;from[e.to]=v;previous[e.to]=i;q.emplace(dist[e.to],e.to);
                }
            }
        }
        if(dist[sink]==inf||dist[sink]+potential[sink]-potential[source]>=0)break;
        for(int v=0;v<N;++v)if(dist[v]<inf)potential[v]+=dist[v];
        for(int v=sink;v!=source;v=from[v]){
            const int u=from[v],j=previous[v];auto &e=graph[u][j];--e.cap;++graph[v][e.rev].cap;
        }
    }
    std::vector<int> out;
    for(int i=0;i<(int)in.size();++i){
        auto [a,j]=track[i];if(a>=0&&graph[a][j].cap==0)out.push_back(i);
    }
    return out;
}
}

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
namespace ahc045_treecut {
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
    std::vector<MemorizedCut> cut_tape;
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
        if constexpr(D2_REUSE>0)
            if(part.size()>=4)cut_tape.push_back({used,part,answer});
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
            certified_mst::Clock::time_point cap=certified_mst::Clock::time_point::max()) {
    const auto began=certified_mst::Clock::now();
    const int n=model.n;
    if(model.inequalities.empty())return;
    using F=std::array<float,2>;
    struct End{uint16_t a,b;float w;};
    std::vector<int> table(n*n,-1);
    std::vector<End> ends;
    std::vector<std::pair<int,int>> compare;
    compare.reserve(model.inequalities.size());
    std::vector<int> deg(n);
    std::vector<F> low(n),high(n),center(n);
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
    std::vector<float> dist(ends.size()),delta(ends.size()),expect(n*n);
    std::vector<F> x(n),anchor(n),vel(n),square(n),force(n);
    std::vector<float> precision(n);
    for(int i=0;i<n;++i)precision[i]=(LATENT_REG/100.0f)*std::sqrt(float(deg[i]));
    std::vector<F> slope(ends.size());
    std::vector<int> pairs;
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)pairs.push_back(i*n+j);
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
        std::fill(vel.begin(),vel.end(),F{});std::fill(square.begin(),square.end(),F{});
        int frame=0;
        for(int it=0;it<step_limit;++it){
            if(it%4==0&&certified_mst::Clock::now()+reserve>=deadline)break;
            ++frame;
            for(int e=0;e<int(ends.size());++e){
                auto [a,b,_]=ends[e];
                float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                float d=std::sqrt(dx*dx+dy*dy+1e-10f);
                dist[e]=d;slope[e]={dx/d,dy/d};
            }
            std::fill(delta.begin(),delta.end(),0.0f);
            for(auto [large,small]:compare){
                float z=dist[small]-dist[large];
                if(z>0){delta[small]+=z;delta[large]-=z;}
            }
            std::fill(force.begin(),force.end(),F{});
            for(int e=0;e<int(ends.size());++e) {
                auto [a,b,_]=ends[e];
                for(int k=0;k<2;++k){
                    const float f=delta[e]*slope[e][k];
                    force[a][k]+=f;force[b][k]-=f;
                }
            }
            const float eta=0.021f*(1.0f-0.71f*it/step_limit);
            for(int i=0;i<n;++i)for(int k=0;k<2;++k){
                float span=std::max(0.12f,high[i][k]-low[i][k]);
                float f=force[i][k]+precision[i]*(x[i][k]-anchor[i][k])/(span*span);
                vel[i][k]=0.84f*vel[i][k]+0.16f*f;
                square[i][k]=0.96f*square[i][k]+0.04f*f*f;
                x[i][k]=std::clamp(x[i][k]-eta*vel[i][k]/(0.00001f+std::sqrt(square[i][k])),low[i][k],high[i][k]);
            }
        }
        if(frame<12)break;
        if(panel){
            std::vector<std::array<int,2>> one(n);
            for(int i=0;i<n;++i){
                auto box=model.pos[i];
                one[i]={std::clamp(int(std::lround(x[i][0]*model.width)),box.lx,box.rx),
                        std::clamp(int(std::lround(x[i][1]*model.width)),box.ly,box.ry)};
            }
            panel->push_back(std::move(one));
        }
        if constexpr(LATENT_FULL) if(!panel){
            for(int key:pairs){
                int a=key/n,b=key%n;float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                expect[key]+=std::sqrt(dx*dx+dy*dy);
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
        while(m.used<final_limit&&!active.empty()){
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
    void matrix(){
        for(int a=0;a<n;++a)for(int b=a+1;b<n;++b){
            auto p=m.pos[a],q=m.pos[b];float x=p.x()-q.x(),y=p.y()-q.y(),dist=m.cost[a*n+b];
            if constexpr(GROUP_PRIOR){
                float px=p.rx-p.lx,qx=q.rx-q.lx,py=p.ry-p.ly,qy=q.ry-q.ly;
                float sx=std::sqrt((px*px+qx*qx)/6),sy=std::sqrt((py*py+qy*qy)/6);
                auto norm=[](float dx,float dy){return std::sqrt(dx*dx+dy*dy);};
                float mean=(norm(x-sx,y)+norm(x+sx,y)+norm(x,y-sy)+norm(x,y+sy))*0.25f;
                dist=dist+(mean-dist)*(GROUP_PRIOR/100.0f);
            }
            w[a*n+b]=w[b*n+a]=dist;
        }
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
    std::pair<int,int> refine(std::vector<std::vector<int>>& groups) {
        if(m.m<2)return {0,0};
        auto deadline=std::min(m.stop-std::chrono::milliseconds(900),C::now()+std::chrono::milliseconds(GROUP_MS));
        matrix();
        for(int i=0;i<m.m;++i){
            tree[i]=mst(groups[i]);
            for(int k=0;k<int(groups[i].size());++k){int a=groups[i][k];where[a]=i;index[a]=k;}
        }
        std::vector<int> ids(n);std::iota(ids.begin(),ids.end(),0);
        for(int a=0;a<n;++a){
            auto nodes=ids;
            const int span=std::min(28,n);
            std::partial_sort(nodes.begin(),nodes.begin()+span,nodes.end(),
                [&](int u,int v){return std::pair{w[a*n+u],u}<std::pair{w[a*n+v],v};});
            nodes.resize(span);near[a]=std::move(nodes);
        }
        uint64_t random=0xe81a2203f0db02d5ULL;
        auto pick=[&](int k){random^=random<<13;random^=random>>7;random^=random<<17;return int(random%k);};
        int accepted=0,tried=0,stable=0;
        for(int iter=0;iter<SB_TERMINAL_INIT_TRIALS&&(iter%16||C::now()<deadline);++iter){
            int a=pick(n),A=where[a],b=-1;
            for(int j=0;j<8;++j){int q=near[a][pick(near[a].size())];if(where[q]!=A){b=q;break;}}
            if(b<0&&iter%5==0)b=pick(n);
            if(b<0)continue;
            int B=where[b];if(A==B)continue;
            if(groups[A].size()==1&&groups[B].size()==1)continue;
            ++tried;
            auto x=removeThenInsert(groups[A],tree[A],a,b);
            auto y=removeThenInsert(groups[B],tree[B],b,a);
            if(x.total+y.total+0.005<tree[A].total+tree[B].total){
                const int aPos=index[a],bPos=index[b];
                groups[A][aPos]=b;groups[B][bPos]=a;
                std::swap(where[a],where[b]);std::swap(index[a],index[b]);
                tree[A]=std::move(x);tree[B]=std::move(y);
                ++accepted;stable=0;
            }else if(++stable>=SB_TERMINAL_INIT_STALE&&tried>=4500)break;
        }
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
        const int lim=std::max(0,std::min({SWAP_PROBES,m.m/3+5,m.budget-exact-22}));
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
                               const std::vector<unsigned char>& exclude){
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
            std::array<int,14> edge_idx;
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
        }
    }
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
    std::cerr<<"D2REUSERS "<<m.cut_tape.size()<<' '<<overlap<<' '<<exact<<' '<<superset<<' '
             <<offers.size()<<' '<<actions<<' '<<std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-begin).count()<<'\n';
#endif
}

static std::vector<unsigned char> terminal_mst_cut(Model& m,std::vector<std::vector<int>>& group,std::vector<Edges>& known,const std::vector<unsigned char>& exclude={}) {
    using Clock=certified_mst::Clock;
    const auto start=Clock::now();
    const int prefix=m.used;
    auto options=[](int n,int na,const std::vector<std::pair<int,int>>& t){
        if constexpr(D2_CUT_FAST)return ahc045_treecut_flat::options(n,na,t);
        else return ahc045_treecut::options(n,na,t);
    };
    std::vector<unsigned char> blocked(m.m),already(m.m);
    const auto stop=std::min(m.stop-std::chrono::milliseconds(10),start+std::chrono::milliseconds(D2_CUT_MS));
    const auto probe_start=stop-std::chrono::milliseconds(2);
    const auto plan_stop=[&]{return !D2_CUT_FIXED&&Clock::now()>=probe_start;};
    const auto apply_stop=[&]{return !D2_CUT_FIXED&&Clock::now()>=stop;};
    int budget=std::min(D2_CUT_CAP,(m.budget-m.used)/(D2_CUT_AFTER==2?1:3));
    if(budget<=0||Clock::now()>=stop)return blocked;
    const int minA=D2_BICUT==3?1:2;
    const int minB=2;
    std::vector<int> pool;
    for(int h=0;h<m.m;++h)if((exclude.empty()||!exclude[h])&&(int)group[h].size()>=std::min(minA,minB)&&(int)group[h].size()<=m.limit-minA)pool.push_back(h);
    using Mask=uint32_t;
    struct Pair {int a,b;float near,value;};
    std::vector<Pair> chosen;
    std::vector<unsigned char> seen(size_t(m.m)*m.m);
    std::vector<std::pair<float,int>> near;
    constexpr int K=6;
    int dead=0,truncated=0;
    // Exact pruning: if all but one crossing edge have lower bound strictly
    // above the largest upper bound of the original forest, Kruskal will have
    // connected each original group before any second crossing can matter.
    std::vector<float> old_hi(m.m,0);
    if constexpr(D2_CUT_GEN>0)for(int a:pool){
        if(group[a].size()==2)old_hi[a]=m.upper[m.edge(group[a][0],group[a][1])];
        for(auto [x,y]:known[a])old_hi[a]=std::max(old_hi[a],m.upper[m.edge(x,y)]);
    }
    for(int a:pool){
        if(plan_stop())break;
        if((int)group[a].size()<minA||(minA==1&&group[a].size()!=1))continue;
        near.clear();
        for(int b:pool)if(a!=b && (int)group[b].size()>=minB && (int)(group[a].size()+group[b].size())<=m.limit){
            float best=1e9;
            const float hi=std::max(old_hi[a],old_hi[b]);
            int through=0;
            for(int x:group[a])for(int y:group[b]){
                int e=m.edge(x,y);
                best=std::min(best,m.cost[e]);
                if constexpr(D2_CUT_GEN>0)through+=m.lower[e]<=hi;
            }
            if constexpr(D2_CUT_GEN>0)if(through<2){++dead;continue;}
            near.emplace_back(best,b);
        }
        const int take=std::min(K,int(near.size()));
        std::partial_sort(near.begin(),near.begin()+take,near.end());
        for(int i=0;i<take;++i){
            auto [v,b]=near[i];
            auto [x,y]=std::minmax(a,b);
            if(!std::exchange(seen[size_t(x)*m.m+y],1))chosen.push_back({a,b,v,0});
        }
    }
    std::vector<std::array<std::pair<int,int>,4>> samples;
    if constexpr(D2_CUT_GEN==2){
        samples.resize(m.n);
        auto hash=[](uint64_t a){
            a=(a^(a>>30))*0xbf58476d1ce4e5b9ULL;
            a=(a^(a>>27))*0x94d049bb133111ebULL;
            return a^(a>>31);
        };
        for(int city=0;city<m.n;++city){
            auto r=m.pos[city];
            for(int k=0;k<4;++k){
                uint64_t h=hash(1ULL+4*city+k);
                samples[city][k]={r.lx+int(h%(r.rx-r.lx+1)),r.ly+int((h>>32)%(r.ry-r.ly+1))};
            }
        }
    }
    auto predicted=[&](Pair& q,int sample){
        const auto &A=group[q.a],&B=group[q.b];
        std::vector<int> ids=A;ids.insert(ids.end(),B.begin(),B.end());
        int na=A.size(),n=ids.size();
        auto length=[&](int x,int y){
            int e=m.edge(x,y);
            if constexpr(D2_CUT_GEN==2)if(sample>=0){
                auto [a,b]=samples[x][sample];auto [c,d]=samples[y][sample];
                const int dx=m.pos[x].x()-m.pos[y].x(),dy=m.pos[x].y()-m.pos[y].y();
                int sx=a-c,sy=b-d;
                float f=float(std::sqrt(double(sx*sx+sy*sy))-.5f-std::sqrt(double(dx*dx+dy*dy)));
                return std::clamp(m.cost[e]+0.8f*f,m.lower[e],m.upper[e]);
            }
            return m.cost[e];
        };
        struct E{int a,b;float w;};
        std::vector<E> es;
        es.reserve(65);
        float base=0,total=0;
        auto old=[&](int g){
            if(group[g].size()==1)return;
            if(group[g].size()==2) {
                int a=std::find(ids.begin(),ids.end(),group[g][0])-ids.begin(),
                    b=std::find(ids.begin(),ids.end(),group[g][1])-ids.begin();
                float w=length(ids[a],ids[b]);base+=w;es.push_back({a,b,w});return;
            }
            assert(known[g].size()+1==group[g].size());
            for(auto [u,v]:known[g]){
                int i=std::find(ids.begin(),ids.end(),u)-ids.begin(),j=std::find(ids.begin(),ids.end(),v)-ids.begin();
                assert(i<n&&j<n);
                float w=length(u,v);base+=w;es.push_back({i,j,w});
            }
        };
        old(q.a);old(q.b);
        for(int a=0;a<na;++a)for(int b=na;b<n;++b)es.push_back({a,b,length(ids[a],ids[b])});
        std::sort(es.begin(),es.end(),[](E x,E y){return std::tuple{x.w,x.a,x.b}<std::tuple{y.w,y.a,y.b};});
        std::array<int,15> parent;std::iota(parent.begin(),parent.end(),0);
        auto find=[&](int a){while(parent[a]!=a)a=parent[a]=parent[parent[a]];return a;};
        std::vector<std::pair<int,int>> T;
        std::vector<float> d;
        for(auto z:es){
            int a=find(z.a),b=find(z.b);
            if(a==b)continue;
            parent[a]=b;T.emplace_back(z.a,z.b);d.push_back(z.w);total+=z.w;
            if(int(T.size())==n-1)break;
        }
        float best=-1;
        for(auto cut:options(n,na,T))best=std::max(best,base-total+d[cut.edge]);
        return best;
    };
    std::vector<Pair> asks;
    int no_forecast=0;
    std::sort(chosen.begin(),chosen.end(),[](Pair a,Pair b){return std::tuple{a.near,a.a,a.b}<std::tuple{b.near,b.a,b.b};});
    for(auto z:chosen){
        if(plan_stop())break;
        if constexpr(D2_CUT_GEN>0)
            if(++truncated>D2_CUT_BOUNDCAP)break;
        float f=predicted(z,-1);
        if constexpr(D2_CUT_GEN==2){
            f=std::max(0.0f,f);
            for(int i=0;i<4;++i)f+=std::max(0.0f,predicted(z,i));
            f*=0.2f;
        }
        if(f<0.01f){++no_forecast;continue;}
        // Score predicted shift, only a guide to which aggregate oracle question to ask.
        z.value=f+0.04f*std::max(0.0f,m.width-z.near);
        asks.push_back(z);
    }
    std::sort(asks.begin(),asks.end(),[](Pair a,Pair b){return std::tuple{-a.value,a.a,a.b}<std::tuple{-b.value,b.a,b.b};});
    const int size=asks.size();
    int q=0,cert=0,empty=0,migrants=0;
    for(auto z:asks){
        if(q>=budget||apply_stop()||m.used>=m.budget)break;
        if(blocked[z.a]||blocked[z.b]||already[z.a]>=2||already[z.b]>=2)continue;
        const auto &A=group[z.a],&B=group[z.b];
        const int na=A.size(),nb=B.size();
        std::vector<int> ids=A;ids.insert(ids.end(),B.begin(),B.end());
        assert(ids.size()<=size_t(m.limit));
        auto T=m.query(ids,false,false);++q;++already[z.a];++already[z.b];
        std::vector<std::pair<int,int>> local;
        for(auto [x,y]:T){
            int u=std::find(ids.begin(),ids.end(),x)-ids.begin();
            int v=std::find(ids.begin(),ids.end(),y)-ids.begin();
            assert(u<(int)ids.size()&&v<(int)ids.size());local.emplace_back(u,v);
        }
        auto opts=options(ids.size(),na,local);
        if(opts.empty()){++empty;continue;}
        // Under a fixed reply, the removed edge is the only cost difference
        // among certified alternatives; its calibrated value is just ordering.
        auto compare=[&](auto o){
            auto [x,y]=T[o.edge];
            return std::tuple{m.cost[m.edge(x,y)],-std::popcount(o.a^((Mask(1)<<na)-1)), -o.edge};
        };
        auto opt=*std::max_element(opts.begin(),opts.end(),[&](auto a,auto b){return compare(a)<compare(b);});
        const auto [x,y]=T[opt.edge];
        const Mask ma=opt.a;
        auto [u,v]=local[opt.edge];
        assert((u<na)!=(v<na));
        std::vector<int> nextA,nextB;
        Edges eA,eB;
        for(int j=0;j<(int)ids.size();++j)((ma>>j&1)?nextA:nextB).push_back(ids[j]);
        assert(int(nextA.size())==na&&int(nextB.size())==nb);
        for(int j=0;j<(int)T.size();++j)if(j!=opt.edge){
            auto [r,s]=local[j];
            assert((ma>>r&1)==(ma>>s&1));
            ((ma>>r&1)?eA:eB).push_back(T[j]);
        }
        assert(eA.size()+1==nextA.size()&&eB.size()+1==nextB.size());
        ++cert;migrants+=std::popcount(ma^((Mask(1)<<na)-1));
        // Lock both targets in the active and shadow arms. The former commits
        // both memberships after their one certified response; the latter does neither.
        blocked[z.a]=blocked[z.b]=1;
        if constexpr(D2_BICUT==1||D2_BICUT==3){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
            std::cerr<<"D2SPLIT "<<z.a<<' '<<z.b<<' '<<m.used<<' '<<x<<' '<<y<<' '<<na;
            for(int k:A)std::cerr<<' '<<k;std::cerr<<'\n';
#endif
            group[z.a]=std::move(nextA);group[z.b]=std::move(nextB);
            known[z.a]=std::move(eA);known[z.b]=std::move(eB);
        }
    }
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
    std::cerr<<"D2CUTPREFIX "<<prefix<<'\n';
    std::cerr<<"D2CUTWORK "<<dead<<' '<<truncated<<' '<<budget<<'\n';
    std::cerr<<"D2CUT "<<pool.size()<<' '<<chosen.size()<<' '<<no_forecast<<' '<<size<<' '
             <<q<<' '<<cert<<' '<<empty<<' '<<migrants<<' '
             <<std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count()<<'\n';
#endif
    return blocked;
}

static void late_pair_rescue(Model& m,std::vector<std::vector<int>>& g,std::vector<Edges>& known,const std::vector<unsigned char>& blocked={},std::vector<unsigned char>* applied_group=nullptr){
    using C=certified_mst::Clock;
    const auto began=C::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(3),began+std::chrono::milliseconds(SB_LATE_MS));
    if(C::now()>=stop)return;
    std::vector<int> a,b;
    for(int h=0;h<m.m;++h)if(!blocked.empty()&&blocked[h])continue;else if(g[h].size()==1)a.push_back(h);else if(g[h].size()==2||(SB_LATE_LEAVES&&g[h].size()<=size_t(m.limit)&&!known[h].empty()))b.push_back(h);
    if(a.empty()||b.empty())return;
    auto ix=m.inequalities;std::sort(ix.begin(),ix.end());ix.erase(std::unique(ix.begin(),ix.end()),ix.end());
    struct Triangle{int A,B,u,v,w,old,left,right,r;float value;};
    struct Offer{int A,B,city,in_pair,why;float score;int cached=-1;};
    struct UnionProof{int A,B,city,in_pair,A2,city2,in_pair2,query_id;Edges tree;float score;};
    std::vector<UnionProof> full_cache;
    std::vector<int> combo;
    int full_questions=0,full_two=0,free_applied=0,duals_applied=0;
    auto requery=[&](const Offer& z){return g[z.B].size()>2&&(z.cached<0||D2_UNION_REQUERY);};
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
        int taken=0;
        const int cap=pair?(D2_MORE?7:5):(D2_MORE?11:8);
        int local_seen[11];
        for(int i=0;i<(int)near.size()&&taken<cap;++i) {
            const int u=near[i].u;
            if constexpr(D2_DEDUP&&D2_UNION>0)if(!pair&&g[B].size()+1<=size_t(m.limit)&&
                std::find(local_seen,local_seen+taken,u)!=local_seen+taken)continue;
            local_seen[taken++]=u;
            ask.push_back(near[i]);
        }
    }
    std::vector<int> seen_a(m.m),seen_b(m.m);
    const int initial=m.used, prior=moves.size();
    int left_abs=0;
    const int end_total=std::min(m.budget,m.used+SB_LATE_Q);
    const int reserve=can_use_larger?std::min(16,(end_total-m.used)/5):0;
    const int end_query=end_total-reserve;
    auto offer_key=[](const auto& x){
        return std::tuple{-x.score,x.A,x.B,x.in_pair};
    };
    auto exact_plans=[&](int quota,bool constrained){
        std::vector<ahc045_match::Edge> es;
        for(const auto& z:moves)es.push_back({z.A,z.B,std::max<int64_t>(1,std::llround(1024*z.score))});
        auto exact=ahc045_match::solve(m.m,m.m,es,true);
        if(!constrained)return exact;
        int used=0;
        for(int i:exact)used+=requery(moves[i]);
        if(used<=quota&&!D2_FORCE_FLOW)return exact; // a globally optimal uncapped solution is feasible
        std::vector<unsigned char> tier(m.m);
        std::vector<ahc045_quota::Edge> ee;ee.reserve(es.size());
        for(auto z:es)ee.push_back({z.l,z.r,z.w});
        for(const auto& z:moves)if(requery(z))tier[z.B]=1;
        return ahc045_quota::match(m.m,m.m,ee,tier,quota);
    };

    // Predict the whole-group probe with the fixed old tree plus the new star.
    // Only the actual oracle's integer reply is ever used for proof or output.
    auto evaluate_probe=[&](int B, int u, int second){
        const auto &G=g[B];
        int k=G.size(),n=k+1+(second>=0);
        assert(k>=3&&n<=15&&(int)known[B].size()+1==k);
        struct E{int a,b;float w;};
        std::array<int,15> ids{};
        std::copy(G.begin(),G.end(),ids.begin());ids[k]=u;
        if(second>=0)ids[k+1]=second;
        std::array<std::pair<int,int>,48> st{};
        int size=0;
        for(auto [a,b]:known[B]){
            const int x=std::find(ids.begin(),ids.begin()+k,a)-ids.begin();
            const int y=std::find(ids.begin(),ids.begin()+k,b)-ids.begin();
            assert(x<k&&y<k);st[size++]={x,y};
        }
        for(int a=k;a<n;++a)for(int b=0;b<a;++b)st[size++]={a,b};
        constexpr int samples=D2_RANK==2?4:1;
        float expected=0;
        auto hash=[](unsigned x){
            x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
        };
        for(int s=0;s<samples;++s){
            int px[15],py[15],mx[15],my[15];
            if constexpr(samples>1)for(int j=0;j<n;++j){
                auto p=m.pos[ids[j]];
                unsigned h=hash(ids[j]*17u+s*0x9e3779b9u);
                px[j]=p.lx+(h%(p.rx-p.lx+1));py[j]=p.ly+((h>>15)%(p.ry-p.ly+1));
                mx[j]=(p.lx+p.rx)/2;my[j]=(p.ly+p.ry)/2;
            }
            std::array<E,48> cand;
            float orig=0;
            for(int i=0;i<size;++i){
                auto [a,b]=st[i];int e=m.edge(ids[a],ids[b]);
                float w=m.cost[e];
                if constexpr(samples>1){
                    int x=px[a]-px[b],y=py[a]-py[b],dx=mx[a]-mx[b],dy=my[a]-my[b];
                    float shift=float(std::sqrt(double(x*x+y*y))-std::sqrt(double(dx*dx+dy*dy)));
                    w=std::clamp(w+0.5f*shift,m.lower[e],m.upper[e]);
                }
                cand[i]={a,b,w};if(i<k-1)orig+=w;
            }
            std::sort(cand.begin(),cand.begin()+size,[](E x,E y){return std::tuple{x.w,x.a,x.b}<std::tuple{y.w,y.a,y.b};});
            int par[15],deg[15]{},other[15]{};float edge_w[15]{};
            std::iota(par,par+n,0);
            auto find=[&](int a){while(a!=par[a]){par[a]=par[par[a]];a=par[a];}return a;};
            float total=0;
            for(int j=0,used=0;j<size&&used<n-1;++j){
                auto z=cand[j];
                int p=find(z.a),q=find(z.b);
                if(p!=q){par[p]=q;++used;total+=z.w;++deg[z.a];++deg[z.b];
                    other[z.a]=z.b;other[z.b]=z.a;edge_w[z.a]=edge_w[z.b]=z.w;}
            }
            float helpful[2]{-1,-1};
            for(int i=0;i<k;++i)if(deg[i]==1&&other[i]>=k)
                helpful[other[i]-k]=std::max(helpful[other[i]-k],edge_w[i]);
            float saved=0;
            if(second<0){
                if(helpful[0]>=0)saved=std::max(0.0f,orig-total+helpful[0]);
            }else{
                if(helpful[0]>=0&&helpful[1]>=0)saved=std::max(0.0f,orig-total+helpful[0]+helpful[1]);
                for(int j=0;j<2;++j)if(helpful[j]>=0&&deg[k+(j^1)]==1)
                    saved=std::max(saved,orig-total+helpful[j]+edge_w[k+(j^1)]);
            }
            expected+=saved;
        }
        return expected/samples;
    };

    int extension=0,free_queries=0,paid_before=-1,flow_runs=0,rank_shadow_agree=0;
    int current_charge=-1,plan_generation=-1;
    while(!ask.empty()&&C::now()<stop){
        if(m.used>=end_query){
            if constexpr(D2_EXTEND==0)break;
            if(m.used>=end_total||extension>=D2_MAX_EXTEND)break;
            if constexpr(D2_EXTEND==1) {
                // Prefer the frozen tape. Beyond its fixed stop, spend only a question
                // not used by the current best feasible allocation. If the tape did
                // not change, the previously found optimum is still feasible at q-1.
                if(plan_generation!=(int)moves.size()){
                    auto candidates=exact_plans(end_total-m.used,true);
                    ++flow_runs;
                    current_charge=0;
                    for(int i:candidates)current_charge+=requery(moves[i]);
                    plan_generation=moves.size();
                }
                if(paid_before<0)paid_before=current_charge;
                if(current_charge>=end_total-m.used)break;
                ++free_queries;
            } else if(m.used-end_query>=2)break;
            ++extension;
        }

        int choice=0;
        auto value=[&](const Triangle& z){return z.value-m.width*(0.12f*seen_a[z.A]+0.19f*seen_b[z.B]);};
        for(int j=1;j<(int)ask.size();++j)if(value(ask[j])>value(ask[choice]))choice=j;
        if constexpr(D2_RANK!=0&&D2_UNION>0){
            const int B=ask[choice].B;
            if(g[B].size()>=3&&g[B].size()+1<=size_t(m.limit)){
                int rank=choice;float best=evaluate_probe(B,ask[choice].u,-1);
                std::array<int,16> seen{};int nSeen=1;seen[0]=ask[choice].u;
                for(int i=0;i<(int)ask.size();++i)if(ask[i].B==B){
                    if(std::find(seen.begin(),seen.begin()+nSeen,ask[i].u)!=seen.begin()+nSeen)continue;
                    if(nSeen==(int)seen.size()||C::now()>=stop)break;
                    seen[nSeen++]=ask[i].u;
                    const float score=evaluate_probe(B,ask[i].u,-1);
                    if(std::tuple{score,value(ask[i]),-i}>std::tuple{best,value(ask[rank]),-rank})rank=i,best=score;
                }
                if constexpr(D2_RANK!=3)choice=rank;
                else if(rank==choice)++rank_shadow_agree;
            }
        }
        std::vector<Triangle> pack;
        auto take=[&](int i){
            auto z=ask[i];pack.push_back(z);++seen_a[z.A];
            if(i+1!=(int)ask.size())ask[i]=ask.back();ask.pop_back();
        };
        take(choice);
        const auto t=pack.front();
        if constexpr(D2_UNION>0){
            int B=t.B;
            const auto& G=g[B];
            if(G.size()>=3&&G.size()+1<=size_t(m.limit)){
                if constexpr(D2_UNION>=2){
                    if(G.size()+2<=size_t(m.limit)){
                        int c=-1;
                        for(int i=0;i<(int)ask.size();++i)if(ask[i].B==B&&ask[i].A!=t.A)
                            if(c<0||value(ask[i])>value(ask[c]))c=i;
                        if(c>=0&&value(ask[c])>=-0.16f*m.width)take(c);
                    }
                }
                auto union_set=G;
                for(auto z:pack)union_set.push_back(z.u);
                assert(union_set.size()<=size_t(m.limit));
                if constexpr(D2_UNION_AUDIT_ASSERT){
                    auto copy=union_set;std::sort(copy.begin(),copy.end());
                    assert(std::adjacent_find(copy.begin(),copy.end())==copy.end());
                }
                ++seen_b[B];
                auto R=m.query(union_set,false,false);
                ++full_questions;full_two+=pack.size()==2;
                std::array<int,15> deg{},par{};
                for(auto [a,b]:R){
                    int A=std::find(union_set.begin(),union_set.end(),a)-union_set.begin();
                    int B=std::find(union_set.begin(),union_set.end(),b)-union_set.begin();
                    assert(A<(int)union_set.size()&&B<(int)union_set.size());
                    ++deg[A];++deg[B];par[A]=b;par[B]=a;
                }
                double old=0;
                for(auto [a,b]:known[B])old+=m.cost[m.edge(a,b)];
                auto cache=[&](int l,int i,int j,int z,bool pair){
                    const int a=pack[i].A, u=pack[i].u, w=union_set[l];
                    assert(deg[l]==1&&par[l]==u);
                    const int a2=pair?pack[j].A:-1;
                    const int u2=pair?pack[j].u:-1;
                    const int w2=pair?union_set[z]:-1;
                    const int base_drop=pair?w2:pack.size()==2?pack[i^1].u:-1;
                    if(base_drop>=0)assert(deg[z]==1&&union_set[z]==base_drop&&w!=base_drop&&par[l]!=base_drop&&par[z]!=w);
                    assert(l<(int)G.size());
                    double now=0;
                    Edges edges;edges.reserve(G.size()-1);
                    for(auto [v,k]:R)if(v!=w&&k!=w&&v!=base_drop&&k!=base_drop){
                        edges.emplace_back(v,k);now+=m.cost[m.edge(v,k)];
                    }
                    assert(edges.size()+1==G.size());
                    // Original canonical MST + the very same leaf attachment edge(s)
                    // was a valid tree on the larger query. Cancel those edges after
                    // the query; deleting leaves also preserves canonical edge order.
                    const float merit=std::max(0.0,old-now)+1;
                    const int id=full_cache.size();
                    full_cache.push_back({a,B,u,w,a2,u2,w2,m.used,std::move(edges),merit});
                    if(pair)combo.push_back(id);else moves.push_back({a,B,u,w,2,merit,id});
                };
                std::vector<int> first[2];
                for(int l=0;l<(int)G.size();++l)if(deg[l]==1)
                    for(int i=0;i<(int)pack.size();++i)if(par[l]==pack[i].u)first[i].push_back(l);
                if(pack.size()==1){
                    for(int l:first[0])cache(l,0,0,-1,false);
                }else{
                    for(int i=0;i<2;++i){
                        int extra=int(G.size())+(i^1);
                        if(deg[extra]==1)for(int l:first[i])cache(l,i,i^1,extra,false);
                    }
                    if constexpr(D2_UNION>=2)
                        for(int l:first[0])for(int r:first[1])cache(l,0,1,r,true);
                }
                continue;
            }
        }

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
    if(moves.empty()&&combo.empty()){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
        std::cerr<<"LATEPAIR "<<prior<<' '<<m.used-initial<<' '<<left_abs<<" 0 0 0\n";
#endif
        return;
    }
    // A fresh clock check guards the optimizer when little wall time is left.
    if(C::now()>=m.stop-std::chrono::milliseconds(1))return;
    std::sort(moves.begin(),moves.end(),[&](const auto& x,const auto& y){return offer_key(x)<offer_key(y);});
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
    auto chosen=SB_LATE==3?greedy:exact;
    const int quota=end_total-m.used;
    int unlimited_charge=0;
    for(int i:exact)unlimited_charge+=requery(moves[i]);
    if constexpr(D2_QUOTA>0) if(SB_LATE!=3&&(unlimited_charge>quota||D2_FORCE_FLOW))
        chosen=exact_plans(quota,true);
    auto paid_value=[&](const auto &r){
        int used=0;int64_t total=0;
        for(int i:r) {
            if(requery(moves[i])){if(used>=quota)continue;++used;}
            total+=edges[i].w;
        }
        return total;
    };
    const auto base_value=paid_value(exact),selected_value=paid_value(chosen);
    if constexpr(D2_QUOTA) if(SB_LATE!=3&&selected_value<base_value) {
        // A mixed free/paid target is conservatively charged at the group node.
        // In that case the simple feasible filtered uncapped plan may be better.
        assert(D2_UNION);
        chosen=exact;
    }
    std::vector<int> multi_selected;
    if constexpr(D2_UNION>=2){
        if(!combo.empty()&&SB_LATE!=3){
            std::vector<int> left(m.m,-1),right(m.m,-1),full_left(m.m,-1),full_right(m.m,-1);
            std::vector<unsigned char> active(moves.size(),0);
            int paid=0;
            for(int i:chosen){
                auto z=moves[i];
                const bool pay=requery(z);
                if(pay&&paid>=quota)continue;
                paid+=pay;active[i]=1;left[z.A]=right[z.B]=i;
            }
            std::stable_sort(combo.begin(),combo.end(),[&](int i,int j){return full_cache[i].score>full_cache[j].score;});
            for(int i:combo){
                auto &z=full_cache[i];
                if(full_left[z.A]>=0||full_left[z.A2]>=0||full_right[z.B]>=0)continue;
                std::array<int,3> conflict={left[z.A],left[z.A2],right[z.B]};
                std::sort(conflict.begin(),conflict.end());
                float lost=0;int cnt=0;
                for(int j=0;j<3;++j)if(conflict[j]>=0&&(j==0||conflict[j]!=conflict[j-1])){
                    lost+=moves[conflict[j]].score;cnt+=requery(moves[conflict[j]]);
                }
                if(z.score<=lost||(D2_UNION_REQUERY&&paid-cnt>=quota))continue;
                for(int j:conflict)if(j>=0&&active[j]){
                    auto t=moves[j];active[j]=0;left[t.A]=right[t.B]=-1;paid-=requery(t);
                }
                full_left[z.A]=full_left[z.A2]=full_right[z.B]=i;paid+=D2_UNION_REQUERY!=0;
                multi_selected.push_back(i);
            }
            if(!multi_selected.empty()){
                // Only fill forced-free vertices; disjoint earlier exchanges are preserved.
                for(int i=0;i<(int)moves.size();++i)if(!active[i]){
                    auto z=moves[i];
                    if(left[z.A]>=0||right[z.B]>=0||full_left[z.A]>=0||full_right[z.B]>=0)continue;
                    if(requery(z)&&paid>=quota)continue;
                    active[i]=1;left[z.A]=right[z.B]=i;paid+=requery(z);
                }
                chosen.clear();
                for(int i=0;i<(int)moves.size();++i)if(active[i])chosen.push_back(i);
            }
        }
    }

    int applied=0,certs=0;
    for(int i:chosen){
        auto z=moves[i];
        assert(g[z.A].size()==1&&g[z.A][0]==z.city);
        int j=std::find(g[z.B].begin(),g[z.B].end(),z.in_pair)-g[z.B].begin();
        assert(j<(int)g[z.B].size());
        Edges replacement;
        if(!requery(z)&&z.cached>=0)replacement=full_cache[z.cached].tree;
        if(requery(z)){
            if(m.used>=end_total||C::now()+std::chrono::milliseconds(2)>=m.stop)continue;
            auto trial=g[z.B];trial[j]=z.city;
            // Membership changes only after its own full MST query. In the shadow,
            // perform the same query but leave memberships and all tree outputs unchanged.
            replacement=m.query(trial,false,false);++certs;
        }
        if constexpr(SB_LATE==1||SB_LATE==3){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
            if(!requery(z)&&z.cached>=0)
                std::cerr<<"D2INDUCED "<<z.B<<' '<<full_cache[z.cached].query_id<<'\n';
            std::cerr<<"LATEACTION "<<z.A<<' '<<z.B<<' '<<z.city<<' '<<z.in_pair<<' '
                     <<g[z.B].size()<<' '<<z.why<<'\n';
#endif
            free_applied+=!requery(z)&&z.cached>=0;
            if(applied_group)(*applied_group)[z.A]=(*applied_group)[z.B]=1;
            std::swap(g[z.A][0],g[z.B][j]);
            known[z.B]=std::move(replacement);known[z.A].clear();++applied;
        }
    }
    for(int i:multi_selected){
        auto& z=full_cache[i];
        assert(g[z.A].size()==1&&g[z.A2].size()==1&&z.A!=z.A2&&g[z.A][0]==z.city&&g[z.A2][0]==z.city2);
        int x=std::find(g[z.B].begin(),g[z.B].end(),z.in_pair)-g[z.B].begin();
        int y=std::find(g[z.B].begin(),g[z.B].end(),z.in_pair2)-g[z.B].begin();
        assert(x<(int)g[z.B].size()&&y<(int)g[z.B].size()&&x!=y);
        auto tree=z.tree;
        if constexpr(D2_UNION_REQUERY>0){
            if(m.used>=end_total||C::now()+std::chrono::milliseconds(2)>=m.stop)continue;
            auto trial=g[z.B];trial[x]=z.city;trial[y]=z.city2;
            tree=m.query(trial,false,false);++certs;
        }
        if constexpr(SB_LATE==1||SB_LATE==3){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
            if constexpr(D2_UNION_REQUERY==0)std::cerr<<"D2INDUCED "<<z.B<<' '<<z.query_id<<'\n';
            std::cerr<<"LATEACTION "<<z.A<<' '<<z.B<<' '<<z.city<<' '<<z.in_pair<<' '<<g[z.B].size()<<" 4\n";
            std::cerr<<"LATEACTION "<<z.A2<<' '<<z.B<<' '<<z.city2<<' '<<z.in_pair2<<' '<<g[z.B].size()<<" 4\n";
#endif
            if(applied_group)(*applied_group)[z.A]=(*applied_group)[z.A2]=(*applied_group)[z.B]=1;
            std::swap(g[z.A][0],g[z.B][x]);std::swap(g[z.A2][0],g[z.B][y]);
            known[z.B]=std::move(tree);known[z.A].clear();known[z.A2].clear();
            applied+=2;free_applied+=D2_UNION_REQUERY==0;++duals_applied;
        }
    }

#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
    std::cerr<<"D2UNION "<<full_questions<<' '<<full_two<<' '<<full_cache.size()<<' '<<combo.size()<<' '
      <<free_applied<<' '<<duals_applied<<'\n';
    if constexpr(D2_RANK==3)std::cerr<<"D2RSHADOW "<<rank_shadow_agree<<'\n';
    std::cerr<<"D2CTRL "<<quota<<' '<<unlimited_charge<<' '<<extension<<' '<<free_queries<<' '
      <<paid_before<<' '<<flow_runs<<' '<<base_value<<' '<<selected_value<<' '<<applied<<' '<<certs<<'\n';
    std::cerr<<"LATEPAIR "<<prior<<' '<<m.used-initial<<' '<<left_abs<<' '<<greedy.size()<<' '
      <<exact.size()<<' '<<chosen.size()<<' '<<sum(greedy)<<' '<<sum(exact)<<' '
      <<std::chrono::duration_cast<std::chrono::nanoseconds>(C::now()-began).count()<<' '
      <<applied<<' '<<certs<<'\n';
#endif
}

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
    std::vector<float> prior_costs;
    if constexpr(GROUP_ENABLE){
      PriorRegroup position_model(model);
      auto [tried,changed]=position_model.refine(group);
      if constexpr(SWAP_MODE>=0)prior_costs=std::move(position_model.w);
#ifdef AHC045_DIAGNOSTIC
      std::cerr<<"GROUP "<<tried<<' '<<changed<<'\n';
#endif
    }
    std::vector<Edges> known(model.m);
    if constexpr(SWAP_MODE>=0)Boundary045(model,group,known,prior_costs).run();
    const int strict_q=model.budget;
    if constexpr(SB_REDIRECT>0) {
        int singles=0,eligible=0,certify=0;
        for(int h=0;h<model.m;++h){
            const int k=group[h].size();
            singles+=(k==1);
            eligible+=(k>=2&&k<=model.limit);
            certify+=(k>=3&&k<=model.limit&&known[h].empty());
        }
        const int transfer=std::min({SB_REDIRECT,singles,eligible, std::max(0,strict_q-model.used-certify)});
        if(singles>=2&&eligible>=2)model.budget-=transfer;
    }
    if constexpr(ADAPT_MODE<0)model.fit(group,known);
    else Adaptive045(model,group,known).run();
    model.budget=strict_q;
    if constexpr(LATENT_ENABLE)latent(model);
    certified_mst::Stats sum;
#if AHC045_ARM == 2
    certified_mst::WitnessIndex witness(model.n,model.safeOrders());
    for(int g=0;g<model.m;++g) if(known[g].empty() && group[g].size()>1) {
        known[g]=model.mst(group[g],true).second;
        const auto stats=certified_mst::repair(model.n,group[g],known[g],model.cost,witness,model.stop);
        sum.first_bad+=stats.first_bad;
        sum.swaps+=stats.swaps;
        sum.inserted_bad+=stats.inserted_bad;
        sum.remaining+=stats.remaining;
        sum.exhausted+=stats.exhausted;
        sum.dead+=stats.dead;
        sum.checked+=stats.checked;
    }
#endif
    if constexpr(D2_BICUT>0){
        const int save=model.budget;
        model.budget=std::min(save,model.used+SB_LATE_Q);
        if constexpr(D2_CUT_AFTER){
            std::vector<unsigned char> done(model.m);
            if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known,{},&done);
            terminal_mst_cut(model,group,known,done);
        }else{
            auto blocked=terminal_mst_cut(model,group,known);
            if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known,blocked);
        }
        model.budget=save;
    }else if constexpr(D2_REUSE==1||D2_REUSE==2){
        std::vector<unsigned char> done(model.m);
        if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known,{},&done);
        terminal_reuse_cuts(model,group,known,done);
    }else if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);
    std::cout<<"!\n";
    for(int g=0;g<model.m;++g) {
        const auto& c=group[g];
        for(int i=0;i<int(c.size());++i) std::cout<<c[i]<<(i+1==int(c.size())?'\n':' ');
        if(known[g].empty()) known[g]=model.mst(c,true).second;
        for(auto [a,b]:known[g]) std::cout<<a<<' '<<b<<'\n';
    }
    std::cout<<std::flush;
#ifdef AHC045_DIAGNOSTIC
    std::cerr<<"CERT "<<model.used<<' '<<model.inequalities.size()<<' '
             <<model.extra_projection<<' '<<sum.first_bad<<' '<<sum.swaps<<' '
             <<sum.inserted_bad<<' '<<sum.remaining<<' '<<sum.exhausted<<' '
             <<sum.dead<<' '<<sum.checked<<'\n';
#endif
}

#endif
