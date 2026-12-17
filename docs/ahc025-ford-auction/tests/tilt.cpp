#pragma GCC optimize("O3")
#include "../library/positive-tilt.hpp"
#include <cassert>
#include <iostream>
#include <vector>
#include <cmath>
int main() {
    using T=ahc::positive_tilt;
    // Integrate with an unrelated composite Simpson rule, in a coordinate
    // rescaled to the exponential tail for large negative h.
    double worst=0.,recover=0.,check=0.;
    int tested=0,total=0;
    for(double z:{-1e5,-100.,-30.,-16.,-8.,-5.,-4.01,-4.,-3.9,-3.,-1.,0.,1.,3.,7.,10.,15.}) {
        auto m=T::unit(z);
        const int n=32768;
        long double scale=z<0?1.L/(1-z):1,mode=std::max(0.,z);
        long double stop=z<0?42.:z+11;
        long double t=0.,u=0.,v=0.;
        for(int i=0;i<=n;++i){
            const long double x=(stop*i/n)*scale,h=x*z-.5L*x*x-.5L*mode*mode;
            const long double p=exp(h)*((i==0||i==n)?1:(i%2?4:2));
            t+=p;u+=p*x;v+=p*x*x;
        }
        worst=std::max({worst,double(fabs(m.mean/(u/t)-1)),double(fabs(m.var/(v/t-u*u/t/t)-1))});
        assert(worst<1.e-8);
        for(double factor:{.0001,.01,1.,1e2}){
            ++tested;
            double mean=m.mean*factor,var=m.var*factor*factor;
            const auto p=T::fit(mean,var);assert(p);
            const auto q=T::project(p->h,p->k);assert(q);
            recover=std::max({recover,fabs(q->mean/mean-1),fabs(q->var/var-1)});
            assert(recover<5.e-9);
            T site;assert(site.reset(mean,var));
            assert(!site.next(mean,var));
            for(int step=0;step<4;++step) {
                if(var<1.e-12)continue;
                const double obs=(step%2?1.5:.6)*mean,noise=var*(1+step);
                const double precision=1/var+1/noise;
                const double mm=(mean/var+obs/noise)/precision,vv=1./precision;
                T exact;assert(exact.reset(mean,var));
                const auto d=exact.next(mm,vv,1.,0.);
                const auto gold=T::project(p->h+obs/noise,p->k+1./noise);assert(gold);
                const double dx=mm+d.mean*vv,dy=vv-d.cov*vv*vv;
                check=std::max({check,fabs(dx/gold->mean-1),fabs(dy/gold->var-1)});
                assert(check<5.e-8);++total;
            }
        }
    }
    std::cout<<"PASS shapes="<<tested<<" updates="<<total<<" quadrature="<<worst<<" fit="<<recover<<" posterior="<<check<<"\n";
}
