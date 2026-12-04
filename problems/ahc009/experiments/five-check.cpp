#define AHC_FIVE_EXPERIMENT
#define main ahc_main
#include "five-neighborhood.cpp"
#undef main
int main() {
    Maze m;
    if(!m.read()) return 2;
    auto a=m.geometric({0,1,2,3},1.5);
    for(int k=0;k<6;++k) triple_sweep(m,a,k%3);
    FiveSearch f(m);
    using V=FiveSearch::V;
    V live{}, tmp{};
    live[m.start]=1.;
    auto step=[&](V& x,V& y,int d) {
        y.fill(0.);
        for(int i=0;i<Maze::cells;++i) {
            y[i]+=m.forget*x[i];
            y[m.next[i][d]]+=(1.-m.forget)*x[i];
        }
        const double ap=y[m.target];
        y[m.target]=0.;
        return ap;
    };
    std::vector<V> suffix(Maze::turns+1);
    for(int t=Maze::turns-1;t>=0;--t)
        for(int i=0;i<Maze::cells;++i) {
            int j=m.next[i][a[t]];
            suffix[t][i]=m.forget*suffix[t+1][i]+(1.-m.forget)*(j==m.target?400.-t:suffix[t+1][j]);
        }
    unsigned leaves=0, blocks=0, better=0;
    for(int t=0;t<Maze::turns;++t) {
        if(t+5<=Maze::turns && t%4==0) {
            FiveSearch::P pad{};
            std::copy(live.begin(),live.end(),pad.begin()+20);
            auto result=f.block(pad,suffix[t+5],t,a);
            double best=-1., incumbent=0.;
            int original=0;
            for(int j=0;j<5;++j) original|=a[t+j]<<(2*j);
            for(int s=0;s<1024;++s) {
                V x=live,y{};
                double v=0.;
                for(int j=0;j<5;++j) { v+=(400.-t-j)*step(x,y,(s>>(2*j))&3); x.swap(y); }
                for(int i=0;i<Maze::cells;++i) v+=x[i]*suffix[t+5][i];
                best=std::max(best,v);
                if(s==original) incumbent=v;
            }
            if(std::abs(result.score-best)>1e-8) return 3;
            better+=best>incumbent+1e-8;
            leaves+=result.leaves;
            ++blocks;
        }
        step(live,tmp,a[t]); live.swap(tmp);
    }
    std::cout<<blocks<<" windows, "<<leaves<<" leaves vs "<<blocks*1024<<", "<<better<<" improvements\n";
}
