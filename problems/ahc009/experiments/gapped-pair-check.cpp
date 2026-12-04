#define AHC_GAPPED_PAIR
#define main archived_solver_main
#include "gapped-pair.cpp"
#undef main
int main() {
    Maze m; if(!m.read()) return 2;
    const auto tr=m.transitions();
    std::vector<double> init(Maze::cells);
    init[m.start]=1.;
    ForwardBackwardDP<int> dp(Maze::cells);
    const auto base=m.geometric({0,1,2,3},1.6);
    int n=0;
    for(int gap:{2,4,6}) {
        auto a=base;
        for(int k=0;k<3;++k) triple_sweep(m,a,k);
        auto test=a;
        const int offset=gap-1;
        gapped_pair_sweep(m,test,offset,gap);
        for(int t=offset;t+gap<Maze::turns;t+=gap+1) {
            double best=-1.;
            for(int v=0;v<16;++v) {
                a[t]=v/4; a[t+gap]=v%4;
                dp.build(init,a,tr);
                best=std::max(best,dp.score());
            }
            a[t]=test[t]; a[t+gap]=test[t+gap];
            dp.build(init,a,tr);
            if(std::abs(dp.score()-best)>2e-9) return 3;
            ++n;
        }
        if(a!=test) return 4;
    }
    std::cout << n << " gapped windows match exhaustive complete rescoring\n";
}
