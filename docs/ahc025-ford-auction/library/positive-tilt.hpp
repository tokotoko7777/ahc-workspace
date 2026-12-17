// https://github.com/tokotoko7777/ahc-workspace
// A positive variable with density proportional to exp(h x - k x^2/2), x>=0.
// The moment projection is an approximation to the joint model; not a proof.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
namespace ahc {
struct positive_tilt {
    struct moments { double mean, var; };
    struct natural { double h, k; };
    struct step {
        double mean=0.,cov=0.;
        explicit operator bool() const {return mean!=0. || cov!=0.;}
    };
    static moments unit(double a){
        if(a < -4.) {
            // For b=-a, inverse Mills ratio is b + 1/(b + 2/(b+...)).
            // The mean is just the continued-fraction remainder. Differentiate
            // that small quantity directly rather than subtracting two O(b^2) terms.
            const double b=-a;
            double r=0.,v=0.;
            for(int k=52;k>0;--k){
                const double d=b+r;
                v=k*(1.-v)/(d*d);
                r=k/d;
            }
            return {r,v};
        }
        const double r=.39894228040143267794*std::exp(-.5*a*a)/(.5*std::erfc(-.7071067811865475244*a));
        const double m=a+r;
        return {m,1.-r*m};
    }
    static std::optional<moments> project(double h,double k) {
        if(!(k>=0.))return {};
        if(k==0.) {
            if(!(h<0.))return {};
            return moments{-1./h,1./(h*h)};
        }
        const double t=std::sqrt(k);
        auto [m,v]=unit(h/t);
        return moments{m/t,v/k};
    }
    static std::optional<natural> fit(double m,double v) {
        if(!(m>0.&&v>0.))return {};
        const double r=v/(m*m);
        if(!(r<=1.00000001))return {};
        if(r>=1.-1.e-10)return natural{-1./m,0.};
        // The normalized variance decreases with h/sqrt(k).
        double lo=-2./std::sqrt(1.-r), hi=2./std::sqrt(r);
        for(int t=0;t<55;++t){
            const double z=.5*(lo+hi);
            const auto p=unit(z);
            if(p.var>r*p.mean*p.mean)lo=z;
            else hi=z;
        }
        const double z=.5*(lo+hi),q=unit(z).mean/m;
        return natural{z*q,q*q};
    }
    double h0=0.,k0=0.,eta=0.,tau=0.;
    bool valid=false;
    bool reset(double m,double v){
        const auto p=fit(m,v);
        valid=bool(p);eta=tau=0.;
        if(valid){h0=p->h-m/v;k0=p->k-1./v;}
        return valid;
    }
    // EP correction factor = positive tilted marginal / original Gaussian.
    // With no new observations the correction should be a fixed point.
    step next(double m,double v,double rate=.5,double tiny=1.e-5) {
        if(!valid||!(v>1.e-13))return {};
        const double h=m/v-eta+h0;
        double k=1./v-tau+k0;
        if(k<0. && k*v> -1.e-9)k=0.;
        const auto u=project(h,k);
        if(!u||!(u->var>1.e-14)||!std::isfinite(u->mean))return {};
        const double dk=rate*(1./u->var-1./v);
        const double dh=rate*(u->mean/u->var-m/v);
        const double w=1.+v*dk;
        if(!(w>.25)||!std::isfinite(w))return {};
        const double a=(dh-m*dk)/w,b=dk/w;
        if(std::abs(a)*std::sqrt(v)<tiny&&std::abs(b)*v<tiny)return {};
        if(!(std::abs(a)*std::sqrt(v)<6.))return {};
        eta+=dh;tau+=dk;
        return {a,b};
    }
};
}
