#define AHC017_NO_MAIN
#define AHC017_BYPASS_ARM 3
#include "engine-bypass.cpp"
#include <set>
using namespace bypass17;
int main(){
    std::mt19937 rng(0x01717815);size_t mandatory_trials=0,fee_trials=0;
    for(int trial=0;trial<1800;++trial){
        Roads r;r.n=3+rng()%11;r.d=2+rng()%8;r.k=12;r.adj.resize(r.n);r.seen.resize(r.n);r.bfs.resize(r.n);
        auto add=[&](int a,int b,int w){
            int e=r.e.size();r.e.push_back({a,b,w});r.adj[a].emplace_back(b,e);r.adj[b].emplace_back(a,e);
        };
        for(int i=0;i<r.n;++i)add(i,(i+1)%r.n,1+rng()%9);
        for(int z=rng()%24;z--;){int a=rng()%r.n,b=rng()%r.n;if(a!=b)add(a,b,1+rng()%9);}
        r.m=r.e.size();evidence.clear();std::vector<int> dis,par,visited;
        for(int e=0;e<r.m;++e){
            auto [a,b,w]=r.e[e];
            r.shortest(a,b,e,dis,par,visited);record(r,e,1+rng()%70,dis,par);
            auto truth=evidence[e].must;
            for(int f=0;f<r.m;++f)if(e!=f){
                auto w=detour(r,e,f,dis,par);
                bool raw=!w.len||w.len>evidence[e].route[0].len;
                assert(raw==std::binary_search(truth.begin(),truth.end(),f));++mandatory_trials;
                if(w.len&&evidence[e].route.size()<3){
                    bool duplicate=false;
                    for(const auto& old:evidence[e].route)duplicate|=old.edges==w.edges;
                    if(!duplicate)evidence[e].route.push_back(std::move(w));
                }
            }
        }
        Objective objective(r.d,true);
        std::vector<int> colors(r.m,-1);
        auto brute=[&](){
            I64 out=0;
            for(int e=0;e<r.m;++e)if(colors[e]>=0){
                int best=objective.miss[e];
                for(int k=0;k<int(evidence[e].route.size());++k){
                    auto& w=evidence[e].route[k];
                    if(std::none_of(w.edges.begin(),w.edges.end(),[&](int f){return colors[f]==colors[e];}))
                        best=std::min(best,w.len-evidence[e].route[0].len);
                }
                out+=I64(best)*objective.payWeight[e];
            }
            return out;
        };
        for(int k=0;k<r.m*3;++k){
            int e=rng()%r.m;
            if(colors[e]>=0){objective.remove(e,colors[e]);colors[e]=-1;assert(objective.score(colors)==brute());continue;}
            std::vector<I64> fee(r.d);
            objective.prices(e,colors,fee);
            I64 before=brute();
            for(int d=0;d<r.d;++d){
                colors[e]=d;
                auto after=brute();assert(after-before==fee[d]);
                ++fee_trials;
            }
            int d=rng()%r.d; colors[e]=d;objective.add(e,d);
            assert(objective.score(colors)==brute());
        }
    }
    std::cout<<"mandatory_removals="<<mandatory_trials<<" priced_assignments="<<fee_trials<<"\n";
}
