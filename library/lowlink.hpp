// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/lowlink.hpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-library-copy-parts/library/lowlink.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_LOWLINK_HPP
#define AHC_WORKSPACE_LIBRARY_LOWLINK_HPP

// 無向グラフの橋・関節点。頂点は [0,n)、辺 ID は入力順。前処理 O(n+m)、照会 O(1)。
// Lowlink g(3, {{0, 1}, {1, 2}});
// g.is_articulation(1) と g.is_bridge(0) は true。グラフを変えたら作り直す。
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>

namespace ahc {
class Lowlink {
  int components_ = 0;
  std::vector<int> parts_;  // 自分を除いたとき、元の所属成分が何個に分かれるか
  std::vector<bool> bridge_;

 public:
  Lowlink(int n, const std::vector<std::pair<int, int>>& edges)
      : parts_(n, 0), bridge_(edges.size(), false) {
    std::vector<std::vector<std::pair<int, int>>> adj(n);
    for (int id = 0; id < static_cast<int>(edges.size()); ++id) {
      auto [u, v] = edges[id];
      assert(0 <= u && u < n && 0 <= v && v < n);
      adj[u].emplace_back(v, id);
      adj[v].emplace_back(u, id);
    }

    // 再帰の代わりに、戻ったときに再開する隣接辺の位置を記録する。
    std::vector<int> order(n, -1), low(n), parent_edge(n, -1), stack;
    std::vector<std::size_t> next(n);
    int time = 0;
    for (int root = 0; root < n; ++root) {
      if (order[root] != -1) continue;
      ++components_;
      order[root] = low[root] = time++;
      stack.push_back(root);
      while (!stack.empty()) {
        const int v = stack.back();
        if (next[v] < adj[v].size()) {
          auto [u, id] = adj[v][next[v]++];
          if (id == parent_edge[v]) continue;  // 親への別の平行辺は残す
          if (order[u] != -1) {
            low[v] = std::min(low[v], order[u]);
            continue;
          }
          parent_edge[u] = id;
          parts_[u] = 1;  // 根以外には親側が残る
          order[u] = low[u] = time++;
          stack.push_back(u);
          continue;
        }

        stack.pop_back();
        if (stack.empty()) continue;
        const int p = stack.back();
        low[p] = std::min(low[p], low[v]);
        if (low[v] > order[p]) bridge_[parent_edge[v]] = true;
        // 根では全ての子が該当。孤立点の parts_ は 0 のまま。
        if (low[v] >= order[p]) ++parts_[p];
      }
    }
  }

  int components() const { return components_; }
  bool is_bridge(int id) const { return bridge_[id]; }
  bool is_articulation(int v) const { return parts_[v] > 1; }
  int components_after_removing(int v) const { return components_ - 1 + parts_[v]; }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::Lowlink;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_LOWLINK_HPP
