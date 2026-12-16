#!/usr/bin/env python3
"""Choose two same-day closures whose union exposes a new two-edge short path."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-asym21.cpp').read_text()
a='namespace asym21 {'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_CHAIN21
#define AHC017_CHAIN21 0
#endif
namespace asym21 {''')
a='''        no_victim=0,exact=0,valid=0,accepted=0,root_skips=0;'''
assert s.count(a)==1
s=s.replace(a,'''        no_victim=0,exact=0,valid=0,accepted=0,root_skips=0,chains=0,shortcuts=0;''')
a='''bundle17::Set offer(Holes& h,'''
assert s.count(a)==1
s=s.replace(a,'''// Chain u--a--v--c--w. Opening both may pass d(u)+a+c
// to w, which does not appear in isolated before-state edge prices.
// Overlap with another detour can remove the benefit; proposal only.
I64 chain_value(const Graph& g,const sparse17::Price& guide,int day,int a,int b){
    const auto p=g.e[a],q=g.e[b];
    const int middle=(p.a==q.a||p.a==q.b)?p.a:p.b;
    if(middle!=q.a&&middle!=q.b)return 0;
    const int u=p.a^p.b^middle,v=q.a^q.b^middle;
    I64 gain=0;
    for(int i=0;i<guide.n;++i){
        const auto& t=guide.cache[day*guide.n+i];
        const int du=t.dist[u],dv=t.dist[v],dm=t.dist[middle];
        const int to_v=std::min(dv,dm+q.w)-du-p.w-q.w;
        const int to_u=std::min(du,dm+p.w)-dv-p.w-q.w;
        if(to_v>0)gain+=I64(to_v)*(t.tout[v]-t.tin[v])*guide.sites.weight[i];
        if(to_u>0)gain+=I64(to_u)*(t.tout[u]-t.tin[u])*guide.sites.weight[i];
    }
    return gain;
}
'''+a)
a='''    const int seeds=AHC017_B21>=3?4:1;
    for(int i=0;i<seeds;++i){
        int u=index.random(da,rng);
        if(u<0||u==a){u=index.random(da,rng);if(u<0||u==a)continue;}'''
b='''    std::vector<std::pair<int,I64>> near;
    if constexpr(AHC017_CHAIN21){
        const auto e=g.e[a];
        for(int endpoint:{e.a,e.b})for(int k=g.off[endpoint];k<g.off[endpoint+1];++k){
            const int other=g.adj[k].id;
            if(other==a||x[other]!=da)continue;
            const auto synergy=chain_value(g,guide,da,a,other);
            if(synergy>0)++prof.shortcuts;
            near.emplace_back(other,synergy);
        }
        std::sort(near.begin(),near.end(),[](auto a,auto b){
            return std::pair(a.second,a.first)>std::pair(b.second,b.first);
        });
        prof.chains+=!near.empty();
    }
    const int seeds=AHC017_B21>=3?4:1;
    for(int i=0;i<seeds;++i){
        int u=index.random(da,rng);
        if(u<0||u==a){u=index.random(da,rng);if(u<0||u==a)continue;}
        I64 extra=0;
        if constexpr(AHC017_CHAIN21)if(i<int(near.size())&&i<seeds/2){
            u=near[i].first;
            if constexpr(AHC017_CHAIN21>=2)extra=near[i].second;
        }'''
assert s.count(a)==1
s=s.replace(a,b)
a='''std::int64_t(6000)*guide.close_risk(db,u):0;'''
assert s.count(a)==1
s=s.replace(a,'''std::int64_t(6000)*guide.close_risk(db,u)+extra:0;''')
a='''<<" asym_accept="<<as.accepted<<" asym_prune="<<as.root_skips<<" asym_gain="<<as.gains<<' ';'''
assert s.count(a)==1
s=s.replace(a,'''<<" asym_accept="<<as.accepted<<" asym_prune="<<as.root_skips<<" asym_gain="<<as.gains
             <<" asym_chain="<<as.chains<<" asym_shortcut="<<as.shortcuts<<' ';''')
(p/'engine-chain21.cpp').write_text(s)
