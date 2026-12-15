#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <numeric>

namespace ahc_proposal {
// GNU C++23. Max value and all tied active indices under a changing mask.
// Values are fixed until reset(). The order between tied indices is irrelevant.
template<int N, class Cost=int, int Group=8>
struct StaticMaskMax {
    static_assert(N>0&&N<=128&&Group>0);
    using Mask=__uint128_t;
    struct Pick {int index=-1;Mask all_ties=0;};
    static constexpr Mask bit(int i){return Mask(1)<<i;}
    static constexpr int groups=(N+Group-1)/Group;
    std::array<Cost,N> value{};
    std::array<Mask,groups> group{};
    std::array<Mask,N> same_value{};
    void reset(const std::array<Cost,N>& input){
        group.fill(0);value=input;
        std::array<int,N> ix;
        std::iota(ix.begin(),ix.end(),0);
        std::stable_sort(ix.begin(),ix.end(),[&](int a,int b){return value[a]>value[b];});
        for(int i=0;i<N;++i)group[i/Group]|=bit(ix[i]);
        for(int i=0;i<N;){
            int j=i;Mask t=0;
            while(j<N&&value[ix[j]]==value[ix[i]])t|=bit(ix[j++]);
            for(;i<j;++i)same_value[ix[i]]=t;
        }
    }
    [[nodiscard]] Pick max_equal(Mask active)const{
        for(Mask g:group)if(Mask x=active&g){
            int p=-1;
            for(;x;x&=x-1){
                const uint64_t lo=x;
                const int q=lo?__builtin_ctzll(lo):64+__builtin_ctzll(uint64_t(x>>64));
                if(p<0||value[q]>value[p])p=q;
            }
            return {p,same_value[p]&active};
        }
        return {};
    }
};
}
