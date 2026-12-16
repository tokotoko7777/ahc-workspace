#pragma GCC optimize("O3")
#define AHC023_GATE_TEST_ONLY
#ifdef A23_TEST_ROTATE
#include "generated-rotate.cpp"
#else
#include "generated-route.cpp"
#endif
int main() {
    using namespace gate_lns;
    Rng rng;
    int checks=0,kept=0,cut=0,ties=0,rotated=0,rotatedLegal=0;
    for(int tt=0;tt<180;++tt){
        const int H=6,W=6,T=32,N=H*W;
        vector<vector<int>> g(N),children(N);
        auto edge=[&](int v,int w){g[v].push_back(w);g[w].push_back(v);};
        for(int i=0;i<H;++i)for(int j=0;j<W;++j){
            int v=i*W+j;
            if(i+1<H&&(j==0||rng.index(5)))edge(v,v+W);
            if(j+1<W&&(i==0||rng.index(5)))edge(v,v+1);
        }
        vector<int> order{0}, P(N,-1);P[0]=-2;
        for(int k=0;k<int(order.size());++k)for(int u:g[order[k]])if(P[u]==-1)
            children[order[k]].push_back(u),P[u]=order[k],order.push_back(u);
        if(int(order.size())!=N)continue;
        P[0]=-1;
        vector<Crop> crops;
        for(int k=0;k<390;++k){
            int s=1+rng.index(T-1),e=s+1+rng.index(min(6,T-s));crops.push_back({s,e});
        }
        Planner plan(0,T,crops,P,children,order,{});
        plan.setActualGraph(g);
        for(auto it=order.rbegin();it!=order.rend();++it)if(*it)plan.reopt(*it);
        for(int k=0;k<240;++k){
            const auto prior=plan.tasks();
            const int best=plan.total(),v=1+rng.index(N-1);
            int r;
            if(k%5==0)r=plan.proposeGate(v,rng);
            else if(k%7==0)r=plan.proposeSlab(v,rng);
#ifdef A23_TEST_ROTATE
            else if(k%2==0)r=plan.rotateRoute(v,rng);
#endif
            else r=plan.routeMove(v,rng);
            assert(plan.total()>=best);
            const auto next=plan.tasks();
            if(!r){
                assert(next.size()==prior.size());
                for(size_t j=0;j<next.size();++j)
                    assert(tie(next[j].crop,next[j].cell,next[j].start)==tie(prior[j].crop,prior[j].cell,prior[j].start));
            }
            assert(exact_valid(0,T,crops,g,next));
            ++checks;
        }
        kept+=plan.routeKept;cut+=plan.routeCleared;ties+=plan.routeSame;
#ifdef A23_TEST_ROTATE
        rotated+=plan.rotateKept;rotatedLegal+=plan.rotateLegal;
#endif
    }
    cerr<<"reparent, gate, slab and optional rotation full graph "<<checks<<" safe checks; positive "<<kept
        <<", cleared "<<cut<<", neutral "<<ties<<", rotations "<<rotated<<"/"<<rotatedLegal<<"\n";
}
