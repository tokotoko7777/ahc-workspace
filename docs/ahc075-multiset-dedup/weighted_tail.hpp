#pragma once
#include <algorithm>
#include <cstdint>
#include <tuple>
namespace inverse {
struct Tail {
    int x=0,y=0,t=0;
    bool operator==(const Tail&)const=default;
};
struct Stat {std::uint64_t trials=0,x=0,t=0,step=0,skip=0,hit=0;};
// F is padded: [-2*cap-1,-1] zero, [sum+1,sum+cap] equal to F(sum).
// target in [1,2*F(sum)], sorted x<=y, x<=cap. Weight coefficient
// is nonnegative. If threshold coefficient is negative, its absolute
// value must not exceed weight coefficient.
inline Tail optimize(const int* F,int sum,int target,int cap,int cw,int ct,Stat* s=nullptr,
                     int cutoff=1000000000){
    Tail best; int start=0;
    if(s)++s->trials;
    for(int x=1;x<=cap;++x){
        const int minW=sum+2*x;
        while(std::int64_t(F[start])+2*F[start-x]+F[start-2*x]<target)++start;
        const int tcap=sum+x;
        const int floor=cw*minW+ct*(ct>=0?start:tcap);
        if(floor>cutoff||(floor==cutoff&&!best.x)){
            if(s)++s->skip;
            continue;
        }
        if(s)++s->x;
        auto G=[&](int u){return F[u]+F[u-x];};
        int v=sum+x;
        for(int t=start;t<=tcap;++t){
            if(cw*minW+ct*t>cutoff){if(ct>=0)break;else continue;}
            if(s)++s->t;
            const int need=target-G(t);
            if(need<0)break;
            if(need==0)v=-1;
            for(int j=0;j<2&&G(v)>need;++j){--v;if(s)++s->step;}
            if(G(v)>need){
                int lo=-1,hi=v;
                while(hi-lo>1){
                    if(s)++s->step;
                    const int m=(lo+hi)/2;
                    if(G(m)<=need)lo=m;
                    else hi=m;
                }
                v=lo;
            }
            const int u=std::min(v,t-x);
            if(G(u)!=need)continue;
            const int y=t-u,w=sum+x+y,z=cw*w+ct*t;
            if(z>cutoff)continue;
            if(z<cutoff||(best.x&&std::tuple(x+y,t,x,y)<std::tuple(best.x+best.y,best.t,best.x,best.y))){
                if(s)++s->hit;
                best={x,y,t};cutoff=z;
            }
            if(!cw&&ct>0)break;
        }
    }
    return best;
}
inline Tail first(const int* F,int sum,int target,int cap,Stat* s=nullptr){
    int start=0;
    if(s)++s->trials;
    for(int x=1;x<=cap;++x){
        while(std::int64_t(F[start])+2*F[start-x]+F[start-2*x]<target)++start;
        if(s)++s->x;
        auto G=[&](int u){return F[u]+F[u-x];};
        int v=std::max(-1,start-x);
        for(int t=start;t<=sum+x;++t){
            if(s)++s->t;
            const int need=target-G(t);
            if(need<0)break;
            if(need==0)v=-1;
            for(int j=0;j<2&&G(v)>need;++j){--v;if(s)++s->step;}
            if(G(v)>need){
                int lo=-1,hi=v;
                while(hi-lo>1){
                    if(s)++s->step;
                    const int m=(lo+hi)/2;
                    if(G(m)<=need)lo=m;
                    else hi=m;
                }
                v=lo;
            }
            if(G(v)==need){if(s)++s->hit;return {x,t-v,t};}
        }
    }
    return {};
}
// Remove one known factor from the inclusive CDF, with exact division.
// The source must be padded below 0, and the destination above sum-w is
// conceptually constant at its last valid entry.
inline void remove_card(const int* F,int sum,int w,int* out){
    for(int i=0;i<=sum-w;++i)out[i]=F[i]-(i<w?0:out[i-w]);
}
inline void add_card(const int* from,int sum,int w,int* out){
    for(int i=0;i<=sum+w;++i)out[i]=from[std::min(i,sum)]+(i<w?0:from[std::min(i-w,sum)]);
}
}
