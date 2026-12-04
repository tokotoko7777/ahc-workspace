#define AHC_DIVERSE_RUNS
#define main archived_solver_main
#include "diverse-runs.cpp"
#undef main
int main() {
    Maze m; if(!m.read()) return 2;
    std::vector<int> a,b,c;
    run_route(m,.95,1.25,0,&a);
    auto y=run_route(m,1.30,2.85,1,&b);
    auto z=run_route(m,1.30,2.85,1,&c,&a);
    if(a.empty()||b.empty()||c.empty()) return 3;
    if(y.size()!=Maze::turns || z.size()!=Maze::turns) return 4;
    bool duplicate=a.size()>2 && a==b;
    std::cout<<duplicate<<' '<<(duplicate && b!=c)<<' '<<a.size()<<' '<<b.size()<<' '<<c.size()<<'\n';
}
