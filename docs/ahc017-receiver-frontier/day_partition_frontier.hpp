#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>

namespace day_partition {
template<class Cost, unsigned MaxDays=32, unsigned States=8>
struct Result {
    Cost cost;
    std::array<unsigned char,MaxDays> assigned{};
};

// Arbitrary shared-day costs; each nonzero object bit has exactly one owner.
// Costs are nonnegative or 'inf', and row 0 (no assignment) has zero cost.
// Equal costs prefer retaining the earlier reconstructed predecessor.
template<class Cost,unsigned MaxDays=32,unsigned States=8>
Result<Cost,MaxDays,States> minimum(const Cost (&c)[MaxDays][States],unsigned days,
        unsigned full,Cost inf,int exclude=-1) {
    assert(days<=MaxDays && full<States);
    std::array<Cost,States> dp{},nx;dp.fill(inf);dp[0]=0;
    std::array<std::array<unsigned char,States>,MaxDays> parent{};
    for(unsigned d=0;d<days;++d) {
        if(int(d)==exclude)continue;
        nx=dp;
        for(unsigned m=0;m<=full;++m)if(dp[m]<inf){
            for(unsigned h=full^m;h;h=(h-1)&(full^m)){
                if(c[d][h]>=inf)continue;
                const auto nm=m|h;
                const Cost x=dp[m]+c[d][h];
                if(x<nx[nm]){nx[nm]=x;parent[d][nm]=static_cast<unsigned char>(h);}
            }
        }
        dp=nx;
    }
    Result<Cost,MaxDays,States> out{dp[full],{}};
    if(out.cost>=inf)return out;
    unsigned rest=full;
    for(unsigned z=days;z;--z){
        const unsigned d=z-1;
        if(int(d)==exclude)continue;
        out.assigned[d]=parent[d][rest];
        rest^=out.assigned[d];
    }
    assert(!rest);
    return out;
}
}
