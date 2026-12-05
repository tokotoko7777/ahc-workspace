#define main solver_main
#include "diverse-run-edges.cpp"
#undef main
int main(){
    Maze m;if(!m.read())return 2;
    std::array<unsigned char,4*Maze::cells> mask{};
    auto one=run_route(m,.95,1.25,0,&mask);
    auto old=run_route(m,1.30,2.85,1);
    auto alt=run_route(m,1.30,2.85,1,&mask,1.35);
    GridCoordinate g(m);
    std::vector<double> init(Maze::cells);init[m.start]=1;
    ForwardBackwardDP<int> dp(Maze::cells);
    auto tr=m.transitions();
    for(int k=0;k<10;++k){
        g.sweep(one,k%2==0);g.sweep(old,k%2==0);g.sweep(alt,k%2==0);
        if(k!=2 && k!=9)continue;
        for(const auto* v:{&one,&old,&alt}){
            dp.build(init,*v,tr);
            std::cout<<std::llround(250000*dp.score())<<'\t';
        }
    }
    std::cout<<'\n';
}
