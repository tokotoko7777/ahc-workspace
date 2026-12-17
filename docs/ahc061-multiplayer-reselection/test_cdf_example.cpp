#include "cdf_residual.hpp"
#include <array>
#include <cassert>
int main(){
    auto p=ahc::cdf_residual(std::array{0.,1.,0.,3.},.625);
    assert(p.index==3&&p.residual==.5);
    auto q=ahc::cdf_residual(std::array{.25,.75},p.residual);
    assert(q.index==1&&q.residual==1./3.);
}
