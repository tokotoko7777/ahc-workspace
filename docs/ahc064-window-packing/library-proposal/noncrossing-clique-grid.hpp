#ifndef AHC_NONCROSSING_CLIQUE_GRID_HPP
#define AHC_NONCROSSING_CLIQUE_GRID_HPP
#include <algorithm>
#include <array>
#include <cstddef>

namespace ahc {
// Conflicting edges cannot be placed in one strict-increasing matching.
// count[l][r] is the multiplicity of edge (l,r), and must be nonnegative.
// Returns the size of the largest pairwise-conflicting subset in O(L*R).
template<class Count, std::size_t L, std::size_t R>
constexpr Count noncrossing_clique_grid(const std::array<std::array<Count,R>,L>& count) {
    std::array<Count,R+1> dp{};
    for (std::size_t i=0;i<L;++i)
        for (std::size_t j=0;j<R;++j)
            dp[j+1]=std::max(dp[j],dp[j+1])+count[i][R-1-j];
    return dp[R];
}
}
#endif
