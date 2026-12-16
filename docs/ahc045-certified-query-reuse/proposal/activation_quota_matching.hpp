#pragma once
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
