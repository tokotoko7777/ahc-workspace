#pragma once
#include <cassert>
#include <cstddef>
#include <span>

// A historical proof compares lhs and rhs. sign > 0 means lhs > rhs.
// Every new query to be tested belongs to one of two fixed regions: its
// left (right) operand is a subset of one (the other) region.
// In a subset-dominance proof the proof's weakly larger side must be a
// subset of one of the two regions. The smaller side need not be.
// Reuse only until a region membership or the source window changes.
namespace ahc::proof {
template<class Evidence,class Region,class Includes,class Sign,class Left,class Right>
std::size_t collect_containment_witnesses(std::span<const Evidence> input,
        Region a, Region b, std::span<Evidence> out, Includes includes,
        Sign sign, Left left, Right right) {
    assert(out.size()>=input.size());
    std::size_t n=0;
    for(const auto& p:input){
        const int s=sign(p);
        if((s>=0&&(includes(a,left(p))||includes(b,left(p))))||
           (s<=0&&(includes(a,right(p))||includes(b,right(p)))))out[n++]=p;
    }
    return n;
}
}
