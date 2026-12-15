#define AHC061_DIFFERENTIAL
#include "candidate.cpp"
#include <random>
using namespace std;
int main(){
    Problem p;p.eps_setup();
    mt19937 r(343661897u);
    double err=0,mass=0;
    for(int t=0;t<900;++t){
        Problem::EDist x=p.eps_start();
        array<long double,102> a{};a[0]=1;
        for(int j=1;j<=100;++j){
            double v=r()%3?r()%101/7.:0;
            p.eps_step(x,v);
            const long double lo=.1L+.9L*v,hi=.5L+.5L*v;
            for(int k=j;k>=0;--k) {
                long double q=(k==j?0:a[k])*(j-k)*lo;
                if(k)q+=a[k-1]*k*hi;
                a[k]=q/j;
            }
            long double z=0,m=0;
            for(int k=0;k<=j;++k)z+=a[k],m+=a[k]*(k+1)/(j+2);
            const long double value=.1L+.4L*m/z;
            err=max(err,abs(double(value)-x.mean));
            mass=max(mass,abs(double(x.sum*(j+1)/z-1)));
            assert(abs(double(value)-x.mean)<1e-12);
            assert(abs(double(x.sum*(j+1)/z-1))<1e-10);
        }
    }
    cout<<"90,000 independent Bernstein results: mean max "<<err<<" relative evidence "<<mass<<'\n';
}
