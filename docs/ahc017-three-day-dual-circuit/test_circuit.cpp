#define AHC017_NO_MAIN
#include "circuit.cpp"
#include <fstream>
int main(int argc,char** argv){
    assert(argc>=3&&argc%2==1);
    int graphs=0,eligible=0,forced=0;
    for(int it=1;it<argc;it+=2){
        std::ifstream f(argv[it]),sol(argv[it+1]);
        std::cin.rdbuf(f.rdbuf());std::cin.clear();
        Roads r;assert(r.read());
        std::vector<std::pair<int,int>> xy(r.n);
        for(auto& [x,y]:xy)assert(std::cin>>x>>y);
        std::vector<int> x(r.m),loads(r.d);
        for(int j=0;j<r.m;++j){assert(sol>>x[j]);--x[j];assert(x[j]>=0&&x[j]<r.d);++loads[x[j]];}
        const auto old=x;
        const Graph g(r);const auto sites=sparse17::balanced(xy);
        std::vector<Tree> cache(r.d*sites.count);
        Distances system(g,x);
        for(int d=0;d<r.d;++d)for(int q=0;q<sites.count;++q)assert(system.initialize(cache[d*sites.count+q],sites.source[q],d));
        bundle17::Bucket bucket(r.d,x);
        sparse17::Price guide{r,g,sites,cache,x,loads,bucket,sites.count};
        compound17::Metrics metrics;
        compound17::Work work(g,sites,x,cache,system,bucket,guide,metrics,xy);
        auto components=[&](int d){
            std::vector<int> group(g.n);
            std::iota(group.begin(),group.end(),0);
            auto root=[&](int u){while(group[u]!=u){group[u]=group[group[u]];u=group[u];}return u;};
            int remains=g.n;
            for(int e=0;e<g.m;++e)if(x[e]!=d){
                int u=root(g.e[e].a),v=root(g.e[e].b);
                if(u!=v){group[u]=v;--remains;}
            }
            return remains;
        };
        ++graphs;
        for(int i=0;i<900;++i){
            auto p=work.offer(2);if(!p.mode)continue;
            int bad=0;
            for(int d=0;d<3;++d){
                const int next=p.day[(d+1)%3];
                assert(x[p.edge[d]]==p.day[d]);
                x[p.edge[d]]=next;
                // This is an independent primal proof: when inserted alone,
                // at least one leg must consolidate an actual dual conflict.
                bad+=components(next)>1;
                x[p.edge[d]]=p.day[d];
            }
            assert(bad>0);++eligible;forced+=bad;
            for(int d=0;d<3;++d)x[p.edge[d]]=p.day[(d+1)%3];
            for(int d=0;d<3;++d){
                assert(components(p.day[d])==1);
                assert(std::count(x.begin(),x.end(),p.day[d])==loads[p.day[d]]);
            }
            for(int d=0;d<3;++d)x[p.edge[d]]=p.day[d];
            assert(x==old);
        }
    }
    assert(eligible>50);
    std::cout<<graphs<<" real development graphs, "<<eligible<<" witness-supported capacity-preserving relocations, "
             <<forced<<" individually impossible legs, all composite relocations fully connected\n";
}
