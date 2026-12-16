#include "phase_boundary_quotient.hpp"
#include <array>
#include <cassert>
int main(){
    const ahc::PhaseBoundaryQuotient::Graph g={{1},{0,2},{1,3},{2}};
    const std::array<int,1> ports={1};
    const std::array<unsigned char,4> exterior_and_ports_open={1,1,1,1};
    const ahc::PhaseBoundaryQuotient snapshot(g,0,ports,exterior_and_ports_open);
    const std::array<unsigned char,1> closed={0}, open={1};
    const auto shut=snapshot.flood(closed);
    assert(shut.endpoint(1)&&!shut.reachable(1)&&!shut.reachable(3));
    assert(snapshot.flood(open).reachable(3));
}
