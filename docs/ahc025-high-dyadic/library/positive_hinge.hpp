#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// Positive-part moments for a scalar Gaussian G. For a jointly Gaussian T,
// E[(T*(G-T))_+, G>0] <= min{E[G_+^2]/4,
//                          E[G_+^3]/(6 sqrt(2pi) sd(T|G))}.
// This is a model bound, not a certificate about an unobserved sample.
namespace ahc {
struct positive_hinge {
    struct Side { double quad, density; };
    std::array<Side,2> side{};
    static double cdf(double z) {return .5*std::erfc(-z*.7071067811865475244);}
    static double pdf(double z) {return .39894228040143267794*std::exp(-.5*z*z);}
    void reset(double mean,double sd) {
        const double z=mean/sd, p=cdf(z),h=pdf(z);
        for(int s:{-1,1}){
            const bool k=s>0;
            const double x=mean*s,u=k?p:1.-p;
            const double a=std::max(0.,x*u+sd*h);
            const double b=std::max(0.,x*a+sd*sd*u);
            const double c=std::max(0.,x*b+2.*sd*sd*a);
            side[k]={b*.25,c*.06649038006690545};
        }
    }
    double cap(bool positive,double conditional_sd)const {
        const auto& y=side[positive];
        return conditional_sd>0.?std::min(y.quad,y.density/conditional_sd):y.quad;
    }
};
}
