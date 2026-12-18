#include "euclidean_triangle_f32.hpp"
#include <cassert>
int main() {
    const std::array<ahc_triangle_f32::Point,3> p{{{0.f,0.f},{3.f,4.f},{0.f,4.f}}};
    constexpr int stride=5;
    std::array<float,stride*3> upper{};
    upper[1*stride+0]=-999.f; // untouched, lower half
    upper[1*stride+4]=-999.f; // untouched, row padding
    ahc_triangle_f32::Workspace scratch;
    scratch.add_fast(p,stride,upper);
    scratch.add_fast(p,stride,upper);
    assert(upper[0*stride+1]==10.f&&upper[0*stride+2]==8.f&&upper[1*stride+2]==6.f);
    assert(upper[1*stride+0]==-999.f&&upper[1*stride+4]==-999.f);
}
