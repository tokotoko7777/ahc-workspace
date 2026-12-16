#ifndef AHC017_WARM_ENDPOINT
#define AHC017_WARM_ENDPOINT 0
#endif
namespace endwarm17 {
struct Meter{int queries=0,pops=0,cutoff=0,ties=0,new_ties=0,useful=0,zero=0;} met;
struct Query {
    const Graph& g;
    const std::vector<int>& colors;
    QueueFast que;
    std::vector<int> stamp,dist;
    int epoch=0;
    Query(const Graph& g,const std::vector<int>& colors)
        :g(g),colors(colors),que(AHC017_WARM_ENDPOINT?3*g.m+2*g.n+16:3),
         stamp(AHC017_WARM_ENDPOINT?g.n:0),dist(AHC017_WARM_ENDPOINT?g.n:0){}
    int edge_increase(int edge,int day,int bound) {
        if constexpr(!AHC017_WARM_ENDPOINT)return 0;
        assert(colors[edge]==day);
        const auto e=g.e[edge];
        ++epoch;++met.queries;
        que.reset();stamp[e.a]=epoch;dist[e.a]=0;que.put({0,e.a});
        const int cap=std::min(bound,INF_D/2)+e.w;
        while(que.size){
            const auto [w,u]=que.get();
            if(stamp[u]!=epoch||dist[u]!=w)continue;
            if(w>cap){++met.cutoff;return bound+1;}
            ++met.pops;
            if(u==e.b)return std::max(0,w-e.w);
            for(int p=g.off[u];p<g.off[u+1];++p){
                const auto e=g.adj[p];
                if(colors[e.id]==day)continue;
                const int q=w+e.w;
                if(q>cap)continue;
                if(stamp[e.to]!=epoch||q<dist[e.to]){
                    stamp[e.to]=epoch;dist[e.to]=q;que.put({q,e.to});
                }
            }
        }
        ++met.cutoff;return bound+1;
    }
};
}
