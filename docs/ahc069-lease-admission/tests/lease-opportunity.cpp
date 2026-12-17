#pragma GCC optimize("O3")
#include "../library/lease-opportunity.hpp"
#include <iostream>
#include <random>
int main(){
    using namespace lease_opportunity;
    std::mt19937 gen(69244157);
    for(int z=0;z<750;++z){
        const int h=10+gen()%180,b=40+gen()%220,a=1+gen()%75;
        const double theta=10+gen()%200,mean=1+gen()%30,rate=.0005*(1+gen()%100);
        std::vector<Lease> active;
        for(int i=0;i<15;++i)active.push_back({1+int(gen()%240),1+int(gen()%24)});
        std::vector<Past> past;
        for(int i=0;i<25;++i)past.push_back({1+int(gen()%180),1+int(gen()%30),.1*(gen()%30)});
        const double cutoff=.1*(gen()%35);
        const auto x=old_proxy_exact(a,h,b,active,mean,theta,rate);
        const auto y=empirical_displacement(a,h,b,active,past,rate,cutoff);
        double p=0,q=0;
        // One hundred midpoint quadrature sub-slices per integer-cell interval.
        const int d=100*h;
        for(int j=0;j<d;++j){
            const double t=(j+.5)*h/d;
            int known=0;for(auto g:active)if(g.duration>t)known+=g.area;
            const double demand=-.84*rate*mean*theta*std::expm1(-t/theta);
            p+=std::clamp(((a+known+demand)/b-.68)/.51,0.,1.4);
            double draw=0;for(auto g:past)if(g.density>=cutoff)draw+=g.area*std::min(t,double(g.duration));
            draw*=.84*rate/past.size();
            q+=std::clamp((known+a+draw-.86*b)/a,0.,1.);
        }
        assert(std::abs(x-p/d)<1e-6&&std::abs(y-q/d)<1e-6);
    }
    std::cout<<"750 fixed exact-release and empirical opportunity integrals agree with fine independent quadrature\n";
}
