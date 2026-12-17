#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include "../library/gaussian_site.hpp"
#include "../library/positive_hinge.hpp"
using namespace std;
int main() {
    using ahc::gaussian_site;
    using ahc::positive_hinge;
    mt19937 rng(57423);
    auto uniform=[&](double a,double b){return a+(b-a)*generate_canonical<double,32>(rng);};
    double err=0.,tail=0.;
    int count=0,ncap=0;
    // Projection of a single site vs direct moments of the truncated normal.
    for(int i=0;i<36000;++i) {
        double v=exp(uniform(-5.,3.)), sd=sqrt(v);
        double noise=exp(uniform(-4.,0.)),m=sd*uniform(-4.,4.);
        int sign=i%3-1;double r=hypot(sd,noise);
        double z=sign*m/r;
        double a=positive_hinge::pdf(z)/positive_hinge::cdf(z);
        gaussian_site s;
        auto upd=s.project(m,v,sign,noise,1.,0.);
        double mean=m+v*upd.add_mean,var=v-v*v*upd.sub_cov;
        double e=sign?m+sign*a*v/r:m*noise*noise/(r*r);
        double f=sign?v-v*v*a*(a+z)/(r*r):v*noise*noise/(r*r);
        assert(abs(e-mean)<1e-8&&abs(f-var)<1e-8&&var>0.);
        err=max({err,abs(e-mean),abs(f-var)});++count;
    }
    // Dense recomputation check: posterior precision is the identity plus
    // a sum of weighted rank-one sites, in any replacement order.
    constexpr int n=7,M=31;
    using Vec=array<double,n>;
    for(int trial=0;trial<220;++trial){
        array<Vec,M> dir{};array<int,M> signs{};
        array<gaussian_site,M> sites{};
        Vec prior{},m{};array<Vec,n>C{};
        for(int j=0;j<n;++j){prior[j]=m[j]=uniform(-.25,.25);C[j][j]=1.;}
        for(int k=0;k<M;++k){
            for(auto& x:dir[k])x=int(rng()%3)-1;
            dir[k][k%n]=1.;
            signs[k]=uniform(-1.,1.)>0.?1:-1;
        }
        for(int it=0;it<225;++it){
            int k=rng()%M; Vec u{};double v=0.,mu=0.;
            for(int i=0;i<n;++i){
                for(int j=0;j<n;++j)u[i]+=C[i][j]*dir[k][j];
                v+=dir[k][i]*u[i];mu+=dir[k][i]*m[i];
            }
            auto delta=sites[k].project(mu,v,signs[k],.1,.72);
            for(int i=0;i<n;++i){
                m[i]+=delta.add_mean*u[i];
                for(int j=0;j<n;++j)C[i][j]-=delta.sub_cov*u[i]*u[j];
            }
            // Independent precision reconstruction and Gauss-Jordan inversion.
            array<array<double,2*n+1>,n> Q{};
            for(int i=0;i<n;++i){
                Q[i][n+i]=Q[i][i]=1.;Q[i][2*n]=prior[i];
                for(int j=0;j<M;++j) {
                    Q[i][2*n]+=sites[j].eta*dir[j][i];
                    for(int h=0;h<n;++h)Q[i][h]+=sites[j].tau*dir[j][i]*dir[j][h];
                }
            }
            for(int i=0;i<n;++i) {
                double r=Q[i][i];assert(r>0.);
                for(auto& x:Q[i])x/=r;
                for(int j=0;j<n;++j)if(j!=i){
                    double t=Q[j][i];
                    for(int h=0;h<=2*n;++h)Q[j][h]-=t*Q[i][h];
                }
            }
            for(int i=0;i<n;++i){
                err=max(err,abs(Q[i][2*n]-m[i]));
                for(int j=0;j<n;++j)err=max(err,abs(Q[i][n+j]-C[i][j]));
            }
            assert(err<1.e-8);++count;
        }
    }
    // For a joint Gaussian pair, conditional T=slope*G+offset+tau*Z.
    // Independently integrate the truncated T moment over G by quadrature.
    for(int it=0;it<3200;++it) {
        double gm=uniform(-3.,3.),sd=exp(uniform(-2.,1.)),tm=uniform(-5.,5.);
        double slope=uniform(-3.,3.),tau=exp(uniform(-3.,2.));
        positive_hinge h;h.reset(gm,sd);
        for(int sign:{-1,1}){
            double mean=0.,b2=0.,b3=0.;
            constexpr int steps=1024;
            for(int i=0;i<steps;++i){
                double z=-8.+(16.*i+8.)/steps,dz=16./steps*positive_hinge::pdf(z);
                double g=sign*(gm+z*sd);if(g<=0.)continue;
                double u=sign*(tm+slope*sd*z);
                double a=-u/tau,b=(g-u)/tau;
                double p=positive_hinge::cdf(b)-positive_hinge::cdf(a);
                double v=(u*(g-u)-tau*tau)*p+tau*((g-u)*positive_hinge::pdf(a)+u*positive_hinge::pdf(b));
                mean+=v*dz;b2+=g*g*dz/4.;b3+=g*g*g*dz*positive_hinge::pdf(0.)/6.;
            }
            auto c=h.side[sign>0];double bound=h.cap(sign>0,tau);
            tail=max({tail,abs(b2-c.quad),abs(b3-c.density)});
            assert(abs(b2-c.quad)<1.e-5&&abs(b3-c.density)<1.e-5);
            assert(mean<=bound+1.e-5);++ncap;
        }
    }
    printf("Gaussian checks: %d max error %.12g; hinge checks %d max quadrature error %.12g\n",count,err,ncap,tail);
}
