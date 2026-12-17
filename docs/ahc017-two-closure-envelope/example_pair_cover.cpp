#include "shortest_pair_cover.hpp"
#include <array>
#include <cassert>
// In 0--1--2--3, deleting (1,2) changes only cross-cut pairs.
// One side of the cut is enough to test every changed unordered pair.
int main(){
    const std::array<int,4> u{1,0,1,2}, v{2,1,0,1};
    ahc::shortest_pair_cover<4,1> data;
    data.add(0,u,v,1);
    auto [dir,roots]=data.choose();
    assert(roots.size()==4&&roots.count()==2);
    assert(roots[0]&&roots[1]&&!roots[2]&&!roots[3]);
    assert(data.roots(dir,1)==roots);
    assert(data.count_target(roots,0,3));
    assert(!data.count_target(roots,1,0));
}
