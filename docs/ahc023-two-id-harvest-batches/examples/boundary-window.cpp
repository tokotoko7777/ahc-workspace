#include "../library/phase_boundary.hpp"
#include <cassert>
// Two interchangeable doorways into fixed cell 3: 0-1-3 and 0-2-3.
int main() {
    std::vector<std::vector<int>> graph{{1,2},{0,3},{0,3},{1,2}};
    std::vector<int> managed{1,2};
    std::vector<char> closed(4),plant(4),harvest(4);
    harvest[3]=1;
    const ahc_phase::Boundary q(graph,0,managed,closed,plant,harvest);
    const auto one=q.solve(1),both=q.solve(3);
    assert(one.ok && one.reach==2);
    assert(!both.ok && both.reach==0);
}
