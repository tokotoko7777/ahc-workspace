#pragma once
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
