#include <bits/stdc++.h>
using namespace std;
namespace cert { constexpr int unknown=2; }
inline double gini(double mu,double var){
    const double a=abs(mu);
    if(var<=1.e-10)return a;
    const double sd=sqrt(var),x=a/sd;
    if(x>=7.)return a;
    constexpr int R=256,K=7*R;
    static const auto grid=[] {
        array<double,K+1> y{};
        for(int i=0;i<=K;++i){
            const double t=double(i)/R;
            y[i]=.79788456080286535588*exp(-.5*t*t)+t*erf(t*.70710678118654752440);
        }
        return y;
    }();
    const double z=x*R;const int i=int(z);
    return sd*(grid[i]+(z-i)*(grid[i+1]-grid[i]));
}

struct JointGain {
    static double phi(double z){return .39894228040143267794*exp(-.5*z*z);}
    static double Phi(double z){return .5*erfc(-z*.7071067811865475244);}
    static double bivariate(double a,double b,double r){
        constexpr double roots[5]{-.9061798459386640,-.5384693101056831,0.,.5384693101056831,.9061798459386640};
        constexpr double weights[5]{.2369268850561891,.4786286704993665,.5688888888888889,.4786286704993665,.2369268850561891};
        const double ang=.5*asin(r),ab=a*b,aa=a*a+b*b;
        double z=0.;
        for(int i=0;i<5;++i){
            const double sn=sin(ang*(1+roots[i]));
            z+=weights[i]*exp(-.5*max(0.,aa-2*ab*sn)/(1-sn*sn));
        }
        return clamp(Phi(a)*Phi(b)+z*ang*.15915494309189533577,0.,min(Phi(a),Phi(b)));
    }
    static double quadrant(double a,double b,double r){
        const double c=sqrt(1-r*r);
        const double hb=(b-r*a)/c,ha=(a-r*b)/c;
        const double ap=phi(a);
        return max(0.,(a*b+r)*bivariate(a,b,r)+b*ap*Phi(hb)+a*phi(b)*Phi(ha)+c*ap*phi(hb));
    }
    static double value(double mt,double mc,double st,double sc,double rc,int s,int t,int prior,double* pos=nullptr){
        const double r=clamp(rc,-.998,.998);
        const double ma=mt/st,mb=mc/sc;
        double v=0.;
        if(pos)*pos=0.;
        for(int p:{1,-1}){
            if(prior!=cert::unknown&&prior!=p||s!=cert::unknown&&s!=p||t!=cert::unknown&&t!=p)continue;
            double z=quadrant(p*ma,p*mb,r);
            if(s==p)z/=max(.01,Phi(p*ma));
            if(t==p)z/=max(.01,Phi(p*mb));
            v+=z;if(p>0&&pos)*pos=z*st*sc;
        }
        return v*st*sc;
    }
};
struct OldGain {
    static double phi(double z){return .39894228040143267794*exp(-.5*z*z);}
    static double Phi(double z){return .5*erfc(-z*.7071067811865475244);}
    static double bivariate(double a,double b,double r){
        constexpr double roots[5]{-.9061798459386640,-.5384693101056831,0.,.5384693101056831,.9061798459386640};
        constexpr double weights[5]{.2369268850561891,.4786286704993665,.5688888888888889,.4786286704993665,.2369268850561891};
        const double ang=.5*asin(r),ab=a*b,aa=a*a+b*b;
        double z=0.;
        for(int i=0;i<5;++i){
            const double sn=sin(ang*(1+roots[i]));
            z+=weights[i]*exp(-.5*max(0.,aa-2*ab*sn)/(1-sn*sn));
        }
        return clamp(Phi(a)*Phi(b)+z*ang*.15915494309189533577,0.,min(Phi(a),Phi(b)));
    }
    static double quadrant(double a,double b,double r){
        const double c=sqrt(1-r*r);
        const double hb=(b-r*a)/c,ha=(a-r*b)/c;
        const double ap=phi(a);
        return max(0.,(a*b+r)*bivariate(a,b,r)+b*ap*Phi(hb)+a*phi(b)*Phi(ha)+c*ap*phi(hb));
    }
    static double value(double mt,double mc,double st,double sc,double rc,int s,int t,int prior){
        const double r=clamp(rc,-.998,.998);
        const double ma=mt/st,mb=mc/sc;
        double v=0.;
        for(int p:{1,-1}){
            if(prior!=cert::unknown&&prior!=p||s!=cert::unknown&&s!=p||t!=cert::unknown&&t!=p)continue;
            double z=quadrant(p*ma,p*mb,r);
            if(s==p)z/=max(.01,Phi(p*ma));
            if(t==p)z/=max(.01,Phi(p*mb));
            v+=z;
        }
        return v*st*sc;
    }
};
int main(){
 mt19937 rng(54380141);
 auto x=[&]{return (double(rng())+.5)/4294967296.;};
 int same=0,g=0;
 for(int it=0;it<89000;++it){
   const double ma=(x()-.5)*5., mb=(x()-.5)*5.,st=.03+x()*3.,sc=.03+x()*3.,rho=(2*x()-1.)*.999;
   const int opts[]={-1,0,1,2};
   const int s=opts[rng()%4],t=opts[rng()%4],p=opts[rng()%4];
   double plus=0.;
   const double z=JointGain::value(ma,mb,st,sc,rho,s,t,p,&plus);
   assert(z==OldGain::value(ma,mb,st,sc,rho,s,t,p));
   assert((p==2||p==1?OldGain::value(ma,mb,st,sc,rho,s,t,1):0.)==plus);
   ++same;
   const double q=abs(ma)/st;
   const double exact=st*(.79788456080286535588*exp(-.5*q*q)+q*erf(q*.70710678118654752440));
   assert(abs(gini(ma,st*st)-exact)<1.55e-6*st);
   ++g;
 }
 cout<<same<<" IEEE sign splits; "<<g<<" folded Gaussian bounds\n";
}
