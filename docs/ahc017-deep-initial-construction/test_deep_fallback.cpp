#define AHC017_NO_MAIN 1
#define AHC017_WARM_SCAFFOLD 1
#define AHC017_SCAFFOLD_PREFIX 1
#define AHC017_SCAFFOLD_SPANNER 1
#define AHC017_FRONTIER_LIVE 0
#define AHC017_RECEIVER_EXACT 0
#include "engine-deep-warm.cpp"

bool legal(const Roads& r,const std::vector<int>& x) {
    std::vector<int> load(r.d);
    if(int(x.size())!=r.m)return false;
    for(int d:x){if(d<0||d>=r.d)return false;++load[d];}
    for(int d=0;d<r.d;++d){
        if(load[d]>r.k)return false;
        std::vector<int> seen(r.n),todo{0};seen[0]=1;
        for(int z=0;z<int(todo.size());++z){
            for(auto [v,e]:r.adj[todo[z]])if(!seen[v]&&x[e]!=d){seen[v]=1;todo.push_back(v);}
        }
        if(int(todo.size())!=r.n)return false;
    }
    return true;
}
void prepare(Roads& r) {
    r.m=r.e.size();r.adj.assign(r.n,{});r.seen.assign(r.n,0);r.bfs.resize(r.n);
    for(int e=0;e<r.m;++e){
        const auto t=r.e[e];r.adj[t.a].emplace_back(t.b,e);r.adj[t.b].emplace_back(t.a,e);
    }
}
int main(){
    std::mt19937 rng(171520067);
    int scarce=0,timeout=0,complete=0,prefix_law=0,rerouted=0;
    for(int rep=0;rep<300;++rep){
        Roads r;r.n=8+rng()%7;r.d=6;
        const bool spread=(rep%3)!=0;
        for(int v=1;v<r.n;++v){
            const int a=spread?1+rng()%101:1,b=spread?1+rng()%101:100'000;
            r.e.push_back({v-1,v,a});r.e.push_back({v-1,v,b});
        }
        if(spread)for(int j=0;j<r.n;++j){
            const int a=rng()%r.n,b=(a+1+rng()%(r.n-1))%r.n;
            r.e.push_back({a,b,1+int(rng()%101)});
        }
        prepare(r);r.k=(r.m+r.d-1)/r.d+2;
        Graph g(r);Sites sites{};
        for(int i=0;i<r.n;++i){sites.add(i);sites.weight[i]=1;}
        SparseGroupConflicts conflicts(r.m);
        auto [baseline,ok]=archived_warm(r,conflicts);
        assert(ok&&legal(r,baseline));
        const auto impossible_time=scaffold17::build(r,g,sites,TP{});
        assert(impossible_time.empty());++timeout;assert(legal(r,baseline));
        const auto candidate=scaffold17::build(r,g,sites,SearchClock::now()+std::chrono::seconds(2));
        assert(legal(r,baseline));   // A failed proposal leaves incumbent intact.
        if(!spread){
            assert(candidate.empty());++scarce;continue;
        }
        if(candidate.empty())continue;
        assert(legal(r,candidate));++complete;
        const auto prefix=scaffold17::reserve_prefix(r,g,sites,candidate);
        if(prefix.empty())continue;
        std::vector<int> open(r.m,-1);
        Distances plain(g,open),seeded(g,prefix);
        for(int i=0;i<sites.count;++i){
            auto last=plain.full_sum(sites.source[i],0);
            for(int d=0;d<r.d;++d){
                auto dist=seeded.full_sum(sites.source[i],d);
                assert(last==dist);++prefix_law;
            }
        }
        auto rebuilt=monotone17::build(r,g,sites,SearchClock::now()+std::chrono::seconds(2),0,prefix);
        if(!rebuilt.empty()){assert(legal(r,rebuilt));++rerouted;}
    }
    assert(scarce>0&&complete>0&&prefix_law>0&&rerouted>0);
    std::cout<<scarce<<" protection-blocked legally retained incumbents, "<<timeout<<" forced timeout fallbacks; "
             <<complete<<" complete scaffold schedules, "<<prefix_law<<" exact neutral-root day sums, "
             <<rerouted<<" renewed legally completed schedules\n";
}
