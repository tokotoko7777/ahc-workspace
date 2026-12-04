#define AHC_SOFT_CONTROLS
#define main archived_solver_main
#include "soft-controls.cpp"
#undef main
int main() {
    Maze maze;
    if(!maze.read()) return 2;
    SoftControls soft(maze);
    std::mt19937 rng(529007);
    int count=0;
    const auto transition=maze.transitions();
    const auto base=maze.geometric({0,1,2,3},1.5);
    std::vector<double> initial(Maze::cells);
    initial[maze.start]=1;
    ForwardBackwardDP<int> dp(Maze::cells);
    for(int trial=0;trial<12;++trial) {
        const int from=trial*16;
        for(int t=0;t<Maze::turns;++t) {
            auto& w=soft.policy[t];
            w={}; w[base[t]]=1.;
            if(from<=t && t<from+3) {
                double sum=0.;
                for(double& e:w){e=1.+rng()%50;sum+=e;}
                for(double& e:w)e/=sum;
            }
        }
        soft.backward();
        const double want=soft.suffix[0][maze.start];
        double exhaustive=0.;
        for(int s=0;s<64;++s) {
            auto a=base;
            double p=1.0;
            for(int j=0;j<3;++j) { int d=(s>>(2*j))&3; a[from+j]=d; p*=soft.policy[from+j][d]; }
            dp.build(initial,a,transition);
            exhaustive+=p*dp.score();
        }
        if(std::abs(want-exhaustive)>1e-8) return 3;
        const auto [decoded,decoded_value]=soft.round();
        dp.build(initial,decoded,transition);
        if(decoded_value+1e-8<want || std::abs(decoded_value-dp.score())>1e-8) return 4;
        ++count;
    }
    std::cout << count << " mixture enumerations and non-decreasing roundings match\n";
}
