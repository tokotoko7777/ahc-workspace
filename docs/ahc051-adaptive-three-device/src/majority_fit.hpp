#pragma once
// Independent three-vote reconvergence fitting. Project:
// https://github.com/tokotoko7777/ahc-workspace
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>
namespace reconvergent_vote {
static constexpr int Max=20;
using Vec=std::array<double,Max>;
using Choice=std::array<int,4>;
constexpr double tol=1e-13;
struct Fit {
    Choice sel{};
    double value=-std::numeric_limits<double>::infinity();
    int pairs=0, pruned=0, tested=0;
    bool complete=false;
};
inline double polynomial(double a,double b,double c,double d){
    return a*(b+(1-b)*d)+(1-a)*c*d;
}
inline double evaluate(std::span<const Vec> p,int n,const Vec& w,const Choice& s){
    double out=0;
    for(int j=0;j<n;++j){
        double q[4];
        for(int i=0;i<4;++i){double v=p[s[i]/2][j];q[i]=(s[i]&1)?1-v:v;}
        out+=w[j]*polynomial(q[0],q[1],q[2],q[3]);
    }
    return out;
}
struct Rows {
    std::span<const Vec> p;
    int n;
    std::vector<Vec> r;
    Vec maxr{};
    explicit Rows(std::span<const Vec> p_,int n_):p(p_),n(n_),r(p.size()){
        assert(n>=1&&n<=Max&&!p.empty());
        for(int i=0;i<int(p.size());++i)
            for(int j=0;j<n;++j){
                assert(p[i][j]>=0&&p[i][j]<=1);
                r[i][j]=p[i][j]-.5;maxr[j]=std::max(maxr[j],std::abs(r[i][j]));
            }
    }
    double prob(int x,int j)const{return (x&1)?1-p[x/2][j]:p[x/2][j];}
    double score(const Vec& w,const Choice& s)const{return evaluate(p,n,w,s);}
    Fit homogeneous(const Vec& w)const{
        Fit out;
        for(int t=0;t<2*int(p.size());++t){
            double v=0;
            for(int j=0;j<n;++j){const double q=prob(t,j);v+=w[j]*q*q*(3-2*q);}
            if(v>out.value){out.sel.fill(t);out.value=v;}
        }
        out.value=score(w,out.sel);out.complete=true;
        return out;
    }
    Fit coordinate(const Vec& w,Fit out,int sweeps=4)const{
        for(int round=0;round<sweeps;++round){
            bool touched=false;
            for(int l=3;l>=0;--l){
                Vec g{};
                for(int j=0;j<n;++j) {
                    const double a=prob(out.sel[0],j),b=prob(out.sel[1],j),
                                 c=prob(out.sel[2],j),d=prob(out.sel[3],j);
                    const double slopes[]={b+(1-b)*d-c*d,a*(1-d),(1-a)*d,a*(1-b)+(1-a)*c};
                    g[j]=w[j]*slopes[l];
                }
                double best=-1.;int type=-1;
                for(int i=0;i<int(r.size());++i){
                    double v=0;
                    for(int j=0;j<n;++j)v+=r[i][j]*g[j];
                    if(std::abs(v)>best){best=std::abs(v);type=2*i+(v<0);}
                }
                Choice z=out.sel;z[l]=type;
                const double value=score(w,z);
                if(value>out.value+tol){out.value=value;out.sel=z;touched=true;}
            }
            if(!touched)break;
        }
        return out;
    }
    template<class Stop>
    Fit exact(const Vec& w,Fit lower,Stop stop)const{
        Fit ans=lower;ans.complete=false;ans.pairs=ans.pruned=ans.tested=0;
        double total=0,scale=0;
        for(int j=0;j<n;++j){total+=w[j];scale+=std::abs(w[j]);}
        const double margin=tol*(1+scale);
        // q0 and q3 may be swapped, with q1 and q2 swapped as well.
        // Complementing q0 and q3 together swaps the two leaf objectives
        // and changes base b to sum(w)-b. Both orbits covered by s below.
        for(int a=0;a<int(r.size());++a)for(int d=a;d<int(r.size());++d)for(int s:{0,1}){
            if((ans.pairs&31)==0&&stop())return ans;
            ++ans.pairs;
            Vec x{},y{};double base=0,upper=0;
            for(int j=0;j<n;++j){
                const double q0=p[a][j],q3=s?1-p[d][j]:p[d][j];
                base+=.5*w[j]*(q0+q3);
                x[j]=w[j]*q0*(1-q3);
                y[j]=w[j]*(1-q0)*q3;
                upper+=maxr[j]*(std::abs(x[j])+std::abs(y[j]));
            }
            const bool flip=total-base>base;
            if(flip)base=total-base;
            if(base+upper<ans.value-margin){++ans.pruned;continue;}
            ++ans.tested;
            double bv=-1.,cv=-1.;int b=-1,c=-1;
            for(int i=0;i<int(r.size());++i){
                double u=0,v=0;
                for(int j=0;j<n;++j){u+=r[i][j]*x[j];v+=r[i][j]*y[j];}
                if(std::abs(u)>bv){bv=std::abs(u);b=2*i+(u<0);}
                if(std::abs(v)>cv){cv=std::abs(v);c=2*i+(v<0);}
            }
            assert(b>=0&&c>=0);
            const Choice candidate={2*a+flip,flip?c:b,flip?b:c,2*d+(s^flip)};
            if(base+bv+cv<ans.value-margin)continue;
            const double v=score(w,candidate);
            assert(std::abs((base+bv+cv)-v)<3*margin);
            if(v>ans.value){ans.value=v;ans.sel=candidate;}
        }
        ans.complete=true;
        return ans;
    }


