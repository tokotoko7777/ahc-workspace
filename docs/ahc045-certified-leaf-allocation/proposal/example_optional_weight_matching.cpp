#include "optional_weight_matching.hpp"
#include <iostream>
int main(){
    using namespace ahc045_match;
    // Greedy takes 10; pairing both better options gives 8+8.
    std::vector<Edge> e{{0,0,10},{0,1,8},{1,0,8}};
    for(int i:solve(2,2,e))std::cout<<e[i].l<<' '<<e[i].r<<' '<<e[i].w<<'\n';
}
