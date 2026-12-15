#pragma once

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
