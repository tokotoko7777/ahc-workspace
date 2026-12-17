#define AHC030_TEST
#include "formal_baseline.cpp"
#include "factor.inc"
#include "constraint_poly.inc"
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
        int cell,val;cin>>cell>>val;assert(cell>=0&&cell<s.L&&s.observed[cell]<0);
        s.observed[cell]=val;s.propagate(inf);
        if(j!=D&&!binary_search(stage.begin(),stage.end(),j))continue;
        int count=0;
        for(const auto& c:terminal::separate(s)){
            if(c.var.size()<2)continue;
            const auto begin=clock();
            const auto g=factor30::make(s,c);
            const auto split=clock();
            const factor30::Limits lim{cutCap,workCap,inf};
            constraint30::Answer y;
            signatures30::Exact z;
            clock_t tPoly=0,tOld=0;
            auto poly=[&](){const auto k=clock();y=constraint30::solve(g,lim);tPoly+=clock()-k;};
            auto meet=[&](){const auto k=clock();z=signatures30::meet(s,c,inf,baselineBound);tOld+=clock()-k;};
            if((j+count)%2){poly();meet();}else{meet();poly();}
            const auto w=y.w;
            int survivors=0,elims=0,atom_count=0,full_domains=0;
            const bool rescue=y.complete&&!z.complete;
            if(y.complete){
                assert(y.sum.count>0);
                for(int i=0;i<int(g.v.size());++i)for(int j=0;j<int(g.v[i].atoms.size());++j){
                    const int n=g.v[i].atoms[j].site.size();
                    if(y.mass[i][j]>0.)survivors+=n;else elims+=n;
                }
            }
            if(z.complete&&y.complete){
                assert(abs(y.sum.count-z.count)<=max(1.,z.count)*1e-10);
                assert(y.sum.possible==z.possible&&y.sum.certain==z.certain);
                vector<double> sites;
                for(int i=0;i<int(z.vars.size());++i){
                    sites.assign(s.shapes[z.vars[i]].pos.size(),-1.);
                    for(int a=0;a<int(z.atoms[i].size());++a)
                        for(int x:z.atoms[i][a].sites)sites[x]=z.mass[i][a]/z.atoms[i][a].sites.size();
                    for(int a=0;a<int(g.v[i].atoms.size());++a){
                        const auto& v=g.v[i].atoms[a];
                        const double c=y.mass[i][a]/v.site.size();
                        for(int x:v.site){
                            assert((c>0)==(sites[x]>0)&&sites[x]>=0.);
                            assert(abs(c-sites[x])<=max(1.,c)*1e-10);
                        }
                    }
                }
            }
            for(const auto& f:g.v){atom_count+=f.atoms.size();full_domains+=s.shapes[f.field].active_count;}
            // Probe the official production larger fixed node cap separately when rescued.
            // If both budgets miss, independent exact counts are checked on a separate tape.
            int strong=-1;
            if(rescue){
                const auto ref=signatures30::meet(s,c,inf,200000);
                strong=int(ref.complete);
                if(ref.complete)assert(ref.possible==y.sum.possible&&ref.certain==y.sum.certain&&
                    abs(ref.count-y.sum.count)<=max(1.,y.sum.count)*1e-10);
            }
            int sumdim=0;
            for(const auto& f:g.c){
                const int a=min(f.target,int(f.adj.size())-f.target);sumdim+=a;
            }
            cout<<j<<'\t'<<count++<<'\t'<<c.var.size()<<'\t'<<c.cons.size()<<'\t'<<g.e.size()<<'\t'<<full_domains
                <<'\t'<<atom_count<<'\t'<<y.plan.rank0<<'\t'<<y.plan.removed<<'\t'<<y.plan.dim<<'\t'<<y.plan.rank
                <<'\t'<<sumdim<<'\t'<<int(y.complete)<<'\t'<<int(z.complete)<<'\t'<<strong<<'\t'<<w.reason<<'\t'<<w.work
                <<'\t'<<z.nodes<<'\t'<<w.nodes<<'\t'<<w.convs<<'\t'<<w.convs_pairs<<'\t'<<w.nonzero
                <<'\t'<<survivors<<'\t'<<elims<<'\t'<<(y.complete&&(y.sum.possible==y.sum.certain))<<'\t'
                <<(z.complete&&(z.possible==z.certain))<<'\t'<<(split-begin)<<'\t'<<tPoly<<'\t'<<tOld<<'\n';
        }
    }
    assert(cin);
}
