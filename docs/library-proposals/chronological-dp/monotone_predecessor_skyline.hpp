#pragma once
// Source: https://github.com/tokotoko7777/ahc-workspace
// Incremental predecessor set for a chronological DAG. At fixed destination,
// bonus(predecessor) must be nonincreasing by predecessor. Among equal scores
// the earliest predecessor wins. After a mandatory visit, reset to that visit.
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>
namespace monotone_predecessors {
template<int Capacity> class Skyline {
    static_assert(Capacity>0);
    using Score=std::int64_t;
    std::array<int,Capacity> index_;
    std::array<Score,Capacity> value_;
    int n_=0;
public:
    struct Best{int predecessor;Score value;};
    void seed(int index,Score value)noexcept{
        index_[0]=index;value_[0]=value;n_=1;
    }
    int size()const noexcept{return n_;}
    void append(int index,Score value)noexcept{
        assert(n_>=1&&index>index_[n_-1]);
        if(value<=value_[n_-1])return;
        assert(n_<Capacity);
        index_[n_]=index;value_[n_]=value;++n_;
    }
    // bonus + values must fit Score and not equal the sentinel minimum.
    // queries, when provided, counts bonus evaluations only.
    template<class Bonus> Best best(Bonus bonus,std::uint64_t* queries=nullptr)const{
        assert(n_>0);
        Best result{-1,std::numeric_limits<Score>::lowest()};
        for(int i=0;i<n_;++i){
            const auto b=bonus(index_[i]);
            if(queries)++*queries;
            const auto f=value_[i]+b;
            if(f>result.value)result={index_[i],f};
            // Later values cannot exceed the last record. Their bonuses
            // cannot exceed this one's; earlier ties already prefer result.
            if(result.value>=value_[n_-1]+b)break;
        }
        return result;
    }
};
}
