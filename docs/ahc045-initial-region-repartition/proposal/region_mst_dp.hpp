#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <functional>
#include <limits>
#include <span>
#include <vector>

namespace quota_region {
// For every nonempty set, choose a leaf of an optimum tree and minimize the
// cost of the remaining tree plus the cheapest attachment of that leaf.
// Complete undirected graph with finite weights, distinct dense IDs.
template<class Weight> std::vector<double> all_subset_msts(int n,Weight w) {
    assert(1<=n&&n<=16);
    const unsigned top=1u<<n;
    std::vector<double> best(top),nearest(size_t(n)*top,std::numeric_limits<double>::infinity());
    for(int u=0;u<n;++u){
        std::array<double,16> ed;
        for(int v=0;v<n;++v)ed[v]=u!=v?double(w(u,v)):std::numeric_limits<double>::infinity();
        auto* row=nearest.data()+size_t(u)*top;
        for(unsigned s=1;s<top;++s){
            const unsigned v=std::countr_zero(s),prev=s&(s-1);
            row[s]=std::min(row[prev],ed[v]);
        }
    }
    for(unsigned s=1;s<top;++s){
        if(std::has_single_bit(s))continue;
        double value=std::numeric_limits<double>::infinity();
        for(unsigned t=s;t;t&=t-1){
            const unsigned v=std::countr_zero(t),old=s^(1u<<v);
            value=std::min(value,best[old]+nearest[size_t(v)*top+old]);
        }
        best[s]=value;
    }
    return best;
}
struct Partition{
    double score=0;
    std::array<unsigned,8> masks{};
    int evaluations=0;
};
// Assign every city to the given positive capacities, no contiguity restriction.
// Same-size labels are interchangeable for the objective.
inline Partition exact_masks(int n,std::span<const int> sizes,std::span<const double> cost) {
    const unsigned K=sizes.size(),top=1u<<n,all=(1u<<K)-1;
    assert(1<=n&&n<=16&&1<=K&&K<=8&&cost.size()==top);
    assert(std::count_if(sizes.begin(),sizes.end(),[](int x){return x>0;})==int(K));
    const double inf=std::numeric_limits<double>::infinity();
    std::vector<double> memo(size_t(all+1)*top,inf);
    std::vector<unsigned> choice(size_t(all+1)*top),slot(size_t(all+1)*top);
    Partition out;
    auto run=[&](auto&& go,unsigned s,unsigned bags)->double {
        if(!bags){assert(!s);return 0;}
        if(std::has_single_bit(bags)){assert(std::popcount(s)==sizes[std::countr_zero(bags)]);return cost[s];}
        size_t key=size_t(bags)*top+s;
        if(memo[key]!=inf)return memo[key];
        ++out.evaluations;
        double best=inf;
        const unsigned lo=s&(~s+1u),tail=s^lo;
        for(unsigned u=tail;;u=(u-1)&tail){
            const int k=std::popcount(u)+1;
            for(unsigned t=bags;t;t&=t-1){
                unsigned b=std::countr_zero(t);
                if(sizes[b]!=k)continue;
                const unsigned hit=u|lo;
                double value=cost[hit]+go(go,s^hit,bags^(1u<<b));
                if(value<best){best=value;choice[key]=hit;slot[key]=b;}
                // All later equal-size groups are equivalent.
                break;
            }
            if(!u)break;
        }
        assert(best!=inf);
        return memo[key]=best;
    };
    unsigned s=top-1,b=all;
    out.score=run(run,s,b);
    while(!std::has_single_bit(b)){
        size_t key=size_t(b)*top+s;
        unsigned t=slot[key];out.masks[t]=choice[key];s^=choice[key];b^=1u<<t;
    }
    out.masks[std::countr_zero(b)]=s;
    return out;
}
struct Ordered{
    double score=0;
    std::array<int,8> slots{};
    int evaluations=0;
};
// Optimal partition of a given vertex order into contiguous pieces of this
// multiset of capacities. Cost(start,length) may memoize repeated intervals.
template<class Cost> Ordered ordered(std::span<const int> sizes,Cost c){
    const unsigned K=sizes.size(),top=1u<<K;
    assert(1<=K&&K<=8);
    std::array<int,256> count{};std::array<unsigned,256> from{};
    std::array<double,256> dp;dp.fill(std::numeric_limits<double>::infinity());dp[0]=0;
    for(unsigned s=1;s<top;++s)count[s]=count[s&(s-1)]+sizes[std::countr_zero(s)];
    int tested=0;
    for(unsigned s=0;s<top-1;++s)if(dp[s]!=std::numeric_limits<double>::infinity()){
        for(unsigned t=(top-1)^s;t;t&=t-1){
            const unsigned j=std::countr_zero(t);
            bool equivalent=false;
            for(unsigned k=0;k<j;++k)if(!(s>>k&1)&&sizes[k]==sizes[j]){equivalent=true;break;}
            if(equivalent)continue;
            ++tested;
            const auto to=s|(1u<<j);
            const double z=dp[s]+c(count[s],sizes[j]);
            if(z<dp[to])dp[to]=z,from[to]=j;
        }
    }
    Ordered res;res.score=dp[top-1];res.evaluations=tested;
    unsigned s=top-1;
    for(unsigned i=K;i>0;--i){res.slots[i-1]=from[s];s^=1u<<from[s];}
    assert(s==0);return res;
}
}
