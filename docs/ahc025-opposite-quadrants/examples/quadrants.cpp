#include "../library/opposite-quadrants.hpp"
#include <cassert>
#include <cmath>
#include <numbers>
int main(){
    const auto q=ahc::OppositeQuadrants::both(0.,0.,0.);
    assert(q.negative==q.positive);
    assert(std::abs(q.positive-.5/std::numbers::pi)<1.e-15);
}
