// Research prototype: local axis-wise fitting of ordinal distance comparisons.
// Comparisons sharing the moving point are continuous-distance approximations;
// valid for scoring a model, never for proving an official edge comparison.
#ifndef AHC045_AXIS_INTERVAL_INC
#define AHC045_AXIS_INTERVAL_INC
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <span>
#include <utility>
#include <vector>

namespace axis_ordinal045 {
using I=std::int64_t;
using Pt=std::array<int,2>;
struct Constraint{int ea,eb,fa,fb;bool strict;}; // d(f) <= d(e), strict if e id earlier
struct Range{int lo,hi;};
struct Ranges {std::array<Range,2> items{};int n=0;};
inline I sq(I a){return a*a;}
inline int root(I a){
    assert(a>=0);auto x=I(std::sqrt(double(a)));
    while(sq(x)>a)--x;
    while(sq(x+1)<=a)++x;
    return int(x);
}
inline I floor_div(I a,I b){assert(b>0);return a/b-(a%b<0);}
inline I ceil_div(I a,I b){assert(b>0);return a/b+(a%b>0);}
inline I dist2(Pt a,Pt b){return sq(a[0]-b[0])+sq(a[1]-b[1]);}
inline bool exact(const Constraint& c,std::span<const Pt> p){
    const auto e=root(dist2(p[c.ea],p[c.eb])),f=root(dist2(p[c.fa],p[c.fb]));
    return f+int(c.strict)<=e;
}
inline Ranges allowed(const Constraint& c,std::span<const Pt> p,int u,int a,int lo,int hi){
    const int E=(c.ea==u?c.eb:c.eb==u?c.ea:-1);
    const int F=(c.fa==u?c.fb:c.fb==u?c.fa:-1);
    auto one=[&](I l,I r){
        Ranges z;
        l=std::max<I>(l,lo);r=std::min<I>(r,hi);
        if(l<=r)z.items[z.n++]={int(l),int(r)};
        return z;
    };
    if(E>=0&&F>=0){
        const I ex=p[E][a],fx=p[F][a];
        const I C=sq(ex)-sq(fx)+sq(p[u][1-a]-p[E][1-a])-sq(p[u][1-a]-p[F][1-a]);
        const I B=2*(fx-ex);
        if(B==0)return C>=0?one(lo,hi):Ranges{};
        if(B>0)return one(ceil_div(-C,B),hi);
        return one(lo,floor_div(C,-B));
    }
    if(E>=0){
        const int r=root(dist2(p[c.fa],p[c.fb]))+int(c.strict);
        const I rem=sq(r)-sq(p[u][1-a]-p[E][1-a]);
        if(rem<=0)return one(lo,hi);
        const int k=root(rem-1)+1;
        auto z=one(lo,p[E][a]-k);
        auto y=one(p[E][a]+k,hi);
        if(y.n)z.items[z.n++]=y.items[0];
        return z;
    }
    if(F>=0){
        const int r=root(dist2(p[c.ea],p[c.eb]))-int(c.strict);
        if(r<0)return {};
        const I rem=sq(r+1)-1-sq(p[u][1-a]-p[F][1-a]);
        if(rem<0)return {};
        const int k=root(rem);
        return one(p[F][a]-k,p[F][a]+k);
    }
    assert(false);return {};
}
struct Choice{int x,score;};
// If several integer positions attain the maximum count, the projection
// of the anchor onto the nearest such interval is chosen, then lowest x.
inline Choice pick(int lo,int hi,int anchor,std::vector<std::pair<int,int>>& events) {
    events.emplace_back(lo,0);events.emplace_back(hi+1,0);
    std::sort(events.begin(),events.end());
    int value=0,best=-1,x=lo;
    for(int i=0;i<int(events.size());){
        int l=events[i].first;
        do{value+=events[i++].second;}while(i<(int)events.size()&&events[i].first==l);
        if(i==(int)events.size())break;
        const int r=events[i].first-1;
        const int q=std::clamp(anchor,l,r);
        if(value>best||(value==best&&std::pair{std::abs(q-anchor),q}<std::pair{std::abs(x-anchor),x}))
            best=value,x=q;
    }
    return {x,best};
}
} // namespace axis_ordinal045
#endif

