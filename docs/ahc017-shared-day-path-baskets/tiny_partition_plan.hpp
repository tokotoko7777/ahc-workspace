#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <vector>
namespace ahc {
template<std::size_t N> struct TinyPartitionResult{
    std::int64_t total=0;
    std::array<int,N> destination{};
};
// costs[j][mask] gives the cost of placing exactly this subset into resource
// j. Resources are separable and each item must be placed once. Use nullopt
// for illegal combinations. N <= 6; work O(resources * 3^N).
template<std::size_t N>
std::optional<TinyPartitionResult<N>>
tiny_partition_plan(std::span<const std::array<std::optional<std::int64_t>,1u<<N>> costs) {
    static_assert(N<=6);
    constexpr unsigned states=1u<<N,all=states-1;
    constexpr __int128 big=static_cast<__int128>(1)<<100;
    std::array<__int128,states> dp{},next{};
    std::vector<std::array<int,states>> split(costs.size());
    dp.fill(big);dp[0]=0;
    for(std::size_t j=0;j<costs.size();++j){
        next.fill(big);split[j].fill(-1);
        for(unsigned mask=0;mask<states;++mask)if(dp[mask]!=big){
            const unsigned left=all^mask;
            for(unsigned sub=left;;sub=(sub-1)&left){
                if(const auto d=costs[j][sub];d&&dp[mask]+*d<next[mask|sub]){
                    next[mask|sub]=dp[mask]+*d;split[j][mask|sub]=sub;
                }
                if(!sub)break;
            }
        }
        dp.swap(next);
    }
    if(dp[all]==big||dp[all]>std::numeric_limits<std::int64_t>::max()||dp[all]<std::numeric_limits<std::int64_t>::min())return std::nullopt;
    TinyPartitionResult<N> out;
    out.total=static_cast<std::int64_t>(dp[all]);out.destination.fill(-1);
    unsigned mask=all;
    for(std::size_t j=costs.size();j--;){
        const unsigned here=split[j][mask];
        for(unsigned i=0;i<N;++i)if(here>>i&1u)out.destination[i]=static_cast<int>(j);
        mask^=here;
    }
    return out;
}
}
