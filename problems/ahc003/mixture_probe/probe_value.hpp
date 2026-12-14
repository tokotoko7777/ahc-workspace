#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// One-dimensional predictive Gaussian mixture, and the conditional mean of a
// fixed route contrast D given the observed noisy route length Y.
// Each component uses D|Y=y mean gap + cross/var * (y - mean).
namespace probe_value {
struct Component {double mean,var,gap,cross;};
struct Value {double fixed=0,tempered=0;};
constexpr double invroot2=0.7071067811865475244;
constexpr double invroot2pi=0.3989422804014326779;
inline double phi(double z) {return invroot2pi*std::exp(-.5*z*z);}
inline double gap(const Component& c,double y) {return c.gap+c.cross/c.var*(y-c.mean);}
inline double cdf_delta(double u,double v) {
    if(u>=0)return .5*(std::erfc(u*invroot2)-std::erfc(v*invroot2));
    return .5*(std::erfc(-v*invroot2)-std::erfc(-u*invroot2));
}
inline double contribution(const Component& c,double sd,double a,double b) {
    const double u=(a-c.mean)/sd,v=(b-c.mean)/sd;
    return c.gap*cdf_delta(u,v)+(c.cross/sd)*(phi(u)-phi(v));
}

// Profit in expected route length relative to committing to the current
// preferred route. Both policies are evaluated against the *same* untempered
// predictive mixture; only their rule for switching the route differs.
// The tempered rule uses the incumbent learner's half-log-likelihood update.
// This is one-step lookahead with frozen candidate routes and Gaussian moments.
inline Value score(const std::array<Component,2>& c,double p,int substeps=2) {
    const double q=1.-p;
    const std::array sd{std::sqrt(c[0].var),std::sqrt(c[1].var)};
    const double lo=std::min(c[0].mean-8.*sd[0],c[1].mean-8.*sd[1]);
    const double hi=std::max(c[0].mean+8.*sd[0],c[1].mean+8.*sd[1]);
    const double sign=(p*c[0].gap+q*c[1].gap>=0)?1.:-1.;
    const auto integrate=[&](double a,double b) {
        return -sign*(p*contribution(c[0],sd[0],a,b)+q*contribution(c[1],sd[1],a,b));
    };
    Value out;
    const double f_l=sign*(p*gap(c[0],lo)+q*gap(c[1],lo));
    const double f_r=sign*(p*gap(c[0],hi)+q*gap(c[1],hi));
    if(f_l<0&&f_r<0)out.fixed=integrate(lo,hi);
    else if((f_l<0)!=(f_r<0)) {
        double root=lo+(hi-lo)*f_l/(f_l-f_r);
        out.fixed=f_l<0?integrate(lo,root):integrate(root,hi);
    }
    const double logit=std::log(p/q);
    const double log_sd_ratio=std::log(sd[1]/sd[0]);
    const auto tempered=[&](double y) {
        const double a=(y-c[0].mean)/sd[0],b=(y-c[1].mean)/sd[1];
        const double logits=std::clamp(logit+.5*(log_sd_ratio-.5*(a*a-b*b)),-20.,20.);
        const double w=1./(1.+std::exp(-logits));
        return sign*(w*gap(c[0],y)+(1.-w)*gap(c[1],y));
    };
    std::vector<double> knots;
    knots.reserve(32*substeps+8);
    for(int m=0;m<2;++m) {
        for(int i=-8*substeps;i<=8*substeps;++i)
            knots.push_back(c[m].mean+(double(i)/substeps)*sd[m]);
        if(c[m].cross!=0.) {
            const double r=c[m].mean-c[m].gap*c[m].var/c[m].cross;
            if(lo<r&&r<hi)knots.push_back(r);
        }
    }
    std::sort(knots.begin(),knots.end());
    double start=lo, left=lo;
    bool lneg=tempered(left)<0.;
    for(double right:knots) {
        if(right<=left)continue;
        const bool rneg=tempered(right)<0.;
        if(lneg!=rneg) {
            double a=left,b=right;
            for(int i=0;i<32;++i) {
                const double m=(a+b)*.5;
                if((tempered(m)<0.)==lneg)a=m;
                else b=m;
            }
            const double root=(a+b)*.5;
            if(lneg)out.tempered+=integrate(start,root);
            else start=root;
        }
        left=right;
        lneg=rneg;
    }
    if(lneg)out.tempered+=integrate(start,hi);
    return out;
}
}
