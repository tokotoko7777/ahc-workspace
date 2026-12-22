// 定手数の木上ビーム。毎層、全葉に共通する唯一の子をたどり、再生の割合を測る。
#include "../library/tree-beam-search.hpp"
#include <array>
#include <iostream>
#include <cstdint>
#include <cassert>
struct State {
    std::uint64_t value=0;
    State() = default;
    State(State&&)=default;
    State(const State&)=delete;
};
struct Move {int choice; std::uint64_t before=0;};
void run(int width, int mode) {
    using U=std::uint64_t;
    TreeBeamSearch<State, Move, U> b({},0,width);
    long long common=0,applied=0,undone=0,generated=0;
    auto apply=[&](State& s,Move& a){
        ++applied; a.before=s.value;
        s.value=mode==0 ? s.value*6364136223846793005ULL+1442695040888963407ULL*(a.choice+1)
                        : s.value+1+a.choice;
    };
    auto undo=[&](State& s,Move& a){++undone;s.value=a.before;};
    const auto rank=[](const State& s){return s.value;};
    for (int layer=0;layer<120;++layer) {
        int i=0;
        while (b.nodes[i].first_child!=-1 && b.nodes[b.nodes[i].first_child].next_sibling==-1)
            ++common,i=b.nodes[i].first_child;
        auto expand=[](const State&){return std::array<Move,6>{{{0},{1},{2},{3},{4},{5}}};};
        bool ok=b.step(expand,apply,undo,rank);
        assert(ok && b.state.value==0 && b.current_node==0);
        generated+=b.last_generated_count();
    }
    assert(applied==undone);
    std::cout<<"width="<<width<<" ranking="<<(mode==0?"mixed":"additive")
             <<" generated="<<generated<<" replay="<<applied-generated
             <<" common="<<common<<" total_apply="<<applied<<" common_pct="<<100.0*common/applied<<"\n";
}
int main() {run(1,0);run(64,0);run(64,1);}
