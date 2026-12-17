#pragma GCC optimize("O3")
#include "../library/certified_three_cut.hpp"
#include <iostream>
int main(){
    // Each old group contains two vertices. The answer tree is a path
    // 0-2-4-1-3-5. Removing both proposed crossings must leave sizes 2,2,2,
    // and the crossings must span all *old* groups when contracted.
    std::array<unsigned,3> labels{0b000011,0b001100,0b110000};
    const std::pair<int,int> edges[]={{0,2},{2,4},{4,1},{1,3},{3,5}};
    const float rank[]={2,1,3,0,2};
    auto c=ahc_three_cut::choose(edges,labels,rank);
    std::cout<<c.a<<" "<<c.b<<"\n"; // 1 3. The new pieces are {0,2}, {4,1}, {3,5}.
}
