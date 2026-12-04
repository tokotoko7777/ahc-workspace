#define AHC_SPARSE_PAIR
#define main archived_solver_main
#include "sparse-pair.cpp"
#undef main
int main() {
    Maze m; if(!m.read()) return 2;
    std::vector<double> init(Maze::cells);
    init[m.start]=1.;
    const auto tr=m.transitions();
    ForwardBackwardDP<int> dp(Maze::cells);
    auto before=m.geometric({0,1,2,3},1.45);
    for(int k=0;k<4;++k) triple_sweep(m,before,k%3);
    auto after=before;
    sparse_pair_sweep(m,after,3);
    int cases=0, cooperative=0;
    for(int t=3;t<200;t+=13) {
        const int end=std::min(t+13,200);
        dp.build(init,before,tr);
        const double base=dp.score();
        double opt=base;
        const int at=before[t];
        for(int x=0;x<4;++x) {
            before[t]=x;
            dp.build(init,before,tr);
            opt=std::max(opt,dp.score());
            for(int h=t+1;h<end;++h) {
                const int old=before[h];
                for(int y=0;y<4;++y) {
                    const double s=dp.score_if_changed(h,y,tr);
                    opt=std::max(opt,s);
                }
                before[h]=old;
            }
        }
        before[t]=at;
        int changes=0;
        for(int h=t;h<end;++h) changes+=before[h]!=after[h];
        std::copy(after.begin()+t,after.begin()+end,before.begin()+t);
        dp.build(init,before,tr);
        if(std::abs(dp.score()-opt)>2e-9 || changes>2) return 3;
        cooperative+=changes==2;
        ++cases;
    }
    std::cout<<cases<<" windows exact; "<<cooperative<<" two-command selections\n";
}
