#define AHC025_CERT_TEST
#include "candidate.cpp"
using namespace std;
using cert::Set;
using chain025::intersection;
constexpr double invsqrt2pi=.39894228040143267794;

int main(){
 mt19937 rg(332923562);
 int eq=0,across=0,non_crossing=0;
 // Exhaust all oriented partitions for small instances, checked by direct squared sums.
 for(int t=0;t<180;++t){
    int n=4+rg()%6;
    int all=(1<<n)-1;
    vector<int> w(n),s(all+1);
    for(int& x:w)x=1+int(rg()%25);
    for(int i=1;i<=all;++i)s[i]=s[i&(i-1)]+w[countr_zero(unsigned(i))];
    for(int a=1;a<all;++a)if(s[a]>s[all^a])
        for(int b=1;b<all;++b)if(s[b]<s[a]){
            const int ua=s[a]-s[all^a],ub=s[b]-s[all^b];
            const int proof=s[a&b]-s[(a|b)^all];
            const int gain=ua*ua-ub*ub;
            assert((proof>0)==(gain>0));
            assert((proof==0)==(gain==0));
            ++eq;
            if(ub<0) ++across;else ++non_crossing;
        }
 }
 // Exact normal-tail formulas checked against independent numerical integration
 // for non-saturated z. Integration is univariate; covariance is tested below.
 vector<vector<int>> order{{0},{1},{2},{3},{4}};
 array<double,5> base{.10,.22,.50,.90,1.48};
 Moments example(base,order,2,0.0);
 double worst=0.,variance=0.;
 for(int k=-60;k<=22;++k){
    const double z=k/10.;
    const double lo=-z, h=(14.-lo)/80000.;
    double mass=0,first=0,second=0;
    for(int j=0;j<80000;++j){
        const double x=lo+(j+.5)*h;
        const double a=exp(-x*x*.5)*invsqrt2pi;
        mass+=a;first+=a*x;second+=a*x*x;
    }
    const auto m=example.term(z);
    worst=max(worst,abs(m.lambda-first/mass));
    variance=max(variance,abs((1.-m.shrink)-(second/mass-pow(first/mass,2))));
 }
 assert(worst<.001&&variance<.001);
 int diffs=0;
 for(int t=0;t<100;++t){
    int n=30+rg()%71,d=2+rg()%(n/4-1);
    vector<double> w(n);
    vector<vector<int>> ord(n);
    vector<int> shuffle0(n);iota(shuffle0.begin(),shuffle0.end(),0);
    shuffle(shuffle0.begin(),shuffle0.end(),rg);
    for(int i=0;i<n;++i){ord[i]={shuffle0[i]};w[shuffle0[i]]=-log1p(-(1-exp(-double(n)/d))*(i+.5)/n);}
    Moments a(w,ord,d,.018),b=a;
    for(int k=0;k<128;++k){
        Set l,r;
        for(int i=0;i<n;++i){
          const int j=rg()%9;
          if(j==1)l.add(i);
          if(j==2)r.add(i);
        }
        if(!l||!r)continue;
        const int sg=(int)(rg()%9)-4, sign=(sg>0)-(sg<0);
        a.observe(l,r,sign);b.observe<true>(l,r,sign);
        assert(a.mean==b.mean&&a.C==b.C);
        for(int i=0;i<n;++i)assert(isfinite(a.mean[i])&&a.C[i][i]>=0.);
        ++diffs;
    }
 }
 cout<<"reflected threshold "<<eq<<" (<0 crossing "<<across<<", >=0 non-crossing "<<non_crossing<<")\n";
 cout<<"quadrature terms 83, max mean error "<<worst<<", variance "<<variance<<'\n';
 cout<<"dense-sparse same bits "<<diffs<<" random contrast steps\n";
}
