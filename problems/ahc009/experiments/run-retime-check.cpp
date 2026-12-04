#define AHC_RETIME_RUNS
#define main archived_solver_main
#include "run-retime.cpp"
#undef main
int main() {
    Maze m; if(!m.read()) return 2;
    ForwardBackwardDP<int> dp(Maze::cells);
    auto tr=m.transitions();
    std::vector<double> init(Maze::cells);
    init[m.start]=1.;
    std::mt19937 rng(388717);
    int wins=0;
    for(int k=0;k<16;++k) {
        auto a=run_route(m,.95,1.25,k%2);
        for(int j=0;j<3*k;++j) a[rng()%Maze::turns]=rng()%4;
        dp.build(init,a,tr);
        const auto before=retime_score(m,a);
        if(std::abs(dp.score()-before)>1e-8) return 3;
        a=retime_runs(m,a,std::chrono::steady_clock::now()+std::chrono::milliseconds(40),k);
        if(a.size()!=Maze::turns || !std::all_of(a.begin(),a.end(),[](int x){return x>=0 && x<4;})) return 4;
        dp.build(init,a,tr);
        const auto after=retime_score(m,a);
        if(std::abs(dp.score()-after)>1e-8 || after<before-1e-8) return 5;
        wins+=after>before+1e-8;
    }
    std::cout<<16<<" scores agree, "<<wins<<" retimings improve the unpolished input\n";
}
