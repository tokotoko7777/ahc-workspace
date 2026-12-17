#pragma once
#include "region_mst_dp.hpp"

namespace quota_region {
// Two half tables per vertex: same exact minima, O(n*2^(n/2)) temporary
// storage rather than n*2^n. The result vector still uses one entry per set.
template<class Weight> std::vector<double> subset_msts_half(int n,Weight w){
    assert(1<=n&&n<=16);
    const int cut=(n+1)/2;
    const unsigned low=1u<<cut,high=1u<<(n-cut),full=1u<<n;
    const double inf=std::numeric_limits<double>::infinity();
    std::array<std::array<double,512>,16> tbl;
    for(int v=0;v<n;++v){
        auto& row=tbl[v];
        row[0]=row[low]=inf;
        std::array<double,16> e;
        for(int u=0;u<n;++u)e[u]=v==u?inf:double(w(v,u));
        for(unsigned s=1;s<low;++s)row[s]=std::min(row[s&(s-1)],e[std::countr_zero(s)]);
        for(unsigned s=1;s<high;++s)row[low+s]=std::min(row[low+(s&(s-1))],e[cut+std::countr_zero(s)]);
    }
    std::vector<double> best(full);
    for(unsigned s=1;s<full;++s){
        if(std::has_single_bit(s))continue;
        double z=inf;
        for(unsigned t=s;t;t&=t-1){
            int v=std::countr_zero(t);unsigned old=s^(1u<<v);
            const auto& row=tbl[v];
            const auto near=std::min(row[old&(low-1)],row[low+(old>>cut)]);
            z=std::min(z,best[old]+near);
        }
        best[s]=z;
    }
    return best;
}
inline Partition exact_masks_fast(int n,std::span<const int> sizes,std::span<const double> cost){
    const unsigned K=sizes.size(),top=1u<<n,all=(1u<<K)-1;
    assert(1<=n&&n<=16&&1<=K&&K<=8&&cost.size()==top);
    for(int z:sizes)assert(z>=1);
    const double inf=std::numeric_limits<double>::infinity();
    std::vector<double> memo(size_t(all+1)*top,inf);
    std::vector<unsigned> choice(size_t(all+1)*top);
    Partition out;
    auto run=[&](auto&& go,unsigned s,unsigned bags)->double {
        if(!bags){assert(!s);return 0;}
        if(std::has_single_bit(bags)){assert(std::popcount(s)==sizes[std::countr_zero(bags)]);return cost[s];}
        size_t key=size_t(bags)*top+s;
        if(memo[key]!=inf)return memo[key];
        ++out.evaluations;
        double best=inf;unsigned box=0,hit=0;
        const unsigned lo=s&(~s+1u),tail=s^lo;
        unsigned handled=0;
        for(unsigned t=bags;t;t&=t-1){
            unsigned b=std::countr_zero(t);
            int count=sizes[b]-1;
            if(handled>>count&1)continue;
            handled|=1u<<count;
            auto visit=[&](auto&& rec,unsigned avail,int need,unsigned sub)->void{
                if(need==0){
                    double z=cost[sub]+go(go,s^sub,bags^(1u<<b));
                    // Equal costs choose the original descending subset order.
                    if(z<best||(z==best&&sub>hit))best=z,box=b,hit=sub;
                    return;
                }
                while(std::popcount(avail)>=need){
                    auto k=std::bit_floor(avail);
                    avail^=k;
                    rec(rec,avail,need-1,sub|k);
                }
            };
            visit(visit,tail,count,lo);
        }
        assert(best!=inf);
        choice[key]=(box<<n)|hit;
        return memo[key]=best;
    };
    unsigned s=top-1,b=all;
    out.score=run(run,s,b);
    while(!std::has_single_bit(b)){
        unsigned code=choice[size_t(b)*top+s];
        const unsigned t=code>>n,sub=code&(top-1);
        out.masks[t]=sub;s^=sub;b^=1u<<t;
    }
    out.masks[std::countr_zero(b)]=s;
    return out;
}
}
