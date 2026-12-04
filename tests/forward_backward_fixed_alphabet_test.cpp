#include "../library/forward-backward-dp.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <random>
#include <vector>

int main() {
    std::mt19937 rng(263257);
    for (int trial = 0; trial < 1000; ++trial) {
        const int states = 1 + rng() % 12, times = rng() % 20;
        struct Edge { int to; double reward; };
        std::vector<Edge> edge(times * states * 8);
        for (auto& e : edge) {
            e.to = int(rng() % (states + 1)) - 1;
            e.reward = (int(rng() % 29) - 14) / 3.;
        }
        const auto trans = [&](std::size_t t, int s, int a, auto emit) {
            for (int j = 0; j < 2; ++j) {
                const auto e = edge[((t * states + s) * 4 + a) * 2 + j];
                emit(e.to, j == 0 ? 0.25 : 0.75, e.reward);
            }
        };
        std::vector<int> actions(times);
        for (auto& a : actions) a = rng() % 4;
        std::vector<double> initial(states), terminal(states);
        initial[rng() % states] = 1.;
        for (auto& z : terminal) z = (int(rng() % 16) - 7) / 2.;
        ForwardBackwardDP<int> regular(states), fixed(states);
        regular.build(initial, actions, trans, terminal);
        fixed.build(initial, actions, trans, terminal);
        auto test = [&]<std::size_t K>(std::array<int,K> choices, bool reverse, double min_gain) {
            std::size_t a=0;
            for(int i=0;i<times;++i) {
                const int t=reverse ? times-i-1 : i;
                const int old=regular.actions()[t];
                int chosen=old;
                double best=regular.score_if_changed(t,old,trans)+min_gain;
                for(int j:choices) {
                    const auto v=regular.score_if_changed(t,j,trans);
                    if(v>best) { best=v; chosen=j; }
                }
                if(chosen!=old) { regular.commit_change(t,chosen,trans); ++a; }
            }
            const auto b = fixed.coordinate_sweep_fixed(reverse, choices, trans, min_gain);
            assert(a == b && regular.actions() == fixed.actions());
            assert(regular.score() == fixed.score());
            for(int t=0;t<times;++t) {
                const int j = rng() % 4;
                assert(regular.score_if_changed(t,j,trans) == fixed.score_if_changed(t,j,trans));
            }
        };
        test(std::array<int,4>{2, 0, 1, 3}, false, 0.);
        test(std::array<int,2>{3, 3}, true, .05);
        test(std::array<int,0>{}, false, 0.);
        test(std::array<int,3>{1, 3, 0}, true, 1e-9);
    }
    std::cout << "4000 paired sweeps match\n";
}
