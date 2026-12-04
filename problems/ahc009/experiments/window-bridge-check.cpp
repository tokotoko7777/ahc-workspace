#define AHC_WINDOW_BRIDGE
#define main solver_main
#include "window-bridge.cpp"
#undef main
int main(){
    Maze m;if(!m.read())return 1;
    std::mt19937 rng(29011);
    ForwardBackwardDP<int> dp(Maze::cells);
    std::vector<double> initial(Maze::cells); initial[m.start]=1.;
    const auto trans=m.transitions();
    const auto score=[&](const std::vector<int>& a){
        dp.build(initial,a,trans);
        return dp.score();
    };
    const auto a=m.geometric({0,1,2,3},1.0/(1.-m.forget));
    const auto old=score(a);
    for(int k=0;k<30;++k){
        const int len=(k%3==0?2:(k%2?7:14));
        const int l=rng()%(Maze::turns-len+1);
        const auto b=window_bridge(m,a,l,len);
        if(!std::equal(a.begin(),a.begin()+l,b.begin()) ||
           !std::equal(a.begin()+l+len,a.end(),b.begin()+l+len)) return 2;
        const double got=score(b);
        if(got+1e-8<old) return 3;
        if(len==2) {
            double best=old;
            auto c=a;
            for(int x=0;x<4;++x) for(int y=0;y<4;++y) {
                c[l]=x;c[l+1]=y;
                best=std::max(best,score(c));
            }
            if(std::abs(got-best)>1e-8) return 4;
        }
    }
    std::cout<<"30 valid nondecreasing windows, including 10 exhaustive matches\n";
}
