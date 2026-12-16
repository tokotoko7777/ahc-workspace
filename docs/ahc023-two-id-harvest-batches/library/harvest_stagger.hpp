#pragma once
// https://github.com/tokotoko7777/ahc-workspace
// Prototype: exact subset DP with arbitrary same-day subset scores and a
// deadline from a later planting phase to already-harvested early ancestors.
#include <array>
#include <vector>
#include <bit>
#include <algorithm>
#include <cstdint>
#include <cassert>
#include "harvest_subset.hpp"
namespace ahc_harvest {
struct StaggerDay {
    unsigned eligible=0;
    std::array<unsigned,LANES> require{};
    std::array<int,MAXMASK> value{};
};
template<class Stop>
Result stagger(const std::vector<StaggerDay>& days,int n,unsigned final,
               int deadline,unsigned required,Stop&& stop){
    const int M=1<<n;
    assert(n<=LANES&&days.size()<=MAXTIMES);
    Result res;
    int dp[MAXMASK],next[MAXMASK];uint8_t last[MAXTIMES][MAXMASK]{};
    std::fill_n(dp,M,-1);dp[0]=0;
    required&=final;
    for(int d=0;d<int(days.size());++d){
        if(stop())return res;
        const auto& p=days[d];
        const unsigned mandatory=d==deadline?required:0;
        for(int k=0;k<M;++k)next[k]=(mandatory&~k)?-1:dp[k];
        const unsigned usable=final&p.eligible;
        if(usable){
            unsigned deps[MAXMASK]{};
            for(unsigned k=1;k<=usable;++k)if((k&~usable)==0){
                const unsigned one=k&(-k);
                deps[k]=deps[k^one]|p.require[std::countr_zero(one)];
            }
            for(int q=0;q<M;++q)if(dp[q]>=0){
                const unsigned free=usable&~q;
                if(!free)continue;
                ++res.states;
                for(unsigned k=free;k;k=(k-1)&free){
                    const int to=q|k;
                    if(p.value[k]<0||((deps[k]&final)&~to)||(mandatory&~to))continue;
                    ++res.transitions;
                    const int value=dp[q]+p.value[k];
                    if(value>next[to])next[to]=value,last[d][to]=uint8_t(k);
                }
            }
        }
        std::copy_n(next,M,dp);
    }
    res.value=dp[final];
    if(res.value<0)return res;
    unsigned mask=final;
    for(int i=int(days.size())-1;i>=0;--i)res.today[i]=last[i][mask],mask^=last[i][mask];
    assert(mask==0);
    return res;
}
}
