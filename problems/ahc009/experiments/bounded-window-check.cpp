#define main ahc_solver
#include "bounded-window.cpp"
#undef main
int main() {
    Maze m;if(!m.read())return 2;
    auto a=m.greedy(4.,{0,1,2,3});
    GridCoordinate grid(m);
    for(int k=0;k<8;++k) grid.sweep(a,k%2);
    long long exact_work=0, bounded_work=0;
    for(int w:{4,6})for(int left:{12,29,65,91,137,181}) {
        auto c=bounded_window(m,a,left,w,1000000);
        auto d=bounded_window(m,a,left,w,1000000,true);
        if(!c.complete || !d.complete || std::abs(m.score_only(c.actions)-m.score_only(d.actions))>1e-8
            || m.score_only(c.actions)+1e-8<m.score_only(a))return 1;
        exact_work+=d.visited;bounded_work+=c.visited;
    }
    std::cout<<12<<" "<<bounded_work<<" "<<exact_work<<'\n';
}
