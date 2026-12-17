#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../library/opposite-quadrants.hpp"
namespace previous {
using namespace std;
namespace cert {constexpr int unknown=2;}
#include "reference.inc"
}
using namespace std;
using Both=ahc::OppositeQuadrants;
struct Args{double a,b,r;};
static inline Both slow(Args x) {
    return {previous::JointGain::quadrant(-x.a,-x.b,x.r),previous::JointGain::quadrant(x.a,x.b,x.r)};
}
static inline Both fast(Args x) {return Both::both(x.a,x.b,x.r);}
struct Stat{long long full=0, unequal=0;double error=0.;};
static Stat checked;
void check(Args x){
    auto L=slow(x),R=fast(x);
    auto equal=[](double a,double b){
        assert(std::isfinite(a)&&std::isfinite(b));
        ++checked.full;
        checked.unequal+=bit_cast<uint64_t>(a)!=bit_cast<uint64_t>(b);
        checked.error=max(checked.error,abs(a-b));
    };
    equal(L.negative,R.negative);equal(L.positive,R.positive);
}
template<bool F> __attribute__((noinline)) double repeat(const vector<Args>& v){
    double sum=0;
    for(Args x:v){
        auto y=F?fast(x):slow(x);
        sum+=y.negative;sum+=y.positive;
    }
    return sum;
}
int main() {
    mt19937_64 rng(220462130897ULL);
    const double edge[]={-1.e3,-100.,-80.,-40.,-16.,-10.,-6.,-4.,-1.,-1.e-12,-0.,0.,1.e-12,1.,4.,6.,10.,16.,40.,80.,100.,1.e3};
    const double corr[]={-.998,-.99,-.8,-.5,-.1,-1.e-15,-0.,0.,1.e-15,.1,.5,.8,.99,.998};
    for(double a:edge)for(double b:edge)for(double r:corr)check({a,b,r});
    vector<Args> sample;
    sample.reserve(200000);
    auto random=[&](){return 2.*generate_canonical<double,53>(rng)-1.;};
    for(int i=0;i<300000;++i){
        const double a=(i<200000?5.:200.)*random(),b=(i<200000?5.:200.)*random(),r=.998*random();
        check({a,b,r});check({a,a*r,r});check({r*b,b,r});
        if(i<200000)sample.push_back({a,b,r});
    }
    cout<<"moments="<<checked.full<<" unequal="<<checked.unequal<<" max_abs="<<setprecision(16)<<checked.error<<'\n';
    assert(!checked.unequal);
    vector<double> ratios;
    cout<<setprecision(8);
    for(int i=0;i<13;++i){
        rotate(sample.begin(),sample.begin()+17,sample.end());
        double sums[2]{},cpu[2]{};
        for(int j=0;j<2;++j){
            int k=(i+j)&1;
            auto start=clock();
            sums[k]=k?repeat<true>(sample):repeat<false>(sample);
            cpu[k]=double(clock()-start)/CLOCKS_PER_SEC;
        }
        assert(sums[0]==sums[1]);
        if(i==0)continue;
        ratios.push_back(cpu[0]/cpu[1]);
        cout<<i<<' '<<cpu[0]<<' '<<cpu[1]<<' '<<cpu[0]/cpu[1]<<' '<<sums[0]<<'\n';
    }
    sort(ratios.begin(),ratios.end());
    cout<<"speed_median="<<(ratios[5]+ratios[6])/2<<" min="<<ratios.front()<<" max="<<ratios.back()<<'\n';
}
