#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <algorithm>
#include <limits>
#include <cmath>
#include <cassert>
namespace ahc_capacitated_batch {
constexpr int M=7;
struct Answer {double value=std::numeric_limits<double>::infinity();std::array<unsigned,M> assigned{};};
// All n separate items assigned to distinct slots or pairs in g bins.
// Cost(a,mask) may return +infinity to forbid a combination.
template<class Cost> Answer solve(int g,int n,Cost cost){
    assert(g>=1&&g<=M&&n>=0&&n<=M);
    constexpr double inf=std::numeric_limits<double>::infinity();
    const unsigned all=(1u<<n)-1;
    std::array<double,1<<M> f,cur;
    std::array<std::array<unsigned char,1<<M>,M> delta;
    std::fill_n(f.begin(),all+1,inf);f[0]=0.;
    for(int a=0;a<g;++a){
        std::fill_n(cur.begin(),all+1,inf);
        for(unsigned m=0;m<=all;++m){
            if(!std::isfinite(f[m]))continue;
            auto send=[&](unsigned v){
                const double d=f[m]+cost(a,v);const unsigned t=m|v;
                if(d<cur[t]){cur[t]=d;delta[a][t]=v;}
            };
            send(0);
            for(unsigned x=all^m;x;x&=x-1){
                const unsigned v=x&-x;send(v);
                for(unsigned y=x&(x-1);y;y&=y-1)send(v|(y&-y));
            }
        }
        std::copy_n(cur.begin(),all+1,f.begin());
    }
    Answer result;result.value=f[all];
    if(std::isfinite(result.value)){
        unsigned m=all;
        for(int a=g-1;a>=0;--a){
            result.assigned[a]=delta[a][m];
            m^=delta[a][m];
        }
        assert(!m);
    }
    return result;
}
}
