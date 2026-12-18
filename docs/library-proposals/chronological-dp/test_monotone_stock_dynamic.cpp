#pragma GCC optimize("O3")
#include "monotone_stock_dynamic.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <random>
using namespace std;
constexpr int N=128;
struct Ref{long long value=0;array<int,N>miss{},spare{};};
Ref slow(int d,const array<int,N>&crop,const array<int,N>&slot){
    Ref z;
    int avail=0;
    for(int p=1;p<d;++p){
        avail+=slot[p];int taken=min(avail,crop[p]);avail-=taken;
        z.value+=1LL*taken*(d-p+1);z.spare[p]=avail;z.miss[p]=crop[p]-taken;
    }
    return z;
}
int firstTight(const Ref& z,int p,int d){for(;p<d;++p)if(!z.spare[p])return p;return 0;}
int addBonus(const Ref& z,int p,int d){for(;p<d;++p)if(z.miss[p])return d-p+1;return 0;}
int main(){
    using Row=monotone_stock_dynamic::Row<N>;
    uint64_t fixed=0,updates=0,counterfactual=0,nohit=0,cross64=0,tight=0,misses=0;
    {
        array<int,N>a{},b{};
        a[63]=1;a[64]=2;a[65]=1;a[100]=3;b[1]=1;b[63]=1;b[66]=1;
        Row z;z.build(127,a.data(),b.data());
        assert(z.lost_date(1)==64&&z.lost_date(63)==64);
        assert(z.benefit(64)==127-64+1);assert(z.benefit(65)==127-65+1);
        assert(z.benefit(66)==127-100+1);
        assert(z.change(64,1)==slow(127,a,[&]{auto x=b;++x[64];return x;}()).value);
        assert(z.change(64,-1)==slow(127,a,b).value);
    }
    constexpr int d=6, combos=59049;
    for(int code=0;code<combos;++code){
        array<int,N>a{},b{};int z=code;
        for(int p=1;p<d;++p)a[p]=z%3,z/=3;
        for(int p=1;p<d;++p)b[p]=z%3,z/=3;
        Row x;const auto orig=slow(d,a,b);
        assert(x.build(d,a.data(),b.data())==orig.value);
        for(int p=1;p<d;++p){
            const int y=x.benefit(p);assert(y==addBonus(orig,p,d));
            ++b[p];assert(x.change(p,1)==slow(d,a,b).value&&x.value()==orig.value+y);
            --b[p];assert(x.change(p,-1)==orig.value);fixed+=2;
            if(b[p]){
                int lost=x.lost_date(p);assert(lost==firstTight(orig,p,d));--b[p];
                const auto rem=slow(d,a,b);
                assert(x.change(p,-1)==rem.value&&rem.value==orig.value-(lost?d-lost+1:0));
                ++b[p];assert(x.change(p,1)==orig.value);fixed+=2;
                for(int q=1;q<d;++q){assert(x.benefit(q,lost)==addBonus(rem,q,d));++counterfactual;}
            }
        }
    }
    mt19937 r(155702);
    for(int trial=0;trial<3000;++trial){
        const int d=trial%4==0?127:2+r()%126;
        array<int,N>a{},b{};
        for(int p=1;p<d;++p){a[p]=r()%4==0?r()%15:0;b[p]=r()%3==0?r()%9:0;}
        Row x;assert(x.build(d,a.data(),b.data())==slow(d,a,b).value);
        for(int k=0;k<270;++k){
            const int p=1+r()%(d-1),delta=b[p]&&r()%3!=0?-1:1;
            const auto old=slow(d,a,b);
            const int lost=b[p]?x.lost_date(p):0;
            if(b[p]){assert(lost==firstTight(old,p,d));tight+=!!lost;}
            const int plus=x.benefit(p);assert(plus==addBonus(old,p,d));misses+=plus>0;
            if(b[p]){
                --b[p];const auto removed=slow(d,a,b);++b[p];
                const int q=1+r()%(d-1);
                assert(x.benefit(q,lost)==addBonus(removed,q,d));++counterfactual;
            }
            b[p]+=delta;const auto ref=slow(d,a,b);
            assert(x.change(p,delta)==ref.value&&x.value()==ref.value);++updates;
            nohit+=(delta<0&&!lost)||(delta>0&&!plus);
            cross64+=p<64&&d>64&&((delta<0&&(!lost||lost>=64))||(delta>0&&(!plus||d-plus+1>=64)));
        }
    }
    cout<<fixed<<" exhaustive update/undo operations, "<<updates<<" rolling updates, "
        <<counterfactual<<" nonmutating trial edits, "<<nohit<<" no-hit updates, "<<cross64
        <<" across 64; "<<tight<<" tight losses, "<<misses<<" positive adds\n"<<flush;
    assert(fixed==984150&&updates==810000&&counterfactual>1000000&&cross64>10000&&nohit>100000);
}
