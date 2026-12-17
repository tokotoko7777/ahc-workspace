#define AHC030_TEST
#include "formal_baseline.cpp"
#include "factor.inc"
#include <ctime>
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc>=2);
    const int baselineBound=atoi(argv[1]);
    const uint64_t workCap=argc>2?atoll(argv[2]):300000;
    const uint64_t cutCap=argc>3?atoll(argv[3]):512;
    Solver s;s.read();
    int D;cin>>D;assert(D>=0&&D<=s.L);
    vector<int> stage{1,2,3,4,6,9,13,18,24,31,40,55,75,105};
    const auto inf=Clock::time_point::max();
    for(int j=1;j<=D;++j){
        int cell,val;cin>>cell>>val;assert(s.observed[cell]<0&&cell>=0&&cell<s.L);
        s.observed[cell]=val;s.propagate(inf);
        if(j!=D&&!binary_search(stage.begin(),stage.end(),j))continue;
        const auto vec=terminal::separate(s);
        int count=0;
        for(const auto& c:vec){
            if(c.var.size()<2)continue;
            const auto begin=clock();
            const auto graph=factor30::make(s,c);
            const auto split=clock();
            const factor30::Limits lim{cutCap,workCap,inf};
            factor30::Answer y;signatures30::Exact z;
            clock_t tFact=0,tOld=0;
            auto factor=[&](){const auto k=clock();y=factor30::solve(graph,lim,true,true);tFact+=clock()-k;};
            auto meet=[&](){const auto k=clock();z=signatures30::meet(s,c,inf,baselineBound);tOld+=clock()-k;};
            if((j+count)%2){factor();meet();}else{meet();factor();}
            const auto w=y.w;
            int survivors=0,elims=0,atom_count=0;
            if(y.complete){
                assert(y.sum.count>0);
                for(int i=0;i<int(graph.v.size());++i)for(int j=0;j<int(graph.v[i].atoms.size());++j){
                    const int n=graph.v[i].atoms[j].site.size();
                    if(y.mass[i][j]>0.)survivors+=n;else elims+=n;
                }
            }
            if(z.complete&&y.complete){
                assert(abs(y.sum.count-z.count)<=max(1.,z.count)*1e-10);
                assert(y.sum.possible==z.possible&&y.sum.certain==z.certain);
                vector<double> sites(s.L,-1.);
                for(int i=0;i<int(z.vars.size());++i){
                    sites.assign(s.shapes[z.vars[i]].pos.size(),-1.);
                    for(int a=0;a<int(z.atoms[i].size());++a)
                        for(int x:z.atoms[i][a].sites)sites[x]=z.mass[i][a]/z.atoms[i][a].sites.size();
                    for(int a=0;a<int(graph.v[i].atoms.size());++a){
                        const auto& v=graph.v[i].atoms[a];
                        const double c=y.mass[i][a]/v.site.size();
                        for(int x:v.site){
                            assert((c>0)==(sites[x]>0)&&sites[x]>=0.);
                            assert(abs(c-sites[x])<=max(1.,c)*1e-10);
                        }
                    }
                }
            }
            int full_domains=0;
            for(const auto& f:graph.v){atom_count+=f.atoms.size();full_domains+=s.shapes[f.field].active_count;}
            cout<<j<<'\t'<<count++<<'\t'<<c.var.size()<<'\t'<<c.cons.size()<<'\t'<<graph.e.size()<<'\t'<<full_domains
                <<'\t'<<atom_count<<'\t'<<w.init.cycles<<'\t'<<popcount(w.init.vars)<<'\t'<<w.init.factors
                <<'\t'<<w.peeledFields<<'\t'<<w.peeledFactors<<'\t'<<w.cutFields<<'\t'<<w.cutProduct
                <<'\t'<<w.remaining.cycles<<'\t'<<int(y.complete)<<'\t'<<int(z.complete)<<'\t'<<w.reason<<'\t'<<w.work
                <<'\t'<<z.nodes<<'\t'<<w.tree_evaluations<<'\t'<<w.branches<<'\t'<<w.cache_hits<<'\t'<<w.inconsistent
                <<'\t'<<survivors<<'\t'<<elims<<'\t'<<(y.complete&&(y.sum.possible==y.sum.certain))<<'\t'
                <<(z.complete&&(z.possible==z.certain))<<'\t'<<(split-begin)<<'\t'<<tFact<<'\t'<<tOld<<'\n';
        }
    }
    assert(cin);
}
