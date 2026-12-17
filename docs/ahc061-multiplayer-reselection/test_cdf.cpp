#define AHC061_DIFFERENTIAL
#include "v1.cpp"
#include <random>
#include <iomanip>
using namespace std;

void edge_cases(){
    using ahc::cdf_residual;
    array<double,5> w{0,.25,0,.75,0};
    for(double u:{-.1,0.,nextafter(.25,0.),.25,nextafter(.25,1.),.9,1.,1.1}){
        auto r=cdf_residual(w,u);
        assert(r.index==(u<.25?1:3));
        assert(r.residual>=0.&&r.residual<1.);
        if(u==.25||u<=0)assert(r.residual==0.);
    }
    for(array<double,3> bad:{array{0.,0.,0.},array{1.,-1.,1.},array{0.,numeric_limits<double>::infinity(),0.},array{0.,numeric_limits<double>::quiet_NaN(),1.}})
        assert(cdf_residual(bad,.2).index==bad.size());
    assert(cdf_residual(w,numeric_limits<double>::quiet_NaN()).index==w.size());
    assert(cdf_residual(w,numeric_limits<double>::infinity()).index==w.size());
    assert(cdf_residual({},.01).index==0);
    assert(cdf_residual(array{1e-280,2e-280,0.},1.).index==1);
    assert(cdf_residual(array{1.,1.,1.,0.},nextafter(1.,0.)).index==2);
    assert(cdf_residual(array{1.,1.,1.,0.},1./3.).index==1);
    assert(cdf_residual(array{1.,1.,1.,0.},2./3.).index==2);
    assert(cdf_residual(array{0.,1.,0.},1.).index==1);
}
// Independent normalized CDF. No subtract-while loop; no production helper.
pair<int,double> reference(span<const double> mass,long double u) {
    long double sum=0,acc=0;
    for(double x:mass)sum+=x;
    for(int i=0;i<int(mass.size());i++){
        const long double lo=acc;
        acc+=(long double)mass[i]/sum;
        if(u<acc)return {i,double((u-lo)/(acc-lo))};
    }
    abort();
}
int main(){
    edge_cases();
    Problem p;
    if(!p.init())return 3;
    p.eps_mode=1;
    long long total=0,low_old=0,low_new=0,zero_old=0,mismatch=0,delta_particle=0;
    long double theoretical=0,mean_old=0,mean_new=0,expected_low=0,squared=0;
    double mean_error=0,maxticket=0,maxres=0;
    constexpr int trials=512;
    for(int t=0;t<p.T;t++){
        for(int j=0;j<p.M;j++)p.choices[j]=p.allowed(p.s,j);
        for(int j=1;j<p.M;j++)p.forecast(j);
        Problem::RNG rng{uint32_t(0x1253abcdU+230971u*t)};
        array<array<int,48>,8> count{};
        for(int i=0;i<trials;i++){
            auto mirror=rng;
            auto sc=p.scenario(rng,1);
            for(int j=1;j<p.M;j++){
                double u=mirror.u();auto& w=p.weights[j];
                const auto [k,within]=reference(w,u);
                const auto [eps_index,residue]=reference(p.eps_post[j][k].prob,within);
                const auto d=ahc::cdf_residual(w,u);
                assert(d.index==size_t(k)&&sc.type[j]==k);
                maxres=max(maxres,abs(d.residual-within));
                double corrected=p.eps_nodes[eps_index];
                if(p.M>2) mismatch+=(corrected!=sc.noise[j]);
                ++count[j][k];
                // Preserve the pre-repair implementation for diagnosis.
                int oldk=0;
                while(oldk<p.profiles-1&&(u-=w[oldk])>0)++oldk;
                delta_particle+=oldk!=k;
                zero_old+=u<=0;
                const double z=p.eps_pick(j,oldk,u/max(1e-300,w[oldk]));
                mean_old+=z;
                mean_new+=corrected;
                low_old+=z==p.eps_nodes[0];
                low_new+=eps_index==0;
                ++total;
            }
        }
        for(int j=1;j<p.M;j++){
            for(int k=0;k<p.profiles;k++){
                const auto& e=p.eps_post[j][k];
                const double mass=p.weights[j][k];
                theoretical+=trials*mass*e.mean;
                expected_low+=trials*mass*e.prob[0]/e.sum;
                const double err=double(count[j][k])/trials-mass;
                maxticket=max(maxticket,abs(err));
                squared+=err*err;
            }
        }
        std::array<int,8> req{};
        for(int j=0;j<p.M;j++) {assert(cin>>req[j]);if(j)p.observe(j,req[j]);}
        p.s=p.simulate(p.s,req);
    }
    assert(mismatch==0&&delta_particle==0);
    cout<<setprecision(15)<<p.M<<' '<<p.U<<' '<<total<<' '<<zero_old<<' '<<low_old<<' '<<low_new<<' '<<expected_low<<' '<<mean_old<<' '<<mean_new<<' '<<theoretical<<' '<<maxticket<<' '<<squared<<' '<<maxres<<' '<<mismatch<<' '<<delta_particle<<'\n';
}
