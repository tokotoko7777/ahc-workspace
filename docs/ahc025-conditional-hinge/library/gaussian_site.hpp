#pragma once
#include <algorithm>
#include <cmath>
namespace ahc {
// Scalar reversible normal site. Approximate P(sign*(z + noise)>0)
// or a noisy equality z=0. The caller supplies m=E[z], v=Var(z) and
// applies returned increments on direction u=Cov(x,z). An empty delta
// leaves both the site and the model unchanged.
struct gaussian_site {
    double eta=0.,tau=0.;
    struct delta {
        double add_mean=0.,sub_cov=0.;
        explicit operator bool()const{return add_mean!=0.||sub_cov!=0.;}
    };
    delta project(double m,double v,int sign,double noise,double damping=1.,double tiny=1.e-5){
        const double den=1.-tau*v;
        if(!(v>1e-13&&den>1e-9))return {};
        const double vx=v/den,mx=(m-v*eta)/den;
        const double noisy=vx+noise*noise,sd=std::sqrt(noisy);
        double x,y;
        if(sign){
            const double z=sign*mx/sd;
            double r=0.,h=0.;
            if(z< -8.){
                const double a=-z,b=1./a;
                r=a+b*(1.-b*b*(2.-10.*b*b));h=1.-b*b;
            }else if(z<7.){
                r=.39894228040143267794*std::exp(-.5*z*z)/(.5*std::erfc(-z*.7071067811865475244));
                h=std::clamp(r*(r+z),0.,.999999);
            }
            const double k=1./std::max(1.e-11,1.-vx*h/noisy);
            x=k*h/noisy; y=k*(sign*r/sd+mx*h/noisy);
        }else {
            x=1./(noise*noise);y=0.;
        }
        const double dt=damping*(x-tau),de=damping*(y-eta),w=1.+dt*v;
        if(!(w>1.e-9))return {};
        const double a=(de-dt*m)/w,b=dt/w;
        if(std::abs(a)*std::sqrt(v)<tiny&&std::abs(b)*v<tiny)return {};
        eta+=de;tau+=dt;
        return {a,b};
    }
};
}
