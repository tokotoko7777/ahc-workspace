#include <iostream>
#include "../library/positive_hinge.hpp"
#include "../library/gaussian_site.hpp"
int main(){
    // One strict-positive observation on Z~N(0,1), noise stddev 0.1.
    ahc::gaussian_site s;
    auto u=s.project(0.,1.,+1,.1);
    double mu=u.add_mean,var=1.-u.sub_cov;
    std::cout<<mu<<' '<<var<<'\n';
    // Bound for jointly normal G,T with sd(T|G)=0.7.
    ahc::positive_hinge h; h.reset(0.,1.);
    std::cout<<h.cap(true,.7)+h.cap(false,.7)<<'\n';
}
