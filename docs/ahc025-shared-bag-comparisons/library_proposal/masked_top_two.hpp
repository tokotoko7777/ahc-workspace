#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <span>
#include <utility>

namespace ahc {
/// Fixed nonnegative weights for up to 64 logical IDs; masks may overlap.
/// Preparation sorts weights once. Query receives arbitrary subsets in original
/// ID order; project() can be cached and reused while the weights stay fixed.
/// best_two() counts at most one entry per tier and ID: use disjoint masks if tiers
/// represent mutually exclusive changes, as in the AHC025 certificate tree.
/// If masks intentionally overlap, entries are (tier, ID), not distinct IDs.
struct MaskedTopTwo {
    using Mask=std::uint64_t;
    struct Tier { Mask ranked; double factor; };
    static constexpr Mask full(int n) {return n==64?~Mask{0}:(Mask{1}<<n)-1;}
    explicit MaskedTopTwo(std::span<const double> values,Mask active=~Mask{0}){
        assert(values.size()<=64);
        live=active&full(int(values.size()));
        Mask keep=live;
        while(keep){
            int i=std::countr_zero(keep);keep&=keep-1;
            assert(values[i]>=0.);logical[count++]=i;
        }
        std::sort(logical.begin(),logical.begin()+count,[&](int a,int b){
            return values[a]!=values[b]?values[a]>values[b]:a<b;
        });
        for(int j=0;j<count;++j){rank[logical[j]]=j;weight[j]=values[logical[j]];}
    }
    [[nodiscard]] Mask project(Mask ids) const {
        Mask ans=0;
        for(ids&=live;ids;ids&=ids-1)ans|=Mask{1}<<rank[std::countr_zero(ids)];
        return ans;
    }
    [[nodiscard]] Mask all_ranked() const {return full(count);}
    [[nodiscard]] std::pair<double,double> best_two(std::span<const Tier> tiers) const {
        double first=0.,second=0.;
        auto take=[&](double z){
            if(z>first){second=first;first=z;}else second=std::max(second,z);
        };
        for(Tier t:tiers){
            assert(t.factor>=0.&&!(t.ranked&~all_ranked()));
            Mask x=t.ranked;
            if(!x)continue;
            take(weight[std::countr_zero(x)]*t.factor);
            x&=x-1;
            if(x)take(weight[std::countr_zero(x)]*t.factor);
        }
        return {first,second};
    }
private:
    Mask live=0;
    std::array<int,64> logical{},rank{};
    std::array<double,64> weight{};
    int count=0;
};
} // namespace ahc
