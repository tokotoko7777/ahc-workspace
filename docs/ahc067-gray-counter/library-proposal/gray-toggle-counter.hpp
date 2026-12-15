#ifndef AHC_GRAY_TOGGLE_COUNTER_HPP
#define AHC_GRAY_TOGGLE_COUNTER_HPP
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>

namespace ahc {
// Toggle bit 0 freely. For i>0, permit bit i exactly when bit i-1 is
// the least significant set bit. These undirected edges form one Gray path.
constexpr std::uint64_t gray_path_legal_toggles(std::uint64_t state,int bits){
    assert(1<=bits&&bits<=63);
    assert(state<(std::uint64_t{1}<<bits));
    const int next=state?std::countr_zero(state)+1:bits;
    return std::uint64_t{1}|(next<bits?(std::uint64_t{1}<<next):0);
}

constexpr std::uint64_t gray_path_total_toggles(int bits){
    assert(1<=bits&&bits<=63);
    return (std::uint64_t{1}<<bits)-1;
}
inline std::vector<std::uint64_t> gray_path_counts(int bits){
    assert(1<=bits&&bits<=63);
    std::vector<std::uint64_t> count;
    for(int i=0;i<bits;++i)count.push_back(std::uint64_t{1}<<(bits-1-i));
    return count;
}
}
#endif
