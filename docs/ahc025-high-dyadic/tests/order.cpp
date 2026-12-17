#pragma GCC optimize("O3")
#include "../library/truncated_order_exp.hpp"
#include <cstdio>
#include <cassert>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
int main(){
    using namespace std;
    mt19937 rng(184300771);
    double err=0.,span=0.,glitch=0.;int cases=0,comparisons=0;
    for(int n=30;n<=100;++n)for(int d=2;d<=n/4;++d) {
        const double t=double(n)/d, z=expm1(t),m=1.-t/z;
        ahc::truncated_order_exp a(n,t);
        double mu=0.,second=0.,total=0.;++cases;
        for(int i=0;i<n;++i){
            mu+=a.mean[i];second+=a.mean[i]*a.mean[i]+a.covariance[i][i];
            if(i)assert(a.mean[i-1]<a.mean[i]);
            for(int j=0;j<n;++j)total+=a.covariance[i][j];
        }
        err=max({err,abs(mu-n*m),abs(second-n*(2.-t*(t+2.)/z)),abs(total-n*(1.-t*t*(z+1)/(z*z)))});
        assert(err<1.e-7);
        auto g=a.covariance;
        for(int i=0;i<n;++i)for(int j=0;j<=i;++j){
            double x=g[i][j];
            for(int k=0;k<j;++k)x-=g[i][k]*g[j][k];
            if(i==j){assert(x>0.);g[i][j]=sqrt(x);}
            else g[i][j]=x/g[j][j];
        }
        vector<vector<int>> b;
        for(int i=0;i<n;++i){
            if(!i||rng()%2)b.push_back({});
            b.back().push_back(i);
        }
        vector<double> v(n);a.copy_buckets(b,v,g);
        double h=0.;
        for(int i=0;i<n;++i)for(int j=0;j<n;++j)h+=g[i][j];
        err=max(err,abs(h-total));assert(err<1.e-7);
        ahc::remove_scale(n,v,g);
        for(auto& row:g)glitch=max(glitch,abs(accumulate(row.begin(),row.end(),0.)));
        assert(glitch<1.e-8);
    }
    // Independent recurrence: untruncated rate spacings have known moments.
    for(int n=2;n<=100;++n){
        ahc::truncated_order_exp a(n,52.);
        double x=0.,v=0.;
        for(int i=0;i<n;++i){
            x+=1./(n-i);v+=1./((n-i)*(n-i));
            span=max(span,abs(x-a.mean[i]));
            for(int j=i;j<n;++j){
                span=max(span,abs(v-a.covariance[i][j]));
                ++comparisons;
            }
        }
    }
    assert(span<1.e-8);
    printf("%d parameter pairs, %d independent spacing comparisons: moment error=%.12g spacing error=%.12g scale residue=%.12g\n",cases,comparisons,err,span,glitch);
}
