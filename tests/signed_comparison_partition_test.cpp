#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../library/signed-comparison-partition.hpp"
struct S{
    __uint128_t x=0;
    bool operator==(S y)const{return x==y.x;}
    explicit operator bool()const{return bool(x);}
    S cut(S y)const{return S{x&~y.x};}
    S operator|(S y)const{return S{x|y.x};}
};
using namespace std;
int main(){
    mt19937_64 rng(0x23fe0e083f473);
    long long cases=0,signs=0,orig=0,gain=0,bound=0;
    using P=polar::Piece<S>;
    for(int n=2;n<=100;n++)for(int rep=0;rep<5;rep++){
        vector<P> v;long long a[100];priority_queue<long long> pq;
        for(int i=0;i<n;i++){
            a[i]=rep==0?1:rep==1?1+rng()%3:rep==2&&i==0?1000000000:1+rng()%200000;
            v.push_back({S{(__uint128_t)1<<i},{}});pq.push(a[i]);
        }
        while(pq.size()>1){long long p=pq.top();pq.pop();long long t=pq.top();pq.pop();pq.push(p-t);}
        auto mass=[&](S p){
            long long u=0;uint64_t q=p.x;
            for(;q;q&=q-1)u+=a[countr_zero(q)];
            for(q=p.x>>64;q;q&=q-1)u+=a[64+countr_zero(q)];return u;
        };
        for(int mode=3;mode<4;mode++)for(int budget:{n-1,n+1,2*n,3*n+2,8*n,polar::exact_cost(n),32*n}) {
            long long old=-1;
            for(int b:{0,6}){
                int q=budget;
                auto ask=[&](S x,S y){
                    ++signs;assert(q>0&&x&&y&&x==x.cut(y));--q;
                    auto delta=mass(x)-mass(y);return (delta>0)-(delta<0);
                };
                polar::Search<S,decltype(ask)> src(ask,q);
                P z=src.run(v,mode,b);++cases;
                assert(q>=0&&z.pos&&z.neg&&z.cover().x==(((__uint128_t)1<<n)-1));
                assert(z.pos==z.pos.cut(z.neg));
                long long val=mass(z.pos)-mass(z.neg);assert(val>=0);
                if(!b){old=val;++orig;
                    // An explicit reserve may force an early fold even when sorting alone fits.
                    if(budget>=polar::exact_cost(n)+(n>=12?D2_BANK:0)){
                        assert(src.st.stages==0); ++bound; assert(val==pq.top());
                    }
                }else {assert(val<=old);gain+=(val<old);}
           }
        }
    }
    cout<<"OK synthetic="<<cases<<" comparisons="<<signs<<" full_KK="<<bound<<" improved="<<gain<<"/"<<orig<<endl;
}
