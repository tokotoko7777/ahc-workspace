#pragma GCC optimize("O3")
#include "phase_boundary_quotient.hpp"
#include <random>
#include <iostream>
using Q=ahc::PhaseBoundaryQuotient;
int main(){
    {
        // Parallel contacts into the exterior component do not require
        // both ports to open. Marking the exterior contact hard closed
        // must invalidate reuse and can sever the opposite component.
        Q::Graph g={{1,2,3,3},{0,2,3},{0,1,4},{0,0,1,4},{2,3,5},{4}};
        std::vector<unsigned char> base(6,1),mode{1,0};std::vector<int> p{2,3};
        Q q(g,0,p,base);assert(q.flood(mode).reachable(5));
        mode={0,0};auto w=q.flood(mode);
        assert(w.endpoint(2)&&w.endpoint(3)&&!w.reachable(4)&&!w.endpoint(5));
        auto updated=base;updated[4]=0;
        assert(!q.matches_state(updated));mode={1,1};
        assert(!Q(g,0,p,updated).flood(mode).reachable(5));
    }
    {
        // Do not reuse a contracted exterior when a cut vertex closes.
        Q::Graph g={{1},{0,2},{1},{}};std::vector<unsigned char> base(4,1);
        std::vector<int> p;std::vector<unsigned char> mode;
        Q q(g,0,p,base);assert(q.matches_state(base));
        assert(q.flood(mode).reachable(2)&&!q.flood(mode).reachable(3));
        base[1]=0;
        assert(!q.matches_state(base));
        assert(!Q(g,0,p,base).flood(mode).reachable(2));
        p.push_back(1);base[1]=1;mode.push_back(0);
        Q kept(g,0,p,base);auto w=kept.flood(mode);
        assert(w.endpoint(1)&&!w.reachable(1)&&!w.reachable(2)&&!w.endpoint(2));
    }
    std::mt19937 rng(23023017);
    long long comparisons=0,phases=0;
    for(int j=0;j<3400;++j){
        int n=2+rng()%45,r=rng()%n;
        Q::Graph g(n);
        auto edge=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int i=1;i<n;++i)if(rng()%5)edge(i-1,i);
        for(int i=0;i<n*2;++i){int a=rng()%n,b=rng()%n;if(a!=b)edge(a,b);}
        std::vector<int> ports,id(n,-1);
        for(int v=0;v<n;++v)if(rng()%3==0){id[v]=ports.size();ports.push_back(v);}
        std::vector<unsigned char> base(n,1),mode(ports.size());
        for(int d=0;d<5;++d){
            for(int i=0;i<n;++i)if(rng()%5==0)base[i]^=1;
            Q view(g,r,ports,base);assert(view.matches_state(base));++phases;
            for(int m=0;m<7;++m){
                for(auto& b:mode)b=rng()%2;
                auto yes=view.flood(mode);
                std::vector<int> work;std::vector<char> seen(n);
                auto usable=[&](int u){return base[u]&&(id[u]<0||mode[id[u]]);};
                if(usable(r)){seen[r]=1;work.push_back(r);}
                for(size_t i=0;i<work.size();++i)for(int u:g[work[i]])if(!seen[u]&&usable(u)){
                    seen[u]=1;work.push_back(u);
                }
                for(int u=0;u<n;++u){
                    bool leaf=seen[u]||(base[u]&&std::any_of(g[u].begin(),g[u].end(),[&](int v){return seen[v];}));
                    assert(yes.reachable(u)==bool(seen[u]));
                    assert(yes.endpoint(u)==leaf);
                    comparisons+=2;
                }
            }
        }
    }
    std::cout<<"phases="<<phases<<" boolean_comparisons="<<comparisons<<" counterexamples=4\n";
}
