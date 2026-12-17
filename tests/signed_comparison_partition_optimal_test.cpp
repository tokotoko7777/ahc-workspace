#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../library/signed-comparison-partition.hpp"
struct S{
    unsigned x=0;
    bool operator==(S y)const{return x==y.x;}
    explicit operator bool()const{return bool(x);}
    S cut(S y)const{return S{x&~y.x};}
    S operator|(S y)const{return S{x|y.x};}
};
using namespace std;
int main(){
    mt19937_64 rng(0x3b84c00bafad2d1ULL);
    long long cases=0,signs=0,leaves=0,full=0,strict=0,prune=0,nodes=0;
    using P=polar::Piece<S>;
    for(int n=2;n<=10;++n)for(int r=0;r<80;++r){
        vector<P> v;array<long long,24> a{};
        for(int i=0;i<n;i++){
            long long base=1+rng()%100000;
            a[i+n]=base;
            a[i]=base+(r==0?0:r%7==0?rng()%3:r%5==0?17:1+rng()%100000);
            v.push_back({S{1u<<i},S{1u<<(i+n)}});
        }
        auto sum=[&](S x){
            long long z=0;
            for(unsigned b=x.x;b;b&=b-1)z+=a[countr_zero(b)];
            return z;
        };
        long long optimum=LLONG_MAX;
        for(int i=0;i<(1<<n);++i){
            long long g=0;for(int j=0;j<n;++j)g+=(a[j]-a[n+j])*(i>>j&1?1:-1);
            optimum=min(optimum,llabs(g));++leaves;
        }
        for(int branch:{6,7}){
            int q=10000;
            auto ask=[&](S x,S y){
                ++signs;assert(q>0&&x&&y&&x==x.cut(y));--q;
                auto delta=sum(x)-sum(y);return (delta>0)-(delta<0);
            };
            polar::Search<S,decltype(ask)> solver(ask,q);
            P z=solver.run(v,3,branch);++cases;
            assert(q>0&&z.pos&&z.neg&&z.cover().x==((1u<<(2*n))-1));
            assert(z.pos==z.pos.cut(z.neg));
            assert(sum(z.pos)-sum(z.neg)==optimum);++full;
            strict+=solver.st.strict;prune+=solver.st.deduced;nodes+=solver.st.scanned;
        }
    }
    cout<<"OK all subsets "<<leaves<<" instances="<<cases<<" exact="<<full<<" signs="<<signs
        <<" commits="<<strict<<" ruled_out="<<prune<<" scans="<<nodes<<endl;
}
