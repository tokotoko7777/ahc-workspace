#pragma once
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
