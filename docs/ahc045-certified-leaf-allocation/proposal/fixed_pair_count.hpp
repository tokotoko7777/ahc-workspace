#pragma once
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace ahc045_pair {
using I=std::int64_t;
struct Result { I cost; std::vector<std::pair<int,int>> pairs; };
// Match exactly p disjoint pairs, leave every other vertex unmatched.
// A complete cost matrix, symmetric costs read at (a,b) for a<b, n <= 14.
// O(p n^2 2^n) bound, O(p 2^n) memory. Costs can be negative, bounded by |2^50|.
inline Result min_pairs(int n,int p,const std::vector<I>& cost) {
    assert(0<=n&&n<=14&&0<=p&&2*p<=n&&(int)cost.size()==n*n);
    int s=1<<n;
    constexpr I unseen=std::numeric_limits<I>::max()-1;
    constexpr I inf=I(1)<<60;
    std::vector<I> memo(s*(p+1),unseen);
    std::vector<int8_t> decision(s*(p+1),-1);
    auto go=[&](auto& rec,int mask,int k)->I {
        if(k==0)return 0;
        const int count=std::popcount((unsigned)mask);
        if(count<2*k)return inf;
        const int at=k*s+mask;
        auto& value=memo[at];
        if(value!=unseen)return value;
        const int a=std::countr_zero((unsigned)mask); mask^=1<<a;
        value=count>2*k?rec(rec,mask,k):inf;
        for(int it=mask;it;it&=it-1){
            const int b=std::countr_zero((unsigned)it);
            assert(-inf/512<cost[a*n+b]&&cost[a*n+b]<inf/512);
            const I val=rec(rec,mask^(1<<b),k-1)+cost[a*n+b];
            if(val<value){value=val;decision[at]=b;}
        }
        return value;
    };
    int mask=s-1,k=p;
    Result result{go(go,mask,k),{}};
    while(k>0){
        int a=std::countr_zero((unsigned)mask);
        int b=decision[k*s+mask];
        mask^=1<<a;
        if(b>=0){mask^=1<<b;result.pairs.emplace_back(a,b);--k;}
    }
    return result;
}
}
