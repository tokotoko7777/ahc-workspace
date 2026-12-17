#pragma once
// Four fixed pigment types; official generator uses integer coordinates / 100000.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>

namespace tetra48 {
using I=std::int64_t;
using V=std::array<I,3>;
using W=std::array<int,4>;
inline constexpr I INF=std::numeric_limits<I>::max();
struct Input { int q; W cap; std::array<V,4> tube; V goal; };
struct Answer {
    I error=INF;W weight{};
    friend bool operator==(const Answer&,const Answer&)=default;
    bool feasible()const{return error<INF;}
};
struct Count { std::uint64_t pairs=0, evaluations=0, flat=0, boundaries=0, bisectors=0; };
inline I dot(const V& a,const V& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline V sub(const V& a,const V& b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
inline V addmul(const V& a,const V& b,I t){return {a[0]+b[0]*t,a[1]+b[1]*t,a[2]+b[2]*t};}
inline V scale(const V& a,I t){return {a[0]*t,a[1]*t,a[2]*t};}
inline I error(const Input& p,const W& w){
    const V d=scale(p.goal,-p.q);
    const V r=addmul(addmul(addmul(addmul(d,p.tube[0],w[0]),p.tube[1],w[1]),p.tube[2],w[2]),p.tube[3],w[3]);
    return dot(r,r);
}
inline bool legal(const Input& p,const W& u){
    int total=0;
    for(int i=0;i<4;++i){if(u[i]<0||u[i]>p.cap[i])return false;total+=u[i];}
    return p.q==total;
}
inline bool feasible_instance(const Input& p){
    assert(1<=p.q&&p.q<=120);
    for(int i:p.cap)assert(0<=i&&i<=p.q);
    for(const auto& c:p.tube)for(auto z:c)assert(0<=z&&z<=1'000'000);
    for(auto z:p.goal)assert(0<=z&&z<=1'000'000);
    return p.cap[0]+p.cap[1]+p.cap[2]+p.cap[3]>=p.q;
}
/// Independent enumeration in the exact legacy sorted-token order.
/// Same mixture-color/distance ties choose the sorted tube-index string that is first.
inline Answer exhaustive(const Input& p,Count* c=nullptr){
    if(!feasible_instance(p))return {};
    Answer r;
    for(int a=p.cap[0];a>=0;--a)
        for(int b=std::min(p.q-a,p.cap[1]);b>=0;--b)
            for(int x=std::min(p.q-a-b,p.cap[2]);x>=0;--x){
                const int y=p.q-a-b-x;
                if(y>p.cap[3])break;
                const W w={a,b,x,y};const I e=error(p,w);
                if(c)++c->evaluations;
                if(e<r.error){r.error=e;r.weight=w;}
            }
    return r;
}
/// Number of feasible outer pairs for this choice of enumerated coordinates.
/// It uses a closed-form count and does not enumerate the other two.
inline I pair_volume(int q,int a,int b,int other){
    const auto unbounded=[](I x)->I{return x<0?0:(x+1)*(x+2)/2;};
    const auto count=[&](I x)->I{
        return unbounded(x)-unbounded(x-a-1)-unbounded(x-b-1)+unbounded(x-a-b-2);
    };
    return count(q)-count(q-other-1);
}
inline std::array<int,4> order(const Input& p,bool adaptive){
    std::array<int,4> choice{0,1,2,3};
    if(!adaptive)return choice;
    I smallest=INF;
    for(int i=0;i<4;++i)for(int j=i+1;j<4;++j){
        const auto v=pair_volume(p.q,p.cap[i],p.cap[j],p.cap[0]+p.cap[1]+p.cap[2]+p.cap[3]-p.cap[i]-p.cap[j]);
        if(v<smallest){
            smallest=v;choice[0]=i;choice[1]=j;
            for(int x=0,id=2;x<4;++x)if(x!=i&&x!=j)choice[id++]=x;
        }
    }
    return choice;
}
/// Fix the first two counts; minimize the one remaining integer coordinate.
/// The optimized arm selects exactly one representative of any tie.
template<bool Adaptive,bool OneEval>
inline Answer nearest(const Input& p,Count* c=nullptr){
    if(!feasible_instance(p))return {};
    auto [i,j,k,l]=order(p,Adaptive);assert(k<l);
    const auto a=sub(p.tube[i],p.tube[l]),b=sub(p.tube[j],p.tube[l]),u=sub(p.tube[k],p.tube[l]);
    const auto r=scale(sub(p.tube[l],p.goal),p.q);
    const I A=dot(u,u),db=dot(b,u);
    const int cap0=p.cap[i],cap1=p.cap[j],cap2=p.cap[k],cap3=p.cap[l];
    const int lo=std::max(0,p.q-cap1-cap2-cap3),hi=cap0;
    Answer res;
    for(int x=lo;x<=hi;++x){
        const int total=p.q-x,bl=std::max(0,total-cap2-cap3),bh=std::min(total,cap1);
        const auto dx=addmul(r,a,x);
        auto d=addmul(dx,b,bl);I n=-dot(d,u);
        for(int y=bl;y<=bh;++y,d=addmul(d,b,1),n-=db){
            if(c)++c->pairs;
            const int left=std::max(0,total-y-cap3),right=std::min(total-y,cap2);
            auto offer=[&](int step){
                const auto residual=addmul(d,u,step);
                const I z=dot(residual,residual);
                W w{};w[i]=x;w[j]=y;w[k]=step;w[l]=total-y-step;
                if(c)++c->evaluations;
                if(z<res.error||(z==res.error&&w>res.weight))res={z,w};
            };
            if(A==0){if(c)++c->flat;offer(right);continue;}
            if(n<=I(left)*A){if(c)++c->boundaries;offer(left);continue;}
            if(n>=I(right)*A){if(c)++c->boundaries;offer(right);continue;}
            // Inside the integer interval, n >= 0 and exact floor division is safe.
            const int below=int(n/A);
            const auto mod=n-I(below)*A;
            if(c&&mod*2==A)++c->bisectors;
            if constexpr(OneEval){offer(below+int(mod*2>=A));}
            else{offer(below);if(mod)offer(below+1);}
        }
    }
    return res;
}
} // namespace tetra48
