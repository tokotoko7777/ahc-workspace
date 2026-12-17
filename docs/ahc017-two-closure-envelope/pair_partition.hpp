#pragma once
// https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc017-two-closure-envelope/pair_partition.hpp
#include <array>
#include <cstdint>
#include <limits>
#include <bit>
#include <algorithm>
namespace ahc {
template<int Bins> struct pair_partition {
    static_assert(1<=Bins&&Bins<=5);
    using I=std::int64_t;
    static constexpr int items=Bins*2, pairs=items*(items-1)/2, states=1<<items;
    static constexpr I impossible=std::numeric_limits<I>::max()/16;
    using Table=std::array<std::array<I,pairs>,Bins>;
    static constexpr auto make_masks(){
        std::array<int,pairs> a{};int j=0;
        for(int k=0;k<items;k++)for(int h=k+1;h<items;h++)a[j++]=(1<<k)|(1<<h);
        return a;
    }
    static constexpr auto masks=make_masks();
    struct Answer{I value=impossible;std::array<int,Bins> masks{};};
    // Each row is an exact price for two items, no interaction across bins.
    // Original bin i holds (2*i,2*i+1). Prefer fewer relocated items on ties.
    static Answer solve(const Table& c){
        struct State{I value=impossible;int moved=0,tail=0;};
        std::array<State,states> dp{};dp[0].value=0;
        for(int mask=0;mask<states-1;mask++){
            const auto s=dp[mask];
            if(s.value==impossible)continue;
            const int bin=std::popcount(unsigned(mask))/2;
            for(int j=0;j<pairs;j++){
                const int take=masks[j];
                const I cost=c[bin][j];
                if((mask&take)||cost>=impossible)continue;
                const I value=s.value+cost;
                const int moved=s.moved+std::popcount(unsigned(take&~(3<<(2*bin))));
                auto& dst=dp[mask|take];
                if(value<dst.value||(value==dst.value&&moved<dst.moved))dst={value,moved,take};
            }
        }
        Answer a;a.value=dp.back().value;
        if(a.value!=impossible)for(int j=Bins-1,mask=states-1;j>=0;j--){
            a.masks[j]=dp[mask].tail;mask^=a.masks[j];
        }
        return a;
    }
    static I value(const Table& c,const std::array<int,Bins>& q){
        I out=0;
        for(int b=0;b<Bins;b++){
            const auto i=std::find(masks.begin(),masks.end(),q[b])-masks.begin();
            if(i==pairs||c[b][i]>=impossible)return impossible;
            out+=c[b][i];
        }
        return out;
    }
};
}
