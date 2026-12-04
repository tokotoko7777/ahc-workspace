#define AHC_REVERSE_PAIR_REFINE
#define main solver_main
#include "reverse-pair-refine.cpp"
#undef main
int main() {
    Maze m;if(!m.read())return 1;
    auto a=m.greedy(3.,{0,1,2,3});
    std::vector<double> init(Maze::cells);init[m.start]=1.;
    ForwardBackwardDP<int> dp(Maze::cells);
    auto tr=m.transitions();
    auto score=[&](const auto& v){dp.build(init,v,tr);return dp.score();};
    std::mt19937 rng(88172);
    for(int t0=0;t0<32;++t0){
        const int t=rng()%199;
        auto b=a,probe=a;
        reverse_adjacent_sweep(m,b,t%2,t,t+2);
        if(!std::equal(b.begin(),b.begin()+t,a.begin())||
           !std::equal(b.begin()+t+2,b.end(),a.begin()+t+2))return 2;
        double expected=score(a);
        for(int x=0;x<4;++x)for(int y=0;y<4;++y){
            probe[t]=x;probe[t+1]=y;
            expected=std::max(expected,score(probe));
        }
        if(std::abs(expected-score(b))>1e-8)return 3;
    }
    for(int k=0;k<8;++k) {
        const double old=score(a);
        reverse_adjacent_sweep(m,a,k%2);
        if(old>score(a)+1e-8)return 4;
    }
}
