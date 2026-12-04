#define AHC_QUAD_SWEEP
#define main solver_main
#include "quad-sweep.cpp"
#undef main
int main(){
    Maze m;if(!m.read())return 1;
    std::mt19937 rng(6161);
    ForwardBackwardDP<int> dp(Maze::cells);
    std::vector<double> initial(Maze::cells); initial[m.start]=1.;
    const auto trans=m.transitions();
    const auto score=[&](const std::vector<int>& a){dp.build(initial,a,trans);return dp.score();};
    const auto a=m.geometric({0,1,2,3},1.0/(1.-m.forget));
    for(int i=0;i<5;++i){
        const int p=rng()%197;
        auto b=a,c=a;
        quad_sweep(m,b,p,p+4);
        if(!std::equal(a.begin(),a.begin()+p,b.begin())||
           !std::equal(a.begin()+p+4,a.end(),b.begin()+p+4)) return 2;
        double hi=score(a);
        for(int s=0;s<256;++s){
            for(int j=0;j<4;++j)c[p+j]=(s>>(2*j))&3;
            hi=std::max(hi,score(c));
        }
        if(std::abs(hi-score(b))>1e-8)return 3;
    }
    double peak=0.;
    for(int offset=0;offset<4;++offset){
        auto b=a;
        auto start=std::chrono::steady_clock::now();
        quad_sweep(m,b,offset);
        peak=std::max(peak,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        if(score(b)+1e-8<score(a))return 4;
    }
    std::cout<<"5 exhaustive windows; max full-sweep ms "<<peak<<'\n';
}
