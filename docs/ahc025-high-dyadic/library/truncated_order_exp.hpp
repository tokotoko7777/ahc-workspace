#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <vector>

namespace ahc {
// Ascending order statistics of n independent Exp(1) observations,
// conditioned on each observation being <= cap. No measured weights.
// M and covariance use the exact spacing identities; numeric quadrature
// approximates just two scalar integrals per exponential rate.
struct truncated_order_exp {
    int n=0;
    std::vector<double> mean;
    std::vector<std::vector<double>> covariance;
    truncated_order_exp(int size,double cap):n(size),mean(n),covariance(n,std::vector<double>(n)) {
        assert(n>0&&n<=10000&&cap>0.&&cap<=64.);
        static constexpr std::array<double,8> x{
            .0950125098376374401853,.2816035507792589132305,.4580167776572273863424,
            .6178762444026437484467,.7554044083550030338951,.8656312023878317438805,
            .944575023073232576078,.989400934991649932596};
        static constexpr std::array<double,8> w{
            .1894506104550684962854,.1826034150449235888668,.1691565193950025381893,
            .1495959888165767320815,.1246289712555338720525,.0951585116824927848099,
            .0622535239386478928628,.0271524594117540948518};
        std::vector<double> u(n+1),diag(n+1);
        const double logZ=std::log(-std::expm1(-cap));
        const double first=std::min(cap,4./n*std::min(1.,cap));
        for(double a=0.,b=first;a<cap;a=b,b=std::min(cap,2.*b)){
            const double scale=.5*(b-a),center=.5*(a+b);
            for(int k=0;k<8;++k)for(int sign:{-1,+1}){
                const double t=center+sign*scale*x[k];
                const double ratio=std::exp(n*(std::log(-std::expm1(t-cap))-logZ));
                const double y=std::exp(-t);
                double p=w[k]*scale*ratio;
                for(int i=1;i<=n;++i){
                    p*=y;
                    u[i]+=p;diag[i]+=2.*t*p;
                }
            }
        }
        for(int i=0;i<n;++i){
            const int a=n-i;
            mean[i]=u[a]+(i?mean[i-1]:0.);
            for(int j=0;j<=i;++j){
                const int b=n-j;
                double t=a==b?diag[a]:(u[a]-u[b])/(b-a);
                t-=u[a]*u[b];
                if(i)t+=covariance[i-1][j];
                if(j)t+=covariance[i][j-1]-covariance[i-1][j-1];
                covariance[i][j]=covariance[j][i]=t;
            }
        }
    }
    // Within a bucket, average over all (unknown) permutations. A known
    // equality bucket is modelled the same way; ties are very rare and
    // no ordering fact is ever inferred from these moments.
    template<class Means,class Matrix>
    void copy_buckets(const std::vector<std::vector<int>>& order,Means& m,Matrix& c)const {
        int l=0;
        for(auto& a:order){
            const int na=a.size();
            assert(na>0&&l+na<=n);
            double avg=0.;
            for(int i=l;i<l+na;++i){
                avg+=mean[i];
            }
            for(int i:a)m[i]=avg/na;
            l+=na;
        }
        assert(l==n);
        l=0;
        for(auto& a:order){
            const int na=a.size();
            int r=0;
            for(auto& b:order){
                int nb=b.size();double off=0.,on=0.;
                for(int i=l;i<l+na;++i)for(int j=r;j<r+nb;++j){
                    const double z=covariance[i][j]+(mean[i]-m[a[0]])*(mean[j]-m[b[0]]);
                    (i==j?on:off)+=z;
                }
                on/=na;off/=std::max(1,na*nb-(l==r?na:0));
                for(int i:a)for(int j:b)c[i][j]=i==j?on:off;
                r+=nb;
            }
            l+=na;
        }
    }
};
// Remove common scale to first order. F(x)=x*sum(mu)/sum(x); the Jacobian
// I-mu 1^T/sum(mu) is a projection. This is not the exact conditional law
// when observations are truncated, only an approximation to a ratio model.
template<class Means,class Matrix>
void remove_scale(int n,const Means& m,Matrix& C) {
    std::vector<double> s(n);
    double t=0.,z=0.;
    for(int i=0;i<n;++i){
        t+=m[i];
        for(int j=0;j<n;++j)s[i]+=C[i][j];
        z+=s[i];
    }
    assert(t>0.);
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)
        C[i][j]+=(m[i]*m[j]*(z/t)-s[i]*m[j]-s[j]*m[i])/t;
}
} // namespace ahc
