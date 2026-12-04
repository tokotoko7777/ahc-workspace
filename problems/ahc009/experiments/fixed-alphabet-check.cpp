#define main archived_solver_main
#include "fixed-alphabet.cpp"
#undef main
int main(int argc,char**) {
    Maze m;
    if(!m.read()) return 2;
    const auto transition=m.transitions();
    for(int t=0;t<Maze::turns;++t) for(int i=0;i<Maze::cells;++i) for(int k=0;k<4;++k) {
        double sum=0.;
        transition(t,i,k,[&](int dst,double p,double reward) {
            assert(dst>=-1 && dst<Maze::cells && p>=0. && std::isfinite(p) && std::isfinite(reward));
            assert(dst<0 ? reward==400.-t : reward==0.);
            sum+=p;
        });
        assert(std::abs(sum-1.)<=1e-15);
    }
    auto run=[&]<bool Check>() {
        std::vector<double> mass(Maze::cells);
        mass[m.start]=1.;
        std::array<int,4> dirs{0,1,2,3};
        ForwardBackwardDP<int> c(Maze::cells);
        double total=0.;
        unsigned long long hash=0;
        const auto then=std::chrono::steady_clock::now();
        for(int i=0;i<12;++i) {
            auto a=m.geometric(dirs,1.+i*.09);
            c.build(mass,a,transition);
            for(int j=0;j<12;++j) {
                if constexpr (Check)
                    c.coordinate_sweep(j%2==0,[&](std::size_t)->const auto& {return dirs;},transition,1e-9);
                else c.coordinate_sweep_fixed(j%2==0,dirs,transition,1e-9);
            }
            for(int k:c.actions()) hash=hash*131+k+1;
            total+=c.score();
        }
        return std::tuple{hash,total,std::chrono::duration<double>(std::chrono::steady_clock::now()-then).count()};
    };
    using Result=std::tuple<unsigned long long,double,double>;
    Result A,B;
    if(argc>1) { B=run.template operator()<false>(); A=run.template operator()<true>(); }
    else { A=run.template operator()<true>(); B=run.template operator()<false>(); }
    auto [ah,as,at]=A;
    auto [bh,bs,bt]=B;
    if(ah!=bh || as!=bs) return 3;
    std::cout<<ah<<' '<<as<<' '<<at<<' '<<bt<<'\n';
}
