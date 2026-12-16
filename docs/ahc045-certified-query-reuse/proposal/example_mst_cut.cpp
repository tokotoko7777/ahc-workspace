#include <iostream>
#include <utility>
#include <vector>
#include "size_preserving_mst_cut_flat.hpp"
int main() {
    // Old groups {0,1} and {2,3}; 1-2 is a legal old-crossing cut of the
    // returned path 0─2─1─3, giving new groups {0,2} and {1,3} instead.
    std::vector<std::pair<int,int>> T{{0,2},{2,1},{1,3}};
    // The middle edge 2-1, not either endpoint edge, has sizes 2+2.
    for(auto cut:ahc045_treecut_flat::options(4,2,T))
        std::cout << cut.edge << ' ' << cut.a << '\n'; // 1 10 (group A gets {1,3}; sizes tie)
}
