#pragma GCC optimize("O3")
#define AHC023_GATE_TEST_ONLY
#include "generated-gate.cpp"
int main(){
    using namespace gate_lns;
    Rng rng;
    int total=0,accepted=0,alternatives=0;
    for(int test=0;test<220;++test){
        const int H=5,W=5,N=H*W,T=35;
        vector<vector<int>> g(N),children(N);
        auto add=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int i=0;i<H;++i)for(int j=0;j<W;++j){
            int v=i*W+j;
            if(j+1<W&&(i==0||rng.index(4)))add(v,v+1);
            if(i+1<H&&(j==0||rng.index(4)))add(v,v+W);
        }
        vector<int> par(N,-2),q{0};par[0]=-1;
        for(int i=0;i<int(q.size());++i)for(int a:g[q[i]])if(par[a]==-2)
            par[a]=q[i],children[q[i]].push_back(a),q.push_back(a);
        if(q.size()!=N)continue;
        vector<Crop> c;
        for(int i=0;i<300;++i){
            const int s=1+rng.index(T-1);c.push_back({s,s+1+int(rng.index(min(T-s,10)))});
        }
        Planner p(0,T,c,par,children,q,{});
        p.initGateKinds();
        for(auto it=q.rbegin();it!=q.rend();++it)if(*it)p.reopt(*it);
        for(int t=0;t<155;++t){
            const int v=1+rng.index(N-1),old=p.total();
            const auto before=p.tasks();
            const bool ok= t%9==0?p.proposeSlab(v,rng):
                           t%7==0&&!children[v].empty()?p.proposeGate(v,rng):
                                  p.windowGate(v,rng,Clock::time_point::max());
            const auto after=p.tasks();assert(exact_valid(0,T,c,g,after));
            assert(p.total()>=old);
            if(!ok){
                assert(after.size()==before.size());
                for(int i=0;i<int(before.size());++i)assert(tie(before[i].crop,before[i].cell,before[i].start)==
                                                            tie(after[i].crop,after[i].cell,after[i].start));
            }
            ++total;
        }
        accepted+=p.windowWin;alternatives+=p.windowAnchors;
    }
    cerr<<"gate-first/legacy exact replay and rollback "<<total<<", starts "<<alternatives<<", positive "<<accepted<<"\n";
}
