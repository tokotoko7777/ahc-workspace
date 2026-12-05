#define main ahc009_with_bank_main
#include "bank-rollout.cpp"
#undef main

int main() {
    Maze m;
    if (!m.read()) return 2;
    std::array<std::vector<int>,4> routes{m.geometric({0,1,2,3},1.4),
      m.greedy(1.5,{1,0,2,3}),m.greedy(3.,{0,1,2,3}),m.greedy(6.,{0,1,2,3})};
    std::vector<const std::vector<int>*> bank;
    for (const auto& a:routes) bank.push_back(&a);
    const auto transition=m.transitions();
    std::vector<double> init(Maze::cells);
    init[m.start]=1.;
    ForwardBackwardDP<int> check(Maze::cells);
    double entry=0.;
    for (auto a:routes) {check.build(init,a,transition);entry=std::max(entry,check.score());}
    double approx=0.;
    auto t0=std::chrono::steady_clock::now();
    auto a=bank_rollout_seed(m,bank,&approx);
    const double wall=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    check.build(init,a,transition);
    if(std::abs(check.score()-approx)>1e-9 || check.score()<entry-1e-9) return 1;
    std::cout<<std::setprecision(15)<<entry<<' '<<check.score()<<' '<<wall<<'\n';
}
