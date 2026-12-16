#include "../library/reverse_planting.hpp"
#include <cassert>
int main(){
    // 0-1-2. Work at 2 would be blocked if the crop in 1 were planted
    // before it. The exact reverse operation recovers legal latest dates.
    using namespace ahc_reverse_plant;
    std::vector<std::vector<int>> g{{1},{0,2},{1}};
    const std::vector<Job> jobs{{1,3,6},{2,4,6}};
    const auto a=solve(g,0,6,jobs);
    assert(a.feasible && a.planted==std::vector<int>({3,3}));
}
