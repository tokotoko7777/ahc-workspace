#pragma GCC optimize("O3")
#include <array>
#include <cassert>
#include <iomanip>
#include <iostream>
#include <random>
#include "probe_value.hpp"

double midpoint(const std::array<probe_value::Component,2>& c, double p, bool update) {
    const double sign=(p*c[0].gap+(1.-p)*c[1].gap>=0.)?1.:-1.;
    const std::array sd{std::sqrt(c[0].var),std::sqrt(c[1].var)};
    const double lo=std::min(c[0].mean-8*sd[0],c[1].mean-8*sd[1]);
    const double hi=std::max(c[0].mean+8*sd[0],c[1].mean+8*sd[1]);
    const double dx=(hi-lo)/262144.;
    double out=0.;
    for(int i=0;i<262144;++i) {
        const double y=lo+(i+.5)*dx;
        const double a=probe_value::phi((y-c[0].mean)/sd[0])/sd[0];
        const double b=probe_value::phi((y-c[1].mean)/sd[1])/sd[1];
        const double r0=probe_value::gap(c[0],y),r1=probe_value::gap(c[1],y);
        const double w=update ? p*std::sqrt(a)/(p*std::sqrt(a)+(1.-p)*std::sqrt(b)) : p;
        if(sign*(w*r0+(1.-w)*r1)<0.)out-=sign*dx*(p*a*r0+(1.-p)*b*r1);
    }
    return out;
}
int main() {
    using namespace probe_value;
    {
        std::array<Component,2> no{{{0,1,1,0},{0,1,-1,0}}};
        std::array<Component,2> yes{{{0,1,1,0},{4,1,-1,0}}};
        assert(score(no,.55).fixed==0&&score(no,.55).tempered==0);
        auto v=score(yes,.55);
        assert(v.fixed==0&&v.tempered>.40);
        std::cout<<"pure discrimination fixture: fixed "<<v.fixed<<", tempered "<<v.tempered<<'\n';
    }
    {
        std::array<Component,2> same{{{1,4,.22,-2},{1,4,-.1,2.7}}};
        auto ans=score(same,.72);
        assert(std::abs(ans.fixed-ans.tempered)<1e-8);
    }
    std::mt19937 rng(327166235);
    auto uniform=[&](double lo,double hi){return lo+(hi-lo)*std::generate_canonical<double,32>(rng);};
    double mx0=0,mx1=0;
    for(int i=0;i<200;++i) {
        std::array<Component,2> c;
        for(auto& m:c)m={uniform(70,150),uniform(15,1000),uniform(-7,7),uniform(-30,30)};
        const double p=uniform(.1,.9);
        auto ans=score(c,p);
        const double e0=std::abs(ans.fixed-midpoint(c,p,false));
        const double e1=std::abs(ans.tempered-midpoint(c,p,true));
        mx0=std::max(mx0,e0);mx1=std::max(mx1,e1);
        if(e0>2e-4||e1>2e-4) {
            std::cerr<<i<<" midpoint check failed "<<e0<<' '<<e1<<'\n';return 1;
        }
        auto swapped=score({c[1],c[0]},1.-p);
        if(std::abs(swapped.fixed-ans.fixed)>1e-6||std::abs(swapped.tempered-ans.tempered)>1e-6)return 2;
    }
    std::cout<<std::setprecision(8)<<"dense reference: 200, fixed max error "<<mx0<<", tempered "<<mx1<<'\n';
}
