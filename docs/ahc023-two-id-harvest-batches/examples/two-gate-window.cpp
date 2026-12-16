#include "../library/two_gate_atlas.hpp"
#include <cassert>
int main(){
    std::vector<std::vector<int>> edges{{1},{0,2},{1,3},{2}};
    std::vector<int> blocked{-1,0,1,-1},cell{1,2};
    ahc_two_gate::Atlas atlas(edges,0,blocked);
    assert(!atlas.reaches(3,0,-1,cell));
    assert(atlas.reaches(3,0,1,cell));
    assert(atlas.route(3).chain.size()==1);
}
