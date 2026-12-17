#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <cassert>
#include <cstdint>

namespace ahc {
/// Counters for lazily refilled batches of identical capacity.
/// A successful draw cannot span a batch boundary. "ready" includes the next
/// full batch if there is no partial batch, even if it has not been filled yet.
struct BatchUsage {
    std::uint64_t fills, depleted, ready;
};
constexpr BatchUsage batch_usage(std::uint64_t capacity,std::uint64_t units_used) {
    assert(capacity);
    const auto m=units_used/capacity,r=units_used%capacity;
    return {m+std::uint64_t(r!=0),m,capacity-r};
}
struct BatchDrawDelta {
    bool allowed=false, new_batch=false, depleted=false;
};
constexpr BatchDrawDelta batch_draw(std::uint64_t capacity,std::uint64_t units_used,std::uint64_t take) {
    assert(capacity);
    const auto r=units_used%capacity, ready=capacity-r;
    if(!take||take>ready)return {};
    return {true,r==0,take==ready};
}
} // namespace ahc
