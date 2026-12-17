
#include <bit>
#include <tuple>
#ifndef AHC017_REPAIR
#define AHC017_REPAIR 1
#endif
#ifndef AHC017_REPAIR_MS
#define AHC017_REPAIR_MS 1500
#endif
#ifndef AHC017_REPAIR_TRIALS
#define AHC017_REPAIR_TRIALS 8
#endif
namespace repair17 {
#ifndef AHC017_STUDY
inline constexpr int arm=AHC017_REPAIR;
#else
inline int arm=AHC017_REPAIR;
#endif
// All six ways to split four edges 2/2. Each pair's mate is its complement.
constexpr int masks[6]{3,5,6,9,10,12};
struct Job {
    int day[2]{},edge[4]{};
    I64 weight=0,sample_best=0;
    int sample_pick=0;
};
struct Costs {
    I64 v[6]{};
    bool ok[6]{true,true,true,true,true,true};
    bool done=false;
    int best() const{
        assert(done&&ok[0]);int k=0;
        for(int j=1;j<6;++j)if(ok[j]&&v[j]<v[k])k=j;
        return k;
    }
};
struct Perf {
    int plan=0,offered=0,scout=0,tried=0,done=0,adopted=0,no_improve=0,timed_out=0;
    int sample_winner=0,sample_miss=0,sample_regress=0,double_moved=0,roots=0;
    long long sample_gain=0,actual_gain=0,potential_gain=0,planner_us=0,run_us=0;
};
inline Perf perf;
inline envelope17::Detail detail;
static long long micros(TP start){
    return std::chrono::duration_cast<std::chrono::microseconds>(SearchClock::now()-start).count();
}
// Closed edges are filtered once from the CSR for each of two residual
// days. All-source Dijkstra then avoids both the day branch and binary-heap
// ordered comparisons. Positive integral labels use a radix queue.
struct RootMaker {
    std::array<int,MAXV+1> off{};
    std::vector<ArcFast> adj;
    std::array<std::vector<Entry>,32> q;
    unsigned head=0;
    int size=0;
    void build(const Graph& g,const std::vector<int>& x,int day){
        adj.clear();adj.reserve(2*g.m);
        for(int v=0;v<g.n;v++){
            off[v]=adj.size();
            for(int j=g.off[v];j<g.off[v+1];j++)if(x[g.adj[j].id]!=day)adj.push_back(g.adj[j]);
        }
        off[g.n]=adj.size();
    }
    void put(int d,int v){assert(unsigned(d)>=head);q[std::bit_width(unsigned(d)^head)].push_back({d,v});++size;}
    Entry pop(){
        if(q[0].empty()){
            int i=1;while(q[i].empty())++i;
            unsigned a=std::numeric_limits<unsigned>::max();
            for(auto z:q[i])a=std::min(a,unsigned(z.dist));
            head=a;
            for(auto [k,v]:q[i])q[std::bit_width(unsigned(k)^head)].push_back({k,v});
            q[i].clear();
        }
        const auto z=q[0].back();q[0].pop_back();--size;return z;
    }
    bool initialize(const Graph& g,Tree& t,int root){
        assert(!size);head=0;t.source=root;t.sum=0;
        std::fill_n(t.dist,g.n,INF_D);std::fill_n(t.parent,g.n,-1);
        t.dist[root]=0;put(0,root);
        int seen=0;
        const int* ends=off.data();const auto* arcs=adj.data();
        while(size){
            const auto [w,v]=pop();
            if(t.dist[v]!=w)continue;
            t.sum+=w;++seen;
            for(int j=ends[v];j<ends[v+1];j++){
                const auto a=arcs[j];const int d=w+a.w;
                if(d<t.dist[a.to]){t.dist[a.to]=d;t.parent[a.to]=a.id;put(d,a.to);}
            }
        }
        if(seen!=g.n)return false;
        t.tour(g);return true;
    }
};
static Costs score(Distances& sys,std::vector<int>& x,const Job& job,
    std::span<const int> roots,std::span<const int> weights,TP stop,envelope17::Kernel& ker,int style){
    assert(roots.size()==weights.size());
    const int origin[4]{x[job.edge[0]],x[job.edge[1]],x[job.edge[2]],x[job.edge[3]]};
    envelope17::SingleBank single(4);
    Tree t; Costs c;RootMaker maker;
    for(int f=0;f<4;f++)x[job.edge[f]]=-1;
    bool complete=true;
    for(int side=0;side<2&&complete;side++){
        const int d=job.day[side];
        if(style==3)maker.build(sys.g,x,d);
        for(std::size_t r=0;r<roots.size();++r){
            if((r&7)==0&&SearchClock::now()>=stop){complete=false;break;}
            if(!(style==3?maker.initialize(sys.g,t,roots[r]):sys.initialize(t,roots[r],d))){complete=false;break;}
            if(complete)for(int i=0;i<4;i++){
                const int e=job.edge[i];
                if(style==0||style==1)ker.single(sys,t,x,d,e,single.p[i]);
                else {auto& p=single.p[i];p.active=false;p.ok=true;p.count=0;p.sum=t.sum;}
            }
            for(int j=0;j<6;j++)if(c.ok[j]){
                unsigned mask=masks[side?5-j:j];
                const int a=std::countr_zero(mask);
                const int b=std::countr_zero(mask&(mask-1));
                auto z=ker.evaluate(sys,t,x,d,job.edge[a],job.edge[b],single.p[a],single.p[b],style==1);
                c.ok[j]&=z.connected;
                if(z.connected)c.v[j]+=I64(weights[r])*(z.total-t.sum);
            }
            assert(c.ok[0]); // the original schedule was certified
        }
    }
    for(int i=0;i<4;i++)x[job.edge[i]]=origin[i];
    c.done=complete;
    return c;
}
static void commit(std::vector<int>& x,const Job& a,int mask){
    for(int k=0;k<4;k++)x[a.edge[k]]=a.day[(mask>>k&1)?0:1];
}
static std::vector<Job> plan(const Graph& g,const Roads& r,const Sites& sites,std::vector<int>& x,
                             TP stop,int nscout=4){
    const auto begin=SearchClock::now();
    Distances dist(g,x);
    bundle17::Bucket ix(r.d,x);
    std::vector<Tree> fit(r.d*nscout);
    std::array<int,8> ids{},wt{};
    for(int i=0;i<nscout;i++){int j=(i*sites.count)/nscout;ids[i]=sites.source[j];wt[i]=sites.weight[j];}
    for(int d=0;d<r.d;d++)for(int k=0;k<nscout;k++){
        if(SearchClock::now()>=stop||!dist.initialize(fit[d*nscout+k],ids[k],d))return {};
    }
    std::vector<I64> open(r.m);
    for(int e=0;e<r.m;e++){
        const auto a=r.e[e];
        for(int k=0;k<nscout;k++){
            const auto& t=fit[x[e]*nscout+k];
            const int u=t.dist[a.a]<t.dist[a.b]?a.a:a.b,v=a.a^a.b^u;
            open[e]+=I64(wt[k])*(t.tout[v]-t.tin[v])*std::max(0,t.dist[v]-t.dist[u]-a.w);
        }
    }
    auto guide=[&](int e,int dest)->I64{
        I64 risk=0;
        const auto a=r.e[e];
        for(int k=0;k<nscout;k++){
            const auto& t=fit[dest*nscout+k];
            if(int b=envelope17::child(g,t,e);b>=0){
                // Use the weakest remaining local entry as a ranking
                // hint; its product with the subtree size is NOT a bound.
                int enter=INF_D;
                for(int i=g.off[b];i<g.off[b+1];i++){
                    const auto z=g.adj[i];
                    if(z.id!=e&&x[z.id]!=dest)enter=std::min(enter,t.dist[z.to]+z.w);
                }
                if(enter==INF_D)return -(1LL<<55);
                risk+=I64(wt[k])*(t.tout[b]-t.tin[b])*std::max(0,enter-t.dist[b]);
            }
        }
        return open[e]-risk;
    };
    std::vector<Job> pool;
    for(int d=0;d<r.d&&SearchClock::now()<stop;++d)for(int f=d+1;f<r.d;++f){
        if(ix.lists[d].size()<2||ix.lists[f].size()<2)continue;
        Job j;j.day[0]=d;j.day[1]=f;
        for(int z=0;z<2;z++){
            const int a=j.day[z],b=j.day[1-z];
            std::pair<I64,int> top[2]{{-(1LL<<57),-1},{-(1LL<<57),-1}};
            for(int e:ix.lists[a]){
                const auto t=std::pair{guide(e,b),e};
                if(t>top[0]){top[1]=top[0];top[0]=t;}
                else if(t>top[1])top[1]=t;
            }
            j.edge[2*z]=top[0].second;j.edge[2*z+1]=top[1].second;
            j.weight+=top[0].first+top[1].first;
        }
        pool.push_back(j);
    }
    perf.plan+=pool.size();
    std::sort(pool.begin(),pool.end(),[](const Job& a,const Job& b){
        return std::tuple{-a.weight,a.day[0],a.day[1]}<std::tuple{-b.weight,b.day[0],b.day[1]};
    });
    std::vector<Job> chosen;envelope17::Kernel ker;
    int counts[32]{};
    const size_t limit=std::min<std::size_t>(pool.size(),24);
    for(size_t i=0;i<limit&&SearchClock::now()<stop;++i){
        Job j=pool[i];
        if(counts[j.day[0]]==4||counts[j.day[1]]==4)continue;
        auto out=score(dist,x,j,{ids.data(),std::size_t(nscout)},{wt.data(),std::size_t(nscout)},stop,ker,1);
        if(!out.done)break;
        ++perf.scout;
        j.sample_pick=out.best();
        j.sample_best=out.v[0]-out.v[j.sample_pick];
        chosen.push_back(j);++counts[j.day[0]];++counts[j.day[1]];
    }
    std::stable_sort(chosen.begin(),chosen.end(),[](const Job& a,const Job& b){return a.sample_best>b.sample_best;});
    perf.planner_us+=micros(begin);
    return chosen;
}
static std::vector<int> improve(const Graph& g,const Roads& r,
        const std::vector<std::pair<int,int>>& xy,const std::vector<int>& original,TP stop){
    auto base=original;
    const auto begin=SearchClock::now();
    const auto sites=sparse17::balanced(xy);
    auto jobs=plan(g,r,sites,base,std::min(stop,begin+std::chrono::milliseconds(125)));
    perf.offered+=jobs.size();
    Distances sys(g,base);
    envelope17::Kernel k;
    std::vector<int> order(g.n),weights(g.n,1);
    std::iota(order.begin(),order.end(),0);
    bool used[32]{};
    for(auto& j:jobs){
        if(perf.tried>=AHC017_REPAIR_TRIALS||SearchClock::now()+std::chrono::milliseconds(15)>=stop)break;
        if(used[j.day[0]]||used[j.day[1]])continue;
        used[j.day[0]]=used[j.day[1]]=true;
        ++perf.tried;
        if(arm==3){
            // Pure sample control: same job list, 4-root decision, no
            // all-source calculation. Match work with arm 4 instead.
            const int z=j.sample_pick;
            if(z){++perf.adopted;commit(base,j,masks[z]);}
            continue;
        }
        auto out=score(sys,base,j,order,weights,stop,k,arm==5?0:arm==6?2:1);
        if(!out.done){++perf.timed_out;break;}
        ++perf.done;perf.roots+=g.n*2;
        const int best=out.best(),sample=j.sample_pick;
        perf.sample_winner+=sample==best;
        perf.sample_miss+=best!=sample&&best>0;
        perf.sample_regress+=out.ok[sample]&&out.v[sample]>out.v[0];
        perf.potential_gain+=out.v[0]-out.v[best];
        if(out.ok[sample])perf.sample_gain+=out.v[0]-out.v[sample];
        if(best==0)++perf.no_improve;
        const int z=arm==2?0:arm==4&&out.ok[sample]?sample:arm==4?0:best;
        if(z){
            ++perf.adopted;perf.actual_gain+=out.v[0]-out.v[z];
            perf.double_moved+=z==5;
            commit(base,j,masks[z]);
        }
    }
    detail=k.stats;perf.run_us+=micros(begin);
    return base;
}
static void print() {
    const auto& p=perf;const auto& s=detail;
    std::cerr<<"pair_plan="<<p.plan<<" pair_jobs="<<p.offered<<" pair_scout="<<p.scout
        <<" pair_tried="<<p.tried<<" pair_all="<<p.done<<" pair_accept="<<p.adopted<<" pair_no_gain="<<p.no_improve
        <<" pair_timeout="<<p.timed_out<<" pair_samemove="<<p.sample_winner<<" pair_miss="<<p.sample_miss
        <<" pair_sample_regret="<<p.sample_regress<<" pair_double="<<p.double_moved<<" pair_roots="<<p.roots
        <<" pair_sample_gain="<<p.sample_gain<<" pair_true_gain="<<p.actual_gain<<" pair_opportunity="<<p.potential_gain
        <<" pair_plan_us="<<p.planner_us<<" pair_us="<<p.run_us
        <<" pair_queries="<<s.queries<<" pair_exact="<<s.certified<<" pair_skips="<<s.skip
        <<" pair_nonfinite="<<s.impossible<<" pair_fallback="<<s.fallback<<" pair_tight_vertices="<<s.inspected
        <<" pair_dist_changes="<<s.changed<<" pair_scan_edges="<<s.scanned<<" pair_single="<<s.single_calls
        <<" pair_single_touches="<<s.single_touches<<" pair_full_pops="<<s.pair_touches<<' ';
}
}
