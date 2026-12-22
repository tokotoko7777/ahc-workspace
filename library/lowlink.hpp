// Source: https://github.com/tokotoko7777/ahc-workspace/blob/fbfbe26165951da3b97c5783e8561213305c8fbe/library/lowlink.hpp
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/docs/ahc-library-copy-parts/library/lowlink.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_LOWLINK_HPP
#define AHC_WORKSPACE_LIBRARY_LOWLINK_HPP

// 無向グラフの橋・関節点。頂点は [0,n)、辺 ID は入力順。前処理 O(n+m)、照会 O(1)。
// Lowlink g(3, {{0, 1}, {1, 2}});
// g.connected_after_exchange(0, 0, 2)  // 0 番辺を外し 0-2 を追加 → 連結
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
  std::vector<int> tin_, end_, bridge_child_;
  int second_root_ = -1;

 public:
  Lowlink(int n, const std::vector<std::pair<int, int>>& edges)
      : parts_(n, 0), tin_(n, -1), end_(n), bridge_child_(edges.size(), -1) {
    std::vector<std::vector<std::pair<int, int>>> adj(n);
    for (int id = 0; id < static_cast<int>(edges.size()); ++id) {
      auto [u, v] = edges[id];
      assert(0 <= u && u < n && 0 <= v && v < n);
      adj[u].emplace_back(v, id);
      adj[v].emplace_back(u, id);
    }

    // 再帰の代わりに、戻ったときに再開する隣接辺の位置を記録する。
    auto& order = tin_;
    std::vector<int> low(n), parent_edge(n, -1), stack;
    std::vector<std::size_t> next(n);
    int time = 0;
    for (int root = 0; root < n; ++root) {
      if (order[root] != -1) continue;
      if (++components_ == 2) second_root_ = time;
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

        end_[v] = time;  // DFS 部分木の訪問順は半開区間 [tin_[v], end_[v])
        stack.pop_back();
        if (stack.empty()) continue;
        const int p = stack.back();
        low[p] = std::min(low[p], low[v]);
        if (low[v] > order[p]) bridge_child_[parent_edge[v]] = v;
        // 根では全ての子が該当。孤立点の parts_ は 0 のまま。
        if (low[v] >= order[p]) ++parts_[p];
      }
    }
  }

  int components() const { return components_; }
  bool is_bridge(int id) const { return bridge_child_[id] != -1; }

  // 元の無向グラフから辺 id を 1 本抜き、a-b を足すと全体が連結か。採用後は作り直す。
  bool connected_after_exchange(int id, int a, int b) const {
    if (components_ > 2) return false;
    if (components_ == 2) {
      // 橋を抜くと 3 成分。非橋なら元の 2 成分をつなぐ場合だけ成功。
      return !is_bridge(id) && ((tin_[a] < second_root_) != (tin_[b] < second_root_));
    }
    const int child = bridge_child_[id];
    if (child < 0) return true;
    const auto inside = [&](int v) {
      return tin_[child] <= tin_[v] && tin_[v] < end_[child];
    };
    return inside(a) != inside(b);  // 抜いた橋の切断をまたぐ
  }

  bool is_articulation(int v) const { return parts_[v] > 1; }
  int components_after_removing(int v) const { return components_ - 1 + parts_[v]; }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::Lowlink;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_LOWLINK_HPP
