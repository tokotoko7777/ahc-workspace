#pragma GCC optimize("O3")
#define main ahc056_submission_main
#include "final_solver.cpp"
#undef main
int main(int argc,char** argv) {
    assert(argc>1);
    cout<<"input,fcalls,old_ms,flat_ms\n";
    for(int i=1;i<argc;++i){
        ifstream f(argv[i]);assert(f);
        auto* save=cin.rdbuf(f.rdbuf());
        Problem p;p.read();cin.rdbuf(save);
        FlatCompile flat(p.positions.size());
        vector<vector<int>> dist;
        for(int i=1;i<p.k;++i)dist.push_back(graph_bfs(p.adj,p.stops[i]).distance);
        double ref=0,fast=0;int tests=0;
        for(int route=-1;route<3;++route) {
            if(route>=0)p.reroute(dist,route,true);
            for(int q=1;q<=38;q+=2)for(int m=0;m<4;++m) {
                auto t0=Clock::now();auto a=p.compile(q,m);
                auto t1=Clock::now();auto b=flat.compile(p,q,m);
                auto t2=Clock::now();
                using ms=chrono::duration<double,milli>;
                ref+=ms(t1-t0).count();fast+=ms(t2-t1).count();++tests;
                assert(a.C==b.C&&a.Q==b.Q&&a.initial==b.initial&&a.rules.size()==b.rules.size());
                auto x=[](Rule r){return tuple(r.c,r.q,r.a,r.s,r.d);};
                for(int i=0;i<int(a.rules.size());++i)assert(x(a.rules[i])==x(b.rules[i]));
            }
        }
        cout<<i<<','<<tests<<','<<ref<<','<<fast<<'\n';
    }
}
