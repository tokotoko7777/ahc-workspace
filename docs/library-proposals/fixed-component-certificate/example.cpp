#include "fixed_component_certificate.hpp"
#include <cassert>
int main(){
    using C=ahc::fixed_component_certificate<unsigned>;
    // path 0--1--2--3--4; original component is {1,2} from BFS.
    const C c=C::record(0b00110,0b01111,0b11111);
    assert(c.reachable(0b10110,0b00100).value()==0b00110);
    // Vertex 3 has become allowed and connects to the saved component.
    assert(!c.reachable(0b11110,0b00100));
    // Staying in 2 is still legal; vertex 3 forbidden by another piece.
    assert(c.adjacent_moves(0b10110,0b00100,0b01000).value()==0b00111);
}
