// https://github.com/tokotoko7777/ahc-workspace
// Paired first-product moments for a standardized bivariate normal.
// Uses the SAME 5-node approximation as AHC025; not an exact quadrature.
#pragma once
#include <algorithm>
#include <cmath>
#include <cassert>
namespace ahc {
struct OppositeQuadrants {
    double negative; // E[XY 1(X<0,Y<0)]
    double positive; // E[XY 1(X>0,Y>0)]
    static double phi(double x) { return .39894228040143267794 * std::exp(-.5*x*x); }
    static double Phi(double x) { return .5 * std::erfc(-x*.7071067811865475244); }

    // X,Y have unit marginal variances, means a,b and correlation r.
    // Multiply each moment by sx*sy for unstandardized X*sx,Y*sy.
    // The intended problem range clips |r| at .998, never equal to 1.
    static OppositeQuadrants both(double a,double b,double r) {
        assert(std::isfinite(a) && std::isfinite(b) && std::abs(r)<1.);
        constexpr double t[5] = {-.9061798459386640,-.5384693101056831,0.,.5384693101056831,.9061798459386640};
        constexpr double w[5] = {.2369268850561891,.4786286704993665,.5688888888888889,.4786286704993665,.2369268850561891};
        const double ang=.5*std::asin(r), ab=a*b, aa=a*a+b*b;
        double integral=0.;
        // aa and ab are invariant under (a,b)->(-a,-b). Retain separate
        // erfc calls: 1-Phi(a) would lose small positive tail probabilities.
        for (int i=0;i<5;++i) {
            const double s=std::sin(ang*(1+t[i]));
            integral+=w[i]*std::exp(-.5*std::max(0.,aa-2*ab*s)/(1-s*s));
        }
        const double correction=integral*ang*.15915494309189533577;
        const double c=std::sqrt(1.-r*r), hb=(b-r*a)/c, ha=(a-r*b)/c;
        const double ap=phi(a),bp=phi(b),last=c*ap*phi(hb);
        auto half=[&](double x,double y,double u,double v) {
            const double l=Phi(x),q=Phi(y);
            const double both=std::clamp(l*q+correction,0.,std::min(l,q));
            return std::max(0.,(ab+r)*both+y*ap*Phi(v)+x*bp*Phi(u)+last);
        };
        return {half(-a,-b,-ha,-hb),half(a,b,ha,hb)};
    }
};
}
