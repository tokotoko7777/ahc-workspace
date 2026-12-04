#define AHC_GRID_COORDINATE
#define main solver_main
#include "grid-coordinate.cpp"
#undef main
int main() {
    Maze m;if(!m.read())return 2;
    ForwardBackwardDP<int> dp(Maze::cells);
    GridCoordinate grid(m);
    std::vector<double> initial(Maze::cells);initial[m.start]=1.;
    const auto trans=m.transitions();
    const std::array<int,4> order{0,1,2,3};
    std::mt19937 rng(21116);
    int equal=0, legal=0, improved=0, degraded=0;
    double slow=0.,fast=0.;
    for(int k=0;k<30;++k){
        auto a=m.geometric(order,1.2+.05*k);
        for(int j=0;j<20;++j) a[rng()%Maze::turns]=rng()%4;
        dp.build(initial,a,trans);
        for(int j=0;j<6;++j){
            a=dp.actions();
            const double before=dp.score();
            const auto time=std::chrono::steady_clock::now();
            dp.coordinate_sweep(j%2==0,[&](std::size_t)->const auto&{return order;},trans,1e-9);
            const auto then=std::chrono::steady_clock::now();
            const auto old=dp.actions();
            const double expected=dp.score();
            const auto begin=std::chrono::steady_clock::now();
            grid.sweep(a,j%2==0);
            const auto end=std::chrono::steady_clock::now();
            slow+=std::chrono::duration<double>(then-time).count();
            fast+=std::chrono::duration<double>(end-begin).count();
            equal+=a==old;
            dp.build(initial,a,trans);
            if(dp.score()+1e-8<before)return 3;
            ++legal;
            improved+=dp.score()>expected+1e-8;
            degraded+=dp.score()+1e-8<expected;
        }
    }
    std::cout<<equal<<' '<<legal<<' '<<improved<<' '<<degraded<<' '<<slow<<' '<<fast<<'\n';
}
