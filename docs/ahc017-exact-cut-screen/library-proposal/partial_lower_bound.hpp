#pragma once
#include <cassert>
#include <cstdint>

// Holds a lower bound for the sum of values. Unresolved items may have
// negative bounds; add all of them before testing a rejection condition.
namespace ahc {
template<class Int = std::int64_t>
struct PartialLowerBound {
    Int value = 0;
    constexpr void add(Int lower) { value += lower; }
    constexpr void resolve(Int lower,Int exact) {
        assert(exact>=lower);
        value += exact-lower;
    }
    constexpr bool above(Int maximum_allowed) const {return value>maximum_allowed;}
};
}
