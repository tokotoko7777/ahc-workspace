#pragma once
// Source: https://github.com/tokotoko7777/ahc-workspace
// Exact marginal for deleting one monotone slot, then adding one slot.
// All crops in this row harvest at fixed end d; slot threshold P is
// compatible with crop date S iff P<=S. Positive value is d-S+1.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
namespace one_slot_stock {
template<int Q> struct Row {
    static_assert(Q<=256);
    std::array<uint8_t,Q> first_missed{},first_tight{};
    template<class Slots> int build(int d,const int* stock,const Slots* slots){
        assert(1<=d&&d<Q);
        int spare=0,value=0;
        for(int s=1;s<d;++s){
            spare+=slots[s];
            const int take=std::min(spare,stock[s]);spare-=take;value+=take*(d-s+1);
            first_missed[s]=(take<stock[s]?s:0);
            first_tight[s]=(!spare?s:0);
        }
        first_tight[d]=first_missed[d]=0;
        for(int s=d-1;s>=1;--s){
            if(!first_missed[s])first_missed[s]=first_missed[s+1];
            if(!first_tight[s])first_tight[s]=first_tight[s+1];
        }
        return value;
    }
    // oldP must name an actually present slot, or zero for no removal.
    int lost_date(int oldP)const {return oldP?first_tight[oldP]:0;}
    int benefit(int d,int requestedP,int deprived)const{
        if(requestedP<1||requestedP>=d)return 0;
        const int s=first_missed[requestedP];
        const int x=(deprived>=requestedP&&(s==0||deprived<s))?deprived:s;
        return x?d-x+1:0;
    }
};
} // namespace one_slot_stock
