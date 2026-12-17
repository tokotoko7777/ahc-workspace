#pragma once
// https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc061-multiplayer-reselection/cdf_residual.hpp
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
namespace ahc {
struct cdf_draw {
    std::size_t index;
    double residual;
};
// Draw a nonempty half-open atom and retain the uniform coordinate within it.
// Invalid input -> index == mass.size(). u is clamped to [0, 1).
inline cdf_draw cdf_residual(std::span<const double> mass,double u) {
    const auto invalid=cdf_draw{mass.size(),0.};
    if(!std::isfinite(u)) return invalid;
    double total=0.;
    for(double v:mass){
        if(!(v>=0.)) return invalid;
        total+=v;
    }
    if(!std::isfinite(total)||total==0.) return invalid;
    const double last=std::nextafter(1.,0.);
    double at=std::clamp(u,0.,last)*total;
    if(at>=total) at=std::nextafter(total,0.);
    double lo=0.;
    for(std::size_t i=0;i<mass.size();i++){
        double hi=lo+mass[i];
        if(at<hi) return {i,std::clamp((at-lo)/mass[i],0.,last)};
        lo=hi;
    }
    return invalid;
}
} // namespace ahc
