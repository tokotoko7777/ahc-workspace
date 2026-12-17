#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>

namespace exact5grid {
using I=long long;
using B=__int128_t;
using V=std::array<I,3>;
using T=std::array<V,5>;
using W=std::array<int,5>;
struct Ans{
    I err=std::numeric_limits<I>::max();
    W w{};
    friend bool operator==(const Ans&,const Ans&)=default;
};
struct Counts{
    uint64_t pairs=0,plane_drop=0,plane_zero=0,plane_saved=0,inner=0,interval_tests=0,interval_empty=0,interval_saved=0,seeded=0;
    Counts& operator+=(const Counts& a) {
        pairs+=a.pairs; plane_drop+=a.plane_drop; plane_zero+=a.plane_zero; plane_saved+=a.plane_saved;
        inner+=a.inner; interval_tests+=a.interval_tests; interval_empty+=a.interval_empty; interval_saved+=a.interval_saved; seeded+=a.seeded;
        return *this;
    }
};
inline I dot(const V& a,const V& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline B dotB(const V& a,const V& b){return B(a[0])*b[0]+B(a[1])*b[1]+B(a[2])*b[2];}
inline V sub(const V& a,const V& b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
inline V mul(const V& a,I z){return {a[0]*z,a[1]*z,a[2]*z};}
inline V addmul(const V& a,const V& b,I z){return {a[0]+b[0]*z,a[1]+b[1]*z,a[2]+b[2]*z};}
inline V cross(const V& a,const V& b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline void offer(Ans& r,I err,const W& w){if(err<r.err||(err==r.err&&w>r.w))r={err,w};}
inline I score(const T& t,const V& g,int q,const W& w){
    V r=mul(g,-q);
    int s=0;
    for(int i=0;i<5;++i){assert(w[i]>=0);r=addmul(r,t[i],w[i]);s+=w[i];}
    assert(s==q);return dot(r,r);
}
struct Pairing {
    int i,j,k,l,m; // outer i,j; z=k; exact one-dimensional coordinate l, complement m; l<m.
    V a,b,c,u,n,cu;
    I A,ad,bd,DC;
    B norm,cz;
    long double priority;
};
inline Pairing prep(const T& t,int i,int j) {
    std::array<int,3> other{};for(int x=0,h=0;x<5;++x)if(x!=i&&x!=j)other[h++]=x;
    auto [k,l,m]=other;
    V a=sub(t[i],t[m]),b=sub(t[j],t[m]),c=sub(t[k],t[m]),u=sub(t[l],t[m]),n=cross(c,u),cu=n;
    const I ad=dot(n,a),bd=dot(n,b);
    const B norm=dotB(n,n);
    long double p=norm>0?(static_cast<long double>(ad)*ad+static_cast<long double>(bd)*bd-static_cast<long double>(ad)*bd)/static_cast<long double>(norm):-1;
    return {i,j,k,l,m,a,b,c,u,n,cu,dot(u,u),ad,bd,dot(c,u),norm,dotB(cu,cu),p};
}
struct Bank {
    T tubes;
    Pairing fixed,adaptive;
    explicit Bank(T t):tubes(t),fixed(prep(t,0,1)),adaptive(fixed) {
        for(int i=0;i<5;++i)for(int j=i+1;j<5;++j){
            const auto x=prep(t,i,j);
            if(x.priority>adaptive.priority)adaptive=x;
        }
    }
};
inline Ans init(const Bank& t,const V& g,int q) {
    Ans r;
    for(int i=0;i<5;++i){
        W w{};w[i]=q;const V d=mul(sub(t.tubes[i],g),q);offer(r,dot(d,d),w);
    }
    return r;
}
template<class X>
inline int round_clamp(X n,X d,int max) {
    assert(d>0&&max>=0);
    if(n<=0)return 0;
    if(n>=d*max)return max;
    return int(n/d+(2*(n%d)>=d));
}
// Arm0 plain; 1 exact plane fixed outer indices; 2 exact plane adaptive;
// 3 arm2 + q/2 warm incumbent; 4 arm3 + independent, exact line-distance interval at q38.
template<int Arm,bool Track=false>
Ans exact(const Bank& t,const V& g,int q,Counts& z,const Ans* warm=nullptr){
    static_assert(0<=Arm&&Arm<=4);
    assert(1<=q&&q<=38);
    const Pairing& h=Arm<=1?t.fixed:t.adaptive;
    const V d=mul(sub(t.tubes[h.m],g),q);
    I nd=dot(h.n,d),d0=dot(d,h.u);
    Ans best=init(t,g,q);
    if constexpr(Arm>=3)if(warm){
        assert(q%2==0&&warm->err!=std::numeric_limits<I>::max());
        W w=warm->w;for(int& s:w)s*=2;
        const I e=4*warm->err;
        assert(score(t.tubes,g,q,w)==e);
        if constexpr(Track)z.seeded+=e<best.err;
        offer(best,e,w);
    }
    const I ud_a=dot(h.a,h.u),ud_b=dot(h.b,h.u);
    for(int x=0;x<=q;++x,nd+=h.ad,d0+=ud_a){
        const V ax=addmul(d,h.a,x);
        I dy=nd,ey=d0;
        for(int y=0;y<=q-x;++y,dy+=h.bd,ey+=ud_b){
            const int m=q-x-y;
            if constexpr(Track){++z.pairs;z.plane_zero+=h.norm==0;}
            if constexpr(Arm>=1){
                // If n=0 the inequality is false and no subtree is removed.
                if(h.norm>0&&B(dy)*dy>B(best.err)*h.norm){
                    if constexpr(Track){++z.plane_drop;z.plane_saved+=m+1;}
                    continue;
                }
            }
            const V dr=addmul(ax,h.b,y);
            int lo=0,hi=m;
            if constexpr(Arm==4)if(q==38&&m>=8&&h.A>0&&h.cz>0) {
                // For integer z, minimize the continuous distance along in-plane u.
                // It is a convex quadratic in z. The exact sublevel set is an interval.
                if constexpr(Track)++z.interval_tests;
                const V cr=cross(dr,h.u);
                const B c=dotB(cr,cr), b=dotB(cr,h.cu), limit=B(best.err)*h.A;
                const auto F=[&](int u){return (h.cz*u+2*b)*u+c;};
                const int mid=round_clamp(-b,h.cz,m);
                if(F(mid)>limit){
                    if constexpr(Track){++z.interval_empty;z.interval_saved+=m+1;}
                    continue;
                }
                if(F(lo)>limit){
                    int a=lo,b=mid;while(b-a>1){const int j=(a+b)/2;if(F(j)<=limit)b=j;else a=j;}lo=b;
                }
                if(F(hi)>limit){
                    int a=mid,b=hi;while(b-a>1){const int j=(a+b)/2;if(F(j)<=limit)a=j;else b=j;}hi=a;
                }
                if constexpr(Track)z.interval_saved+=m+1-(hi-lo+1);
            }
            auto r=addmul(dr,h.c,lo);
            I numerator=-ey-I(lo)*h.DC;
            for(int z0=lo;z0<=hi;++z0,r=addmul(r,h.c,1),numerator-=h.DC){
                if constexpr(Track)++z.inner;
                const int rem=m-z0;
                int w=h.A==0?rem:round_clamp(numerator,h.A,rem);
                const auto f=addmul(r,h.u,w);
                const I e=dot(f,f);
                W ww{};ww[h.i]=x;ww[h.j]=y;ww[h.k]=z0;ww[h.l]=w;ww[h.m]=rem-w;
                offer(best,e,ww);
            }
        }
    }
    assert(score(t.tubes,g,q,best.w)==best.err);
    return best;
}
inline Ans exhaustive(const T& t,const V& g,int q){
    Ans r;
    for(int a=0;a<=q;++a)for(int b=0;b<=q-a;++b)
        for(int c=0;c<=q-a-b;++c)for(int d=0;d<=q-a-b-c;++d){
            W w{a,b,c,d,q-a-b-c-d};offer(r,score(t,g,q,w),w);
        }
    return r;
}
} // namespace exact5grid
