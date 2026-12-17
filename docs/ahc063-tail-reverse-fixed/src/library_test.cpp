#include "timed_trail_depth.hpp"
#include <cassert>
#include <functional>
#include <iostream>
#include <random>
#include <vector>

int main(){
    constexpr int cells=37;
    ahc::TimedTrailDepth<cells> tree;
    std::mt19937 rng(189546385u);
    int checks=0,rollbacks=0;
    for(int L=1;L<=80;++L){
        std::vector<int> history(L);
        for(int& x:history)x=rng()%cells;
        // History oldest to newest; API head first.
        const std::vector<int> init(history.rbegin(),history.rend());
        tree.reset(init);
        const auto check=[&](int now){
            for(int x=0;x<cells;++x){
                int want=L;
                for(int i=0;i<L;++i)if(history[history.size()-1-i]==x){want=i;break;}
                const int raw=tree.depth(x,now);
                assert(std::min(L,raw)==want);
                ++checks;
            }
        };
        std::function<void(int,int)> dfs = [&](int depth,int now){
            check(now);
            if(depth==0)return;
            for(int j=0;j<3;++j){
                const int x=rng()%cells;
                auto previous=tree.visit(x,now+1);
                history.push_back(x);
                dfs(depth-1,now+1);
                history.pop_back();tree.undo(previous);
                ++rollbacks;
                check(now);
            }
        };
        dfs(5,0);
    }
    std::cout<<"depth_checks="<<checks<<" rollback="<<rollbacks<<'\n';
}
