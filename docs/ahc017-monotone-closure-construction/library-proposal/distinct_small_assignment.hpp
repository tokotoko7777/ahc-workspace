#pragma once
// https://github.com/tokotoko7777/ahc-workspace
// Proposal: add library/distinct_small_assignment.hpp after integration review.
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
namespace ahc {
struct AllowedAssignment { int resource; std::int64_t cost; };
template<std::size_t M>
struct DistinctAssignment { std::array<int,M> resource{}; std::int64_t total=0; };
// Solve an injective assignment for <=M units with a 64-resource universe.
// Deliberately for tiny candidate lists: complexity exponential in M, not a
// min-cost-flow replacement. Costs may be negative. The selected tie is the
// lexicographically first tuple of option positions in supplied lists.
template<std::size_t M>
std::optional<DistinctAssignment<M>>
distinct_small_assignment(std::span<const std::span<const AllowedAssignment>> choices) {
    if(choices.size()>M)return std::nullopt;
    constexpr auto inf=std::numeric_limits<std::int64_t>::max()/4;
    std::array<__int128,M+1> rem{};
    for(std::size_t j=choices.size();j--;){
        if(choices[j].empty())return std::nullopt;
        auto m=inf;
        for(auto v:choices[j]){
            if(v.resource<0||v.resource>=64||v.cost<=-inf||v.cost>=inf)return std::nullopt;
            if(v.cost<m)m=v.cost;
        }
        rem[j]=rem[j+1]+m;
    }
    DistinctAssignment<M> result;
    result.resource.fill(-1);
    std::array<int,M> visited;
    visited.fill(-1);
    __int128 best=static_cast<__int128>(1)<<120;
    auto solve=[&](auto self,std::size_t i,std::uint64_t used,__int128 cost)->void {
        if(cost+rem[i]>=best)return;
        if(i==choices.size()){best=cost;result.resource=visited;return;}
        for(auto x:choices[i]){
            const auto bit=std::uint64_t{1}<<x.resource;
            if(used&bit)continue;
            visited[i]=x.resource;
            self(self,i+1,used|bit,cost+x.cost);
        }
    };
    solve(solve,0,0,0);
    if(best>std::numeric_limits<std::int64_t>::max()||best<std::numeric_limits<std::int64_t>::min())return std::nullopt;
    result.total=static_cast<std::int64_t>(best);
    return result;
}
}
