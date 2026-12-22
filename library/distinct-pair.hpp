// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/distinct-pair.hpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-library-copy-parts/library/distinct-pair.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_DISTINCT_PAIR_HPP
#define AHC_WORKSPACE_LIBRARY_DISTINCT_PAIR_HPP

// [0,n) から異なる 2 点を順序付きで一様抽選。n < 2 なら候補なし。
// std::mt19937 rng(42);
// if (auto p = distinct_pair(10, rng)) { /* p->first と p->second を交換候補に */ }
#include <optional>
#include <random>
#include <utility>

namespace ahc {
template <class URBG>
std::optional<std::pair<int, int>> distinct_pair(int n, URBG& rng) {
  if (n < 2) return std::nullopt;
  const int i = std::uniform_int_distribution<int>(0, n - 1)(rng);
  const int j = std::uniform_int_distribution<int>(0, n - 2)(rng);
  // 残り n-1 通りから i の位置を飛ばす。重複による引き直しがない。
  return std::pair<int, int>{i, j + (j >= i)};
}
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::distinct_pair;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_DISTINCT_PAIR_HPP
