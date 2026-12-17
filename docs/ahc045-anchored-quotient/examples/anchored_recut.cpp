#include "../library/anchored_tree_recut.hpp"
#include <array>
#include <cassert>
#include <iostream>
// Query reply (0,3) -- (3,1) -- (1,2).  Roots 0 and 2 stay in their
// respective cores.  City 1 was with root 0, city 3 with root 2.
int main(){
 using E=std::pair<int,int>;
 const std::array<E,3> true_query_mst{{{0,3},{3,1},{1,2}}};
 const auto cut=ahc_anchored_recut::choose(true_query_mst,0b0011,0b0001,0b0100,
                                            [](int i){return i==1?10:1;});
 assert(cut.edge==1&&cut.side==0b1001);
 std::cout<<"swap cities 1 and 3, keep roots 0 and 2\n";
}
