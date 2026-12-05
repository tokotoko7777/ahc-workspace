#define main research_main
#include "diverse-run-edges.cpp"
#undef main
int main(){
    Maze m;if(!m.read())return 2;
    using Mask=std::array<unsigned char,4*Maze::cells>;
    Mask mask{};
    auto a=run_route(m,.95,1.25,0,&mask);
    if(a!=run_route(m,.95,1.25,0)) return 3;
    auto old=run_route(m,1.30,2.85,1);
    const auto backup=mask;
    auto b=run_route(m,1.30,2.85,1,&mask,1.35);
    if(mask!=backup || b.size()!=200) return 4;
    auto diff=[&](const auto& x){
        int d=0; for(int t=0;t<80;++t)d+=a[t]!=x[t];
        return d;
    };
    std::vector<double> init(Maze::cells);init[m.start]=1;
    ForwardBackwardDP<int> dp(Maze::cells);
    auto trans=m.transitions();
    dp.build(init,old,trans); auto v=dp.score();
    dp.build(init,b,trans);
    std::cout<<diff(old)<<'\t'<<diff(b)<<'\t'<<std::llround(250000*v)<<'\t'
             <<std::llround(250000*dp.score())<<'\n';
}
