#pragma once
// Nonnegative distances with a small budget on the number of marked edges used
// on a path; the supplied budget cost is 0 or 1 per traversal.
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <queue>
#include <utility>
#include <vector>
namespace bounded_shortest {
struct Edge{int to,dist,mark;};
inline std::vector<std::uint32_t> layers(const std::vector<std::vector<Edge>>& adj,int s,int tag,int max_use,
                  std::uint32_t infinity=1000000000){
    const int n=adj.size();
    assert(n>0&&0<=s&&s<n&&0<=max_use&&0<infinity);
    std::vector<std::uint32_t> d(std::size_t(max_use+1)*n,infinity);
    using Q=std::pair<std::uint32_t,int>;
    std::priority_queue<Q,std::vector<Q>,std::greater<>> q;
    d[s]=0;q.emplace(0,s);
    while(!q.empty()){
        auto [f,v]=q.top();q.pop();
        if(d[v]!=f)continue;
        const int b=v/n,u=v%n;
        for(auto e:adj[u]){
            const int j=b+(e.mark==tag);
            if(j>max_use)continue;
            const auto z=std::uint64_t(f)+e.dist;
            const int to=j*n+e.to;
            if(z<d[to]){d[to]=z;q.emplace(z,to);}
        }
    }
    // Return "at most j" rather than "exactly j".
    for(int j=1;j<=max_use;++j)for(int v=0;v<n;++v)d[j*n+v]=std::min(d[j*n+v],d[(j-1)*n+v]);
    return d;
}
}
