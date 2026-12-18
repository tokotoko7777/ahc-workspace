#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace ahc_workbench {
struct WeightedQuadrature2 {
    std::array<long double,2> x{},weight{};
    int size=0;
};
// A positive, finite, univariate discrete measure. Weight zero ignores that
// point. Reject negative/nonfinite weights, invalid positive-weight points,
// empty measure or numerically unrepresentable normalization/variance.
// With exact arithmetic, outputs the same normalized moments through degree
// 3 (2 Gaussian nodes) and stays in the input support hull.
template<class X,class W>
std::optional<WeightedQuadrature2> weighted_quadrature2(const X* x,const W* weight,std::size_t n) {
    if(!x||!weight||!n)return std::nullopt;
    long double maxw=0;
    long double lo=std::numeric_limits<long double>::infinity(),hi=-lo;
    for(std::size_t j=0;j<n;++j){
        const auto w=(long double)weight[j];
        if(!std::isfinite(w)||w<0)return std::nullopt;
        if(w==0)continue;
        const auto z=(long double)x[j];
        if(!std::isfinite(z))return std::nullopt;
        maxw=std::max(maxw,w);
        lo=std::min(lo,z);hi=std::max(hi,z);
    }
    if(maxw==0)return std::nullopt;
    if(lo==hi)return WeightedQuadrature2{{lo,lo},{1,0},1};
    // Translate and scale first, avoiding high powers in user coordinates.
    const auto range=hi-lo;
    if(!std::isfinite(range)||range<=0)return std::nullopt;
    long double total=0,m=0;
    for(std::size_t j=0;j<n;++j)if(weight[j]>0){
        const auto z=((long double)x[j]-lo)/range,w=(long double)weight[j]/maxw;
        total+=w;m+=w*z;
    }
    if(total<=0||!std::isfinite(total))return std::nullopt;
    m/=total;
    long double v=0,t=0;
    for(std::size_t j=0;j<n;++j)if(weight[j]>0){
        const auto z=((long double)x[j]-lo)/range-m,w=(long double)weight[j]/maxw;
        const auto k=w*z*z;
        v+=k;t+=k*z;
    }
    if(v<=0||!std::isfinite(v)||!std::isfinite(t))return std::nullopt;
    const long double skew=t/v;
    v/=total;
    if(v<=0||!std::isfinite(skew))return std::nullopt;
    const long double h=std::hypot(skew,2*std::sqrt(v));
    const long double pos=skew>=0?(h+skew)/2 : (2*v)/(h-skew);
    const long double neg=skew>=0?(-2*v)/(h+skew) : (skew-h)/2;
    const long double a=m+neg,b=m+pos;
    constexpr auto eps=32*std::numeric_limits<long double>::epsilon();
    if(!std::isfinite(pos)||!std::isfinite(neg)||!(neg<0&&pos>0)||
        a<-eps||b>1+eps||!(a<=b))return std::nullopt;
    // Roundoff may put a two-point rule within a few ulps of its hull.
    const auto x0=std::clamp(std::fma(range,std::clamp(a,0.L,1.L),lo),lo,hi);
    const auto x1=std::clamp(std::fma(range,std::clamp(b,0.L,1.L),lo),lo,hi);
    const auto q=pos/(pos-neg),r=(-neg)/(pos-neg);
    if(!(q>0&&r>0)||!std::isfinite(x0)||!std::isfinite(x1)||x0>x1)return std::nullopt;
    return WeightedQuadrature2{{x0,x1},{q,r},2};
}
}
