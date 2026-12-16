#ifndef AHC017_WARM_RESERVE
#define AHC017_WARM_RESERVE 1
#endif
namespace warmreserve17 {
// Known open alternative endpoint paths give a finite exact upper bound on
// distance inflation when closing one edge, not a lower bound or lane promise.
struct Route {int length=INF_D;std::vector<int> ids;};
using Pair=std::array<Route,2>;
struct Stats{int first=0,second=0,visits=0,known=0,floor=0,same=0,elapsed=0;} stats;
Route find(const Graph& g,int e,int ban,const std::vector<Tree>& landmark,int nr,
           QueueFast& pq,int* dist,int* parent,int* h,TP end){
    const int from=g.e[e].a,to=g.e[e].b;pq.reset();
    for(int v=0;v<g.n;++v){
        h[v]=0;dist[v]=INF_D;
        for(int i=0;i<nr;i+=2)h[v]=std::max(h[v],std::abs(landmark[i].dist[v]-landmark[i].dist[to]));
    }
    dist[from]=0;pq.put({h[from],from});int pops=0;
    while(pq.size){
        auto top=pq.get(); int v=top.v;
        if(top.dist!=dist[v]+h[v])continue;
        if(((++pops)&127)==0&&SearchClock::now()>=end)return {};
        if(v==to){
            Route z;z.length=dist[to];
            while(v!=from){const int id=parent[v];z.ids.push_back(id);v^=g.e[id].a^g.e[id].b;}
            std::reverse(z.ids.begin(),z.ids.end());return z;
        }
        for(int k=g.off[v];k<g.off[v+1];++k){
            const auto ar=g.adj[k]; 
            if(ar.id==e||ar.id==ban||dist[v]+ar.w>=dist[ar.to])continue;
            dist[ar.to]=dist[v]+ar.w;parent[ar.to]=ar.id;pq.put({dist[ar.to]+h[ar.to],ar.to});
        }
    }
    return {};
}
std::vector<Pair> make(const Graph& g,const std::vector<Tree>& table,int nr,
                       const std::vector<int>& order,TP end){
    std::vector<Pair> out(g.m);
    QueueFast pq(2*g.m+3);int dist[MAXV],parent[MAXV],h[MAXV];
    const auto begin=SearchClock::now();
    for(int e:order){
        if(SearchClock::now()>=end)break;
        auto &p=out[e];p[0]=find(g,e,-1,table,nr,pq,dist,parent,h,end);
        if(p[0].ids.empty())continue;
        ++stats.first;
        const int mid=p[0].ids[p[0].ids.size()/2];
        if(AHC017_WARM_RESERVE>=2){
            p[1]=find(g,e,mid,table,nr,pq,dist,parent,h,end);
            stats.second+=!p[1].ids.empty();
        }
    }
    stats.elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(SearchClock::now()-begin).count();
    return out;
}
}
