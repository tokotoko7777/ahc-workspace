#pragma GCC optimize("O3")
#include "split_reserve.hpp"
#include <iomanip>
#include <iostream>
#include <random>
using namespace std;
using namespace split_reserve;

int main(){
    mt19937 rng(48202612);
    uint64_t questions=0,enumerated=0,dyadic=0,integer=0;
    double largest=0;
    for(int tr=0;tr<84;++tr) {
        int k=4+rng()%17;
        vector<Color> tubes(k);
        for(auto& row:tubes)for(auto& v:row)v=(rng()%100001)*1e-5;
        Recipes pre(tubes);
        for(int q=1;q<=4;++q) {
            vector<Color> list(1);
            vector<int> idx(q);
            list.clear();
            auto brute=[&](auto&& self,int t,int lower)->void {
                if(t==q) {
                    Color p{};
                    for(int i:idx)for(int a=0;a<3;++a)p[a]+=tubes[i][a];
                    list.push_back(p);return;
                }
                for(int i=lower;i<k;++i){idx[t]=i;self(self,t+1,i);}
            };
            brute(brute,0,0);
            for(int tt=0;tt<30;++tt) {
                Color wish;
                for(auto& z:wish)z=double(int(rng()%280001)-90000)*2e-5;
                const double target=norm_squared(pre.get(q,wish).sum,wish);
                long double best=1e100L;
                for(const auto& a:list) {
                    const long double x=(long double)a[0]-wish[0],y=(long double)a[1]-wish[1],
                                      z=(long double)a[2]-wish[2];
                    best=min(best,x*x+y*y+z*z);
                    ++enumerated;
                }
                assert(abs(best-target)<1e-12);
                largest=max(largest,double(abs(best-target)));
                ++questions;
            }
        }
    }
    assert(residual_each(gram,2*gram,true)==gram);
    assert(residual_each(gram,gram,true)<0);
    assert(residual_each(gram,gram,false)==gram/2);
    assert(residual_each(gram/2,gram/2,false)==0);
    assert(residual_each(gram/2,gram/2-1,false)<0);
    assert(residual_each(3*gram,gram+1,false)<0);
    for(int i=0;i<250000;++i) {
        const int cap=2+rng()%7, div=1<<(rng()%13);
        const int gran=gram/div;
        int a=int(rng()%(cap*div+1))*gran,b=int(rng()%(cap*div+1))*gran;
        const int left=residual_each(a,b,false),exact=residual_each(a,b,true);
        const long double x=(long double)a/gram,y=(long double)b/gram;
        if(left>=0) {
            assert(a>0&&b>0&&x+y>=1.&&left<=cap*gram);
            assert((long double)left/gram==(x+y-1.L)/2.L);
            if(left%gram!=0)++dyadic;
        }
        if(exact>=0) {
            assert(left==exact&&exact%gram==0);
            ++integer;
        }
    }
    cout<<setprecision(12)<<"KD queries="<<questions<<" exhaustive choices="<<enumerated
        <<" max_squared_error="<<largest<<" mass_checks=250000 fractional="<<dyadic
        <<" integer="<<integer<<'\n';
}
