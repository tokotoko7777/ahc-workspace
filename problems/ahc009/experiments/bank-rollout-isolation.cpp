#define main ahc009_with_bank_main
#include "bank-rollout.cpp"
#undef main
int main(){
    Maze m; if(!m.read()) return 2;
    auto plan=std::array<std::vector<int>,4>{m.geometric({0,1,2,3},1.4),
      m.greedy(1.5,{1,0,2,3}),m.greedy(3.,{0,1,2,3}),m.greedy(6.,{0,1,2,3})};
    GridCoordinate gc(m);
    std::vector<double> init(Maze::cells);
    init[m.start]=1;
    ForwardBackwardDP<int> dp(Maze::cells);
    const auto tr=m.transitions();
    auto score=[&](const auto& actions){dp.build(init,actions,tr);return dp.score();};
    auto work=[&](auto& actions,int from,int to) {
        for(int i=from;i<to;++i) if(!gc.sweep(actions,i%2==0)) break;
    };
    for(auto& a:plan) work(a,0,3);
    std::array<double,4> rank;
    for(int i=0;i<4;++i) rank[i]=score(plan[i]);
    std::array<int,4> index{0,1,2,3};
    std::stable_sort(index.begin(),index.end(),[&](int i,int j){return rank[i]>rank[j];});
    std::vector<const std::vector<int>*> bank;
    for(int i:index) bank.push_back(&plan[i]);
    auto proposal=bank_rollout_seed(m,bank);
    double new3=score(proposal), old10=0;
    for(auto& a:plan){work(a,3,10);old10=std::max(old10,score(a));}
    work(proposal,0,10);
    std::cout<<std::setprecision(15)<<rank[index[0]]<<'\t'<<new3<<'\t'
             <<old10<<'\t'<<score(proposal)<<'\n';
}
