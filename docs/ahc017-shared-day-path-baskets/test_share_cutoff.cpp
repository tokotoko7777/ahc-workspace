#pragma GCC optimize("O3")
#define AHC017_NO_MAIN 1
#define AHC017_SHARE_PREFIX 1
#define AHC017_SHARE_ENDPOINTS 2
#include "engine-share-cutoff.cpp"
I64 get_floyd(const Roads& r,const std::vector<int>& x,int day,const Sites& s){
    constexpr int oo=100'000'000;
    int d[15][15]{};
    for(int i=0;i<r.n;++i)for(int j=0;j<r.n;++j)d[i][j]=i==j?0:oo;
    for(int e=0;e<r.m;++e)if(x[e]!=day){
        const auto z=r.e[e];d[z.a][z.b]=d[z.b][z.a]=std::min(d[z.a][z.b],z.w);
    }
    for(int k=0;k<r.n;++k)for(int i=0;i<r.n;++i)for(int j=0;j<r.n;++j)
        d[i][j]=std::min(d[i][j],d[i][k]+d[k][j]);
    I64 weight=0;
    for(int i=0;i<s.count;++i)for(int v=0;v<r.n;++v){
        int a=d[s.source[i]][v];if(a>=oo)return share17::INF;
        weight+=I64(a)*s.weight[i];
    }
    return weight;
}
int main(){
    std::mt19937 rng(1797671);
    int tiny=0,masks=0,disconnect=0,joint_best=0,single_fails=0,
        same_day_improved=0,resolved=0,abort_checked=0,barriers=0,cutoffs=0;
    for(int iter=0;iter<1800;++iter){
        Roads r;r.n=5+rng()%8;r.d=4;
        r.adj.resize(r.n);
        std::vector<int> x;
        auto add=[&](int u,int v,int day){
            const int e=r.e.size();
            r.e.push_back({u,v,1+int(rng()%53)});x.push_back(day);
            r.adj[u].emplace_back(v,e);r.adj[v].emplace_back(u,e);
        };
        // The two fixed spare paths stop a construction degenerating into
        // no legal candidate, while the final coin inserts real cuts.
        const bool risky=iter%4==0;
        for(int i=0;i+1<r.n;++i)add(i,i+1,risky?int((i+iter)%r.d):r.d-1);
        for(int i=0;i+1<r.n-(rng()%3==0?1:0);++i)if(!risky||rng()%3)add(i,i+1,2);
        for(int i=0;i<(risky?r.n+2:r.n*2+4);++i){
            int u=rng()%r.n,v=rng()%(r.n-1);v+=v>=u;
            if(rng()%6==0&&u==r.n-1)u=r.n-2;
            if(u==v)continue;
            add(u,v,rng()%3);
        }
        r.m=r.e.size();
        std::vector<int> load(r.d);
        for(int d:x)++load[d];
        r.k=*std::max_element(load.begin(),load.end())+rng()%3;
        const auto orig=x;
        Graph g(r);Distances sys(g,x);Sites sites{};
        sites.count=3+rng()%std::min(4,r.n-2);
        for(int i=0;i<sites.count;++i){sites.source[i]=rng()%r.n;sites.weight[i]=1+rng()%9;}
        share17::Window w;
        w.n=3+rng()%2;w.q=2+rng()%2;
        for(int i=0;i<w.q;++i)w.date[i]=i;
        std::vector<int> idx;for(int e=risky?0:r.n-1;e<r.m;++e)if(x[e]<w.q)idx.push_back(e);
        if(int(idx.size())<w.n)continue;
        std::shuffle(idx.begin(),idx.end(),rng);
        for(int k=0;k<w.n;++k){const int e=idx[k];w.edge[k]=e;w.old[x[e]]|=1<<k;}
        for(int j=0;j<w.q;++j){
            w.allowed[j]=w.full();
            if((iter%4)==0){
                w.allowed[j]=w.old[j];
                for(int a=0;a<w.n;++a)if(rng()%3)w.allowed[j]|=1<<a;
            }
            w.room[j]=r.k-load[j]+__builtin_popcount(unsigned(w.old[j]));
        }
        std::vector<Tree> trees(w.q*sites.count);
        bool legal=true;
        for(int d=0;d<w.q;++d)for(int i=0;i<sites.count;++i)
            legal&=sys.initialize(trees[d*sites.count+i],sites.source[i],d);
        if(!legal)continue;
        ++tiny;
        std::array<std::array<I64,16>,4> ground{};
        {
            share17::WindowTransaction tx(w,x);UpdateStats stats;
            share17::LocalCost eval{sys,sites,w,trees,tx,stats,TP{},false,false};
            auto t=eval.init();
            for(int j=0;j<w.q;++j){
                I64 before=get_floyd(r,orig,j,sites);
                for(unsigned k=0;k<=w.full();++k){
                    auto& a=ground[j][k];a=share17::INF;
                    if(!w.valid(j,k))continue;
                    tx.mask(j,k);
                    const I64 q=get_floyd(r,x,j,sites);
                    if(q<share17::INF)a=q-before;
                    const auto v=eval.value(j,k,nullptr,&t);
                    assert(v&&*v==a);assert(a>=t[j][k].base);
                    ++masks;disconnect+=a==share17::INF;
                }
                for(unsigned k=0;k<=w.full();++k)for(unsigned sub=k;;sub=(sub-1)&k){
                    assert(ground[j][k]>=ground[j][sub]);
                    if(!sub)break;
                }
            }
            for(int j=0;j<w.q;++j)for(unsigned k=0;k<=w.full();++k)
                assert(t[j][k].base<=ground[j][k]);
            I64 best_two=0;
            for(int allowed=1;allowed<=w.n;++allowed){
                auto orig_table=eval.init();
                I64 optimal=0;bool selected_shared=false;
                std::array<unsigned,4> group{};
                auto visit=[&](auto&& self,int i,int changes)->void{
                    if(i==w.n){
                        I64 score=0;
                        for(int j=0;j<w.q;++j){
                            if(ground[j][group[j]]>=share17::INF)return;
                            score+=ground[j][group[j]];
                        }
                        if(score<optimal){
                            optimal=score;selected_shared=false;
                            for(int d=0;d<w.q;++d)
                                selected_shared|=__builtin_popcount(group[d])>=2&&(group[d]&~unsigned(w.old[d]));
                        }
                        return;
                    }
                    for(int j=0;j<w.q;++j){
                        const int cost=((w.old[j]>>i)&1)?0:1;
                        if(changes+cost>allowed)continue;
                        group[j]|=1u<<i;
                        self(self,i+1,changes+cost);
                        group[j]^=1u<<i;
                    }
                };
                visit(visit,0,0);
                const auto full=share17::cutoff_refine(w,orig_table,allowed,128,[&](int day,unsigned mask,I64 cut)->std::optional<share17::RowEvaluation>{
                    bool exact=false;
                    const auto r=eval.value(day,mask,nullptr,&orig_table,cut,&exact);
                    if(!r)return std::nullopt;
                    assert(*r<=ground[day][mask]);
                    if(exact)assert(*r==ground[day][mask]);
                    else{++cutoffs;assert(*r>=cut);}
                    return share17::RowEvaluation{*r,exact};
                });
                assert(full.value==optimal);
                if(allowed==1&&optimal==0)++single_fails;
                if(allowed==2)best_two=optimal;
                if(allowed==w.n&&optimal<0){++joint_best;same_day_improved+=selected_shared;barriers+=best_two==0;}
                auto eager=eval.init();
                const auto ref=share17::refine(w,eager,allowed,0,false,[&](int day,unsigned mask){
                    return std::optional<I64>(ground[day][mask]);
                });
                assert(ref.value==optimal);
                auto limited=eval.init();
                const auto pr=share17::refine(w,limited,allowed,3,true,[&](int day,unsigned mask){
                    return std::optional<I64>(ground[day][mask]);
                });
                assert(optimal<=pr.value&&pr.value<=0);
                if(pr.value!=0){
                    I64 validate=0;
                    for(int j=0;j<w.q;++j)validate+=ground[j][pr.group[j]];
                    assert(validate==pr.value);
                }
                ++resolved;
            }
            // Force an asynchronous exits after a virtual day layout change
            // without committing or returning any candidate.
            auto temp=eval.init();
            bool called=false;
            const auto aborted=share17::refine(w,temp,w.n,128,true,[&](int j,unsigned mask)->std::optional<I64>{
                called=true;tx.mask(j,mask);return std::nullopt;
            });
            if(called){assert(aborted.value==share17::INF);++abort_checked;}
        }
        assert(x==orig);
    }
    std::cout<<"graphs="<<tiny<<" masks="<<masks<<" disconnected="<<disconnect<<" exact_plans="<<resolved
             <<" global_improvements="<<joint_best<<" optimal_shared="<<same_day_improved
             <<" one_edge_zero="<<single_fails<<" two_edge_barriers="<<barriers<<" cutoff_proofs="<<cutoffs<<" rollback="<<abort_checked<<"\n";
}
