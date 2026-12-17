#pragma once
// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-early-query-budget
// MIT. Fixed-prefix experiment used in src/nominee.cpp (namespace iq045).
#include <algorithm>
#include <cassert>
#include <bit>
#include <cstdint>
#include <limits>

namespace ahc_stable_prefix {
// Preconditions: 0<k<=min(n,MaxK), n<=65535. distance(i) is an IEEE-754
// nonnegative finite float for all i. a=-1 means no forced first element;
// otherwise 0<=a<n. Caller owns k outputs. Ties use ascending index.
template<int MaxK, class Cost>
inline void nearest(int n,int a,int k,Cost distance,int* out) {
    assert(0<k&&k<=MaxK&&k<=n&&n<65536);
    static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559);
    std::uint64_t top[MaxK];
    std::fill_n(top,k,~std::uint64_t{});
    for(int i=0;i<n;++i){
        const float f=distance(i);
        // Including negative zero: canonical bit pattern of +0.
        const std::uint64_t hi=i==a?0u:1u+(f==0?0u:std::bit_cast<std::uint32_t>(f));
        const std::uint64_t key=(hi<<16)|unsigned(i);
        int p=k-1;
        if(key>=top[p])continue;
        while(p&&key<top[p-1]){top[p]=top[p-1];--p;}
        top[p]=key;
    }
    for(int i=0;i<k;++i)out[i]=int(top[i]&0xffffu);
}
}
