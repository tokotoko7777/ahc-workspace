#define AHC017_NO_MAIN 1
#define AHC017_WARM_RESERVE 2
#include "engine-route-reserve.cpp"
using Mat=std::array<std::array<int,16>,16>;
Mat floyd(const Graph& g,const std::vector<char>& close){
    Mat ds{};
    for(int v=0;v<g.n;++v)for(int u=0;u<g.n;++u)ds[v][u]=v==u?0:INF_D;
    for(int e=0;e<g.m;++e)if(!close[e]){
        auto a=g.e[e];ds[a.a][a.b]=ds[a.b][a.a]=std::min(ds[a.a][a.b],a.w);
    }
    for(int z=0;z<g.n;++z)for(int v=0;v<g.n;++v)for(int u=0;u<g.n;++u)
        ds[v][u]=std::min(ds[v][u],ds[v][z]+ds[z][u]);
    return ds;
}
int main(){
    std::mt19937 rng(0xc34ad7);
    int nq=0,nb=0,disconnected=0,ntight=0;
    for(int it=0;it<360;++it){
        Roads r;r.n=3+rng()%12;r.d=5;r.k=20;
        for(int v=1;v<r.n;++v)r.e.push_back({v,int(rng()%v),1+int(rng()%11)});
        for(int j=0;j<r.n;++j){
            const int a=rng()%r.n,b=(a+1+rng()%(r.n-1))%r.n;
            r.e.push_back({a,b,1+int(rng()%24)});
        }
        r.m=r.e.size();
        Graph g(r);std::vector<int> colors(g.m,-1);Distances sys(g,colors);
        std::vector<Tree> landmarks(g.n);
        for(int v=0;v<g.n;++v)assert(sys.initialize(landmarks[v],v,3));
        int dst[MAXV],par[MAXV],h[MAXV];QueueFast pq(2*g.m+3);
        for(int e=0;e<g.m;++e){
            auto edge=g.e[e];
            const auto end=SearchClock::now()+std::chrono::seconds(4);
            const auto first=warmreserve17::find(g,e,-1,landmarks,g.n,pq,dst,par,h,end);
            for(int ban:{-1,first.ids.empty()?-1:first.ids[first.ids.size()/2]}){
                auto path=warmreserve17::find(g,e,ban,landmarks,g.n,pq,dst,par,h,end);
                std::vector<char> closed(g.m,0);closed[e]=1;
                if(ban>=0)closed[ban]=1;
                auto exact=floyd(g,closed);
                assert(path.length==exact[edge.a][edge.b]);++nq;
                if(path.length==INF_D){++disconnected;continue;}
                int v=edge.a,len=0;
                for(int id:path.ids){
                    assert(id!=e&&id!=ban);
                    const auto adj=g.e[id];assert(adj.a==v||adj.b==v);
                    v^=adj.a^adj.b;len+=adj.w;
                }
                assert(v==edge.b&&len==path.length);
                // More closures, not hitting the chosen certificate path.
                for(int j=g.n-1;j<g.m;++j)
                    if(j!=e&&std::find(path.ids.begin(),path.ids.end(),j)==path.ids.end()&&rng()%3==0)closed[j]=1;
                closed[e]=0;
                for(int j=0;j<g.m;++j)colors[j]=closed[j]?3:-1;
                const int root=rng()%g.n;Tree old;
                if(!sys.initialize(old,root,3))continue;
                closed[e]=1;auto after=floyd(g,closed);
                I64 sum=0;for(int u=0;u<g.n;++u){
                    assert(after[root][u]<INF_D);
                    sum+=I64(after[root][u])-old.dist[u];
                }
                const int child=old.parent[edge.a]==e?edge.a:old.parent[edge.b]==e?edge.b:-1;
                const I64 cap=child>=0?I64(old.tout[child]-old.tin[child])*std::max(0,len-edge.w):0;
                assert(sum>=0&&sum<=cap);++nb;ntight+=sum==cap;
                std::fill(colors.begin(),colors.end(),-1);
            }
        }
    }
    std::cout<<nq<<" independent A* endpoints ("<<disconnected
             <<" disconnected), "<<nb<<" replacement path upper bounds ("<<ntight<<" tight)\n";
}
