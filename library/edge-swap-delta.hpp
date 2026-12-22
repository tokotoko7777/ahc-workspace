// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/edge-swap-delta.hpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-library-copy-parts/library/edge-swap-delta.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_EDGE_SWAP_DELTA_HPP
#define AHC_WORKSPACE_LIBRARY_EDGE_SWAP_DELTA_HPP

// 頂点 a,b の値を交換したときの全辺の整数コスト差（新−旧）。値は変更しない。
// EdgeSwapDelta g(3, {{0, 1}, {1, 2}});
// std::vector<int> x{0, 0, 1};
// auto d = g.delta(x, 1, 2, [](int, int u, int v) { return u != v; });  // +1
#include <cassert>
#include <initializer_list>
#include <utility>
#include <vector>

namespace ahc {
class EdgeSwapDelta {
  std::vector<std::pair<int, int>> edges_;
  std::vector<std::vector<int>> incident_;

 public:
  EdgeSwapDelta(int n, std::vector<std::pair<int, int>> edges)
      : edges_(std::move(edges)), incident_(n) {
    for (int id = 0; id < static_cast<int>(edges_.size()); ++id) {
      auto [u, v] = edges_[id];
      assert(0 <= u && u < n && 0 <= v && v < n);
      incident_[u].push_back(id);
      if (v != u) incident_[v].push_back(id);
    }
  }

  // cost(辺ID, 始点の値, 終点の値)。端点の順は入力通り。途中の差・総和も long long に収める。
  template <class Values, class Cost>
  long long delta(const Values& x, int a, int b, Cost cost) const {
    assert(0 <= a && a < static_cast<int>(incident_.size()));
    assert(0 <= b && b < static_cast<int>(incident_.size()));
    if (a == b) return 0;
    auto after = [=](int v) { return v == a ? b : v == b ? a : v; };
    long long change = 0;
    for (int p : {a, b}) {
      for (int id : incident_[p]) {
        auto [u, v] = edges_[id];
        if (p == b && (u == a || v == a)) continue;  // 共有辺は a 側で計算済み
        const long long before = cost(id, x[u], x[v]);
        const long long next = cost(id, x[after(u)], x[after(v)]);
        change += next - before;
      }
    }
    return change;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::EdgeSwapDelta;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_EDGE_SWAP_DELTA_HPP
