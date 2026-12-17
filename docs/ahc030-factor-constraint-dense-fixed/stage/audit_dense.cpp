#define AHC030_TEST
#include "formal_baseline.cpp"
#include "factor.inc"
#include "constraint_poly.inc"
#include "dense.inc"
#include <ctime>
static uint64_t fingerprint(const factor30::Graph& g){
    uint64_t h=1469598103934665603ULL;
    auto f=[&](uint64_t x){h=(h^x)*1099511628211ULL;};
    for(const auto& q:g.c){f(q.cell+1);f(q.target);for(int i:q.adj)f(g.e[i].v+1);f(0);}
    f(UINT64_MAX);
    for(const auto& v:g.v){
        f(v.field+1);
        for(const auto& a:v.atoms){
            for(int e:v.adj)f(a.key[g.e[e].c]);
            for(int i:a.site)f(i+1);
            f(0);
        }
        f(UINT64_MAX-1);
    }
    return h;
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc>=2);
    const int mb=atoi(argv[1]);
    const uint64_t workCap=argc>2?atoll(argv[2]):650000;
    const uint64_t dim=argc>3?atoll(argv[3]):4096;
    Solver s;s.read();int D;cin>>D;assert(D>=0&&D<=s.L);
    const vector<int> use{1,2,3,4,6,9,13,18,24,31,40,55,75,105};
    const auto inf=Clock::time_point::max();
    for(int j=1;j<=D;++j){
        int q,val;cin>>q>>val;assert(q>=0&&q<s.L&&s.observed[q]<0);
        s.observed[q]=val;s.propagate(inf);
        if(j!=D&&!binary_search(use.begin(),use.end(),j))continue;
        const auto vec=terminal::separate(s);int count=0;
        for(const auto& c:vec)if(c.var.size()>=2){
            const auto begin=clock();auto g=factor30::make(s,c);const auto split=clock();
            dense30::Answer d;signatures30::Exact z;constraint30::Answer y;
            clock_t dx=0,px=0,mx=0;
            auto dense=[&](){auto k=clock();d=dense30::solve(g,{dim,workCap,inf});dx=clock()-k;};
            auto poly=[&](){auto k=clock();y=constraint30::solve(g,{512,300000,inf});px=clock()-k;};
            auto mitm=[&](){auto k=clock();z=signatures30::meet(s,c,inf,mb);mx=clock()-k;};
            if((j+count)%2){mitm();dense();poly();}else{dense();poly();mitm();}
            int removed=0,betterCell=-1,oldCell=-1,verified=0;
            if(d.complete){
                assert(d.count>0);
                // Same cells, confidence objective, and unknown outside the component.
                // This is only action replacement effort, not the resulting score.
                const auto pure=s.next_dig();oldCell=pure;
                signatures30::Weight qv(s.m);
                for(int i=0;i<int(g.v.size());++i){
                    const auto& sh=g.v[i];auto& w=qv[sh.field];w.assign(s.shapes[sh.field].pos.size(),0.);
                    for(int j=0;j<int(sh.atoms.size());++j) {
                        const auto x=d.mass[i][j]/(d.count*sh.atoms[j].site.size());
                        if(!x)removed+=sh.atoms[j].site.size();
                        for(int k:sh.atoms[j].site)w[k]=x;
                    }
                }
                betterCell=signatures30::next(s,qv,d.certain,d.possible);
                if(y.complete){
                    assert(abs(y.sum.count-d.count)<=max(1.,d.count)*1e-10&&y.sum.possible==d.possible&&(y.sum.certain&d.certain)==d.certain);
                    for(int i=0;i<int(g.v.size());++i)for(int a=0;a<int(g.v[i].atoms.size());++a)
                        assert(abs(y.mass[i][a]-d.mass[i][a])<=max(1.,d.mass[i][a])*1e-10&&((d.mass[i][a]>0)==(y.mass[i][a]>0)));
                    verified=1;
                } else {
                    const auto independent=dense30::solve<true>(g,{dim,workCap*2,inf});
                    assert(independent.complete&&independent.count==d.count&&independent.possible==d.possible&&
                           (independent.certain&d.certain)==d.certain);
                    verified=2;
                }
                if(z.complete){
                    assert(abs(z.count-d.count)<=max(1.,d.count)*1e-10&&z.possible==d.possible&&(z.certain&d.certain)==d.certain);
                    verified|=4;
                }
            }
            cout<<j<<'\t'<<count++<<'\t'<<c.var.size()<<'\t'<<c.cons.size()<<'\t'
                <<fingerprint(g)<<'\t'<<d.work.volume<<'\t'<<d.work.max_live<<'\t'<<d.work.reason<<'\t'
                <<int(d.complete)<<'\t'<<int(y.complete)<<'\t'<<int(z.complete)<<'\t'<<d.work.work<<'\t'
                <<d.work.proposals<<'\t'<<d.work.edges<<'\t'<<y.w.work<<'\t'<<z.nodes<<'\t'<<removed<<'\t'
                <<oldCell<<'\t'<<betterCell<<'\t'<<verified<<'\t'<<(split-begin)<<'\t'<<dx<<'\t'<<px<<'\t'<<mx<<'\n';
        }
    }
}
