#pragma once
// AHC research use: https://atcoder.jp/contests/ahc061/tasks/ahc061_a
// Greedy optimum for one-sided windows. Arbitrary [release, deadline] is NOT this API.
#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace ahc {
struct WeightedUnitJob {
    int endpoint=0;
    int copies=1;
    std::int64_t value=0;
};
struct UnitWindowAllocation {
    int job=0,slot=0,count=0;
};
struct WeightedUnitSchedule {
    std::int64_t total=0;
    std::vector<int> used;
    std::vector<UnitWindowAllocation> assignments;
};

namespace weighted_unit_detail {
inline WeightedUnitSchedule allocate(const std::vector<int>& capacity,
        const std::vector<WeightedUnitJob>& jobs,bool deadline) {
    constexpr auto index_limit=std::numeric_limits<int>::max()-1;
    if(capacity.size()>static_cast<std::size_t>(index_limit)||
        jobs.size()>static_cast<std::size_t>(index_limit))
        throw std::length_error("weighted unit schedule index range");
    const int h=static_cast<int>(capacity.size()),n=static_cast<int>(jobs.size());
    for(int x:capacity)if(x<0)throw std::invalid_argument("negative slot capacity");
    for(const auto& x:jobs){
        if(x.copies<0)throw std::invalid_argument("negative multiplicity");
        if(x.copies&&(x.endpoint<0||x.endpoint>=h))
            throw std::out_of_range("slot endpoint outside horizon");
    }
    WeightedUnitSchedule out;
    out.used.assign(jobs.size(),0);
    std::vector<int> next(h+1),available=capacity,order(n);
    if(deadline)std::reverse(available.begin(),available.end());
    next[h]=h;
    for(int k=h-1;k>=0;--k)next[k]=available[k]?k:next[k+1];
    const auto find=[&](int i){
        int j=i;
        while(next[j]!=j)j=next[j];
        while(next[i]!=i){const int p=next[i];next[i]=j;i=p;}
        return j;
    };
    std::iota(order.begin(),order.end(),0);
    std::stable_sort(order.begin(),order.end(),[&](int a,int b){return jobs[a].value>jobs[b].value;});
    for(int i:order){
        const auto q=jobs[i];
        if(q.value<=0||q.copies==0)continue;
        int left=q.copies;
        const int first=deadline?h-1-q.endpoint:q.endpoint;
        for(int slot=find(first);left&&slot<h;slot=find(slot)){
            const int take=std::min(left,available[slot]);
            if(static_cast<std::int64_t>(take)>(std::numeric_limits<std::int64_t>::max()-out.total)/q.value)
                throw std::overflow_error("weighted unit schedule reward");
            out.total+=q.value*take;
            out.used[i]+=take;
            out.assignments.push_back({i,deadline?h-1-slot:slot,take});
            left-=take;
            available[slot]-=take;
            if(!available[slot])next[slot]=find(slot+1);
        }
    }
    return out;
}
}  // namespace weighted_unit_detail

// Every copy may use any slot at or after its zero-based release through the end.
inline WeightedUnitSchedule schedule_unit_releases(const std::vector<int>& capacity,
        const std::vector<WeightedUnitJob>& jobs) {
    return weighted_unit_detail::allocate(capacity,jobs,false);
}

// Every copy may use any slot starting at zero through its inclusive deadline.
inline WeightedUnitSchedule schedule_unit_deadlines(const std::vector<int>& capacity,
        const std::vector<WeightedUnitJob>& jobs) {
    return weighted_unit_detail::allocate(capacity,jobs,true);
}
}  // namespace ahc