    template<class Stop>
    Fit exact_fast(const Vec& w,Fit lower,Stop stop)const{
        Fit ans=lower;ans.complete=false;ans.pairs=ans.pruned=ans.tested=0;
        const int K=r.size();
        double total=0,scale=0,weight_sum=0;
        Vec weight{};
        std::vector<double> signed_sum(K);
        for(int j=0;j<n;++j){
            total+=w[j];scale+=std::abs(w[j]);
            weight[j]=std::abs(w[j])*maxr[j];weight_sum+=weight[j];
        }
        for(int a=0;a<K;++a)for(int j=0;j<n;++j)signed_sum[a]+=w[j]*r[a][j];
        const double margin=tol*(1+scale);
        for(int a=0;a<K;++a){
            Vec wr{};for(int j=0;j<n;++j)wr[j]=weight[j]*r[a][j];
            for(int d=a;d<K;++d){
                // The leaf upper bounds share a weighted Gram entry.
                double gram=0;
                for(int j=0;j<n;++j)gram+=wr[j]*r[d][j];
                for(int s:{0,1}){
                    if((ans.pairs&31)==0&&stop())return ans;
                    ++ans.pairs;
                    const int sign=s?-1:1;
                    const double bound=.5*(total+std::abs(signed_sum[a]+sign*signed_sum[d])+weight_sum)-2*sign*gram;
                    if(bound<ans.value-margin){++ans.pruned;continue;}
                    ++ans.tested;
                    // Restore the same order/arithmetic only for live pairs.
                    Vec x{},y{};double base=0.;
                    for(int j=0;j<n;++j){
                        const double q0=p[a][j],q3=s?1-p[d][j]:p[d][j];
                        base+=.5*w[j]*(q0+q3);
                        x[j]=w[j]*q0*(1-q3);y[j]=w[j]*(1-q0)*q3;
                    }
                    const bool flip=total-base>base;
                    if(flip)base=total-base;
                    double bv=-1.,cv=-1.;int b=-1,c=-1;
                    for(int i=0;i<K;++i){
                        double u=0,v=0;
                        for(int j=0;j<n;++j){u+=r[i][j]*x[j];v+=r[i][j]*y[j];}
                        if(std::abs(u)>bv){bv=std::abs(u);b=2*i+(u<0);}
                        if(std::abs(v)>cv){cv=std::abs(v);c=2*i+(v<0);}
                    }
                    assert(b>=0&&c>=0);
                    const Choice candidate={2*a+flip,flip?c:b,flip?b:c,2*d+(s^flip)};
                    if(base+bv+cv<ans.value-margin)continue;
                    const double v=score(w,candidate);
                    assert(std::abs((base+bv+cv)-v)<3*margin);
                    if(v>ans.value){ans.value=v;ans.sel=candidate;}
                }
            }
        }
        ans.complete=true;
        return ans;
    }
};
}
