#include "../library/monotone-shortest-route.hpp"
#include <cassert>
#include <vector>
int main(){
    const std::vector<std::vector<int>> g{{1,2},{0,3},{0,3},{1,2}};
    ahc::MonotoneShortestRoute route(g.size());
    assert(route.next(g,0,3)==1); // Equal-length routes: g[0] order wins.
    route.block(2);              // Unused alternative, cached route is valid.
    assert(route.next(g,0,3)==1);
    assert(route.next(g,1,3)==3);
}
