#pragma once
// Proposal only. For a complete undirected graph with certified edge bounds.
#include <algorithm>
#include <compare>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace ahc_mst_restriction_guard {
struct Key{
    std::int64_t length;
    std::uint64_t tie;  // actual globally stable unique Kruskal edge id
    auto operator<=>(const Key&)const=default;
};
struct Interval{std::int64_t lo,hi;std::uint64_t tie;};
struct Result{
    Key upper_a{},upper_b{};
    bool strict_both=false,one_early_both=false,preserve_a=false,preserve_b=false;
};
// In every compatible world, form the MST with (true length, global tie).
// Every true canonical edge of the protected group will be present in the
// union's canonical MST and can be read off by endpoint filtering alone.
// Contract: bounds actually bracket true weights for every graph edge; no
// clipping/rounding on the caller's behalf. Return null on duplicate vertices,
// invalid bounds, duplicate tie priorities, or groups outside the size cap.
template<class Edge>
std::optional<Result> check(std::span<const int> A,std::span<const int> B,Edge edge){
    if(A.empty()||B.empty()||A.size()+B.size()>128)return std::nullopt;
    std::vector<int> g(A.begin(),A.end());g.insert(g.end(),B.begin(),B.end());
    auto used=g;std::sort(used.begin(),used.end());
    if(used[0]<0||std::adjacent_find(used.begin(),used.end())!=used.end())return std::nullopt;
    int n=g.size(),a=A.size(),b=B.size();
    std::vector<Interval> t(n*n);
    std::vector<std::uint64_t> keys;
    for(int u=0;u<n;++u)for(int v=u+1;v<n;++v){
        auto [x,y]=std::minmax(g[u],g[v]);const auto z=edge(x,y);
        if(z.lo>z.hi)return std::nullopt;
        t[u*n+v]=t[v*n+u]=z;keys.push_back(z.tie);
    }
    std::sort(keys.begin(),keys.end());
    if(std::adjacent_find(keys.begin(),keys.end())!=keys.end())return std::nullopt;
    constexpr Key bottom{std::numeric_limits<std::int64_t>::min(),0};
    auto low=[&](int x,int y){const auto e=t[x*n+y];return Key{e.lo,e.tie};};
    auto high=[&](int x,int y){const auto e=t[x*n+y];return Key{e.hi,e.tie};};
    auto bottleneck=[&](int p,int q){
        std::vector<std::optional<Key>> best(q);std::vector<unsigned char> used(q);
        Key r=bottom;best[0]=bottom;
        for(int it=0;it<q;++it){
            int u=-1;
            for(int x=0;x<q;++x)if(!used[x]&&best[x]&&(u<0||*best[x]<*best[u]))u=x;
            if(u<0)return bottom;
            used[u]=1;r=std::max(r,*best[u]);
            for(int x=0;x<q;++x)if(!used[x]){
                const auto w=high(u+p,x+p);
                if(!best[x]||w<*best[x])best[x]=w;
            }
        }
        return r;
    };
    const Key kA=bottleneck(0,a),kB=bottleneck(a,b);
    const Key upper=std::max(kA,kB);int early=0;
    for(int x=0;x<a;++x)for(int y=a;y<n;++y)early+=low(x,y)<=upper;
    auto only=[&](int start,int sz,int outside,int outsz,Key tau){
        // A simple excursion out of the protected group would use two
        // potential early crosses into the same lower-bound component.
        std::vector<int> p(outsz),crosses(outsz);
        std::iota(p.begin(),p.end(),0);
        auto root=[&](int x){while(p[x]!=x){p[x]=p[p[x]];x=p[x];}return x;};
        for(int x=0;x<outsz;++x)for(int y=x+1;y<outsz;++y)
            if(low(outside+x,outside+y)<=tau)p[root(x)]=root(y);
        for(int x=start;x<start+sz;++x)for(int y=0;y<outsz;++y)
            if(low(x,outside+y)<=tau&&++crosses[root(y)]>1)return false;
        return true;
    };
    return Result{kA,kB,early==0,early<=1,a==1||only(0,a,a,b,kA),b==1||only(a,b,0,a,kB)};
}
}
