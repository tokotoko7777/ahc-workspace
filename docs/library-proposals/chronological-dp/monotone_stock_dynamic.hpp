#pragma once
// Source: https://github.com/tokotoko7777/ahc-workspace
// Fixed harvest day D. Crop deadlines S < D, weight D - S + 1.
// Threshold P is usable for any crop S >= P. One insert/erase maintains
// exact optimum and exact marginal queries in O(log C), C = horizon.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>

namespace monotone_stock_dynamic {
template<int Capacity> class Row {
    static_assert(2<=Capacity&&Capacity<=128);
    static constexpr int L=std::bit_ceil(unsigned(Capacity));
    static constexpr int INF=std::numeric_limits<int>::max()/4;
    int day_=0;
    std::array<int,2*L> min_{},lazy_{};
    std::array<int,Capacity> miss_{},slot_{};
    std::array<std::uint64_t,(Capacity+63)/64> hasMiss_{};
    std::int64_t value_=0;
    void pull(int n){min_[n]=std::min(min_[n*2],min_[n*2+1])+lazy_[n];}
    void range(int n,int l,int r,int a,int b,int delta){
        if(a<=l&&r<=b){min_[n]+=delta;lazy_[n]+=delta;return;}
        const int m=(l+r)/2;
        if(a<m)range(n*2,l,m,a,b,delta);
        if(b>m)range(n*2+1,m,r,a,b,delta);
        pull(n);
    }
    int zero(int n,int l,int r,int low,int carry)const{
        if(r<=low||min_[n]+carry!=0)return 0;
        if(r-l==1){assert(l>0&&l<day_);return l;}
        const int m=(l+r)/2,c=carry+lazy_[n];
        if(int left=zero(n*2,l,m,low,c))return left;
        return zero(n*2+1,m,r,low,c);
    }
    int first_missed(int p)const{
        for(int k=p/64;k<(int)hasMiss_.size();++k){
            auto mask=hasMiss_[k];
            if(k==p/64)mask&=~std::uint64_t(0)<<(p%64);
            if(mask)return k*64+std::countr_zero(mask);
        }
        return 0;
    }
    void changeMiss(int s,int delta){
        assert(0<s&&s<day_&&miss_[s]+delta>=0);
        miss_[s]+=delta;
        const std::uint64_t b=std::uint64_t(1)<<(s%64);
        if(miss_[s])hasMiss_[s/64]|=b;
        else hasMiss_[s/64]&=~b;
    }
public:
    // Counts and cumulative slots must be nonnegative and below INF.
    // The score uses signed 64 bits. Index zero is the no-date sentinel.
    template<class Slots> std::int64_t build(int d,const int* stock,const Slots* slots){
        assert(1<=d&&d<Capacity);
        day_=d;value_=0;hasMiss_.fill(0);
        min_.fill(INF);lazy_.fill(0);miss_.fill(0);slot_.fill(0);
        int remaining=0;
        for(int s=1;s<d;++s){
            assert(stock[s]>=0&&slots[s]>=0&&slots[s]<INF-remaining);
            slot_[s]=slots[s];remaining+=slot_[s];
            const int got=std::min(stock[s],remaining);remaining-=got;
            value_+=std::int64_t(d-s+1)*got;
            min_[L+s]=remaining;
            changeMiss(s,stock[s]-got);
        }
        for(int n=L-1;n>=1;--n)pull(n);
        return value_;
    }
    std::int64_t value()const{return value_;}
    // P must contain an existing slot (or P=0 for no deletion).
    int lost_date(int p)const{
        if(!p)return 0;
        assert(1<=p&&p<day_&&slot_[p]>0);
        return zero(1,0,L,p,0);
    }
    // Hypothetical insertion, optionally after the crop at deprived became
    // unmatched. Does not modify the row. A day outside [1,D) has no value.
    int benefit(int p,int deprived=0)const{
        if(p<1||p>=day_)return 0;
        assert(0<=deprived&&deprived<day_);
        int s=first_missed(p);
        if(deprived>=p&&(!s||deprived<s))s=deprived;
        return s?day_-s+1:0;
    }
    std::int64_t change(int p,int delta){
        assert(1<=p&&p<day_&&(delta==1||delta==-1)&&slot_[p]+delta>=0);
        const int hit=delta==1?first_missed(p):lost_date(p);
        slot_[p]+=delta;
        const int end=hit?hit:day_;
        if(p<end)range(1,0,L,p,end,delta);
        assert(min_[1]>=0);
        if(hit){changeMiss(hit,-delta);value_+=std::int64_t(day_-hit+1)*delta;}
        return value_;
    }
};
}
