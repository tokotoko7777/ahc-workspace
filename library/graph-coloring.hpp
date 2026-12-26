// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/graph-coloring.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_GRAPH_COLORING_HPP
#define AHC_WORKSPACE_LIBRARY_GRAPH_COLORING_HPP

// 辺の両端を別の色にする最小頂点彩色。無向、頂点は [0,n)、自己ループ不可。多重辺可。
// auto r = GraphColoring::solve(3, {{0, 1}, {1, 2}});  // r.value == 2
// 最大次数 D。初期解 O(n^2 + m)、探索 1 節点 O(n + D)、探索木は最大 O(n^n) 節点。
// メモリ O(n(1 + min(n,D)) + m)、再帰深さは最大 n。node_limit = 0 なら貪欲法のみ。
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ahc {
class GraphColoring {
 public:
  struct Result {
    int value = 0;
    std::vector<int> color;  // 頂点 v の色は color[v]、0 以上 value 未満
    bool optimal = false;    // これより少ない色では塗れないと証明できた
  };

  static Result solve(int n, const std::vector<std::pair<int, int>>& edges,
                      long long node_limit = 100000) {
    if (n < 0 || node_limit < 0) throw std::invalid_argument("GraphColoring: size or limit");
    if (edges.empty()) return {n == 0 ? 0 : 1, std::vector<int>(n), true};
    std::vector<std::vector<int>> adj(n);
    for (auto [u, v] : edges) {
      if (u < 0 || u >= n || v < 0 || v >= n || u == v)
        throw std::invalid_argument("GraphColoring: invalid edge");
      adj[u].push_back(v);
      adj[v].push_back(u);
    }
    std::size_t max_degree = 0;
    for (const auto& neighbors : adj) max_degree = std::max(max_degree, neighbors.size());
    const auto colors = std::min<std::size_t>(n, max_degree + 1);

    // DSATUR。隣接頂点に現れる色の種類が多い順、同数なら次数順に塗る。
    std::vector<int> color(n, -1), saturation(n);
    std::vector<std::vector<std::size_t>> count(n, std::vector<std::size_t>(colors));
    auto select = [&]() {
      int v = -1;
      for (int u = 0; u < n; ++u) {
        if (color[u] != -1) continue;
        if (v == -1 || saturation[u] > saturation[v] ||
            (saturation[u] == saturation[v] && adj[u].size() > adj[v].size())) v = u;
      }
      return v;
    };
    auto paint = [&](int v, int c, bool add) {
      color[v] = add ? c : -1;
      for (int u : adj[v]) {
        if (add) saturation[u] += (count[u][c]++ == 0);
        else saturation[u] -= (--count[u][c] == 0);
      }
    };

    Result best;
    int lower = 0;
    for (int i = 0; i < n; ++i) {
      const int v = select();
      int c = 0;
      while (count[v][c]) ++c;
      paint(v, c, true);
      best.value = std::max(best.value, c + 1);
      // 冒頭から毎回新色が必要なら、それまでの頂点全てと隣接し、クリークになる。
      if (c == i) lower = i + 1;
    }
    best.color = color;
    if (best.value == lower || node_limit == 0) {
      best.optimal = best.value == lower;
      return best;
    }
    for (int v = 0; v < n; ++v) paint(v, color[v], false);

    auto search = [&](auto&& self, int remaining, int used) -> bool {
      if (best.value == lower || used >= best.value) return true;
      if (remaining == 0) {
        best = {used, color, false};
        return true;
      }
      if (node_limit == 0) return false;
      --node_limit;
      const int v = select();
      // 新しい色は名前を入れ替えても同じなので、番号 used だけを試す。
      for (int c = 0; c <= used && c + 1 < best.value; ++c) {
        if (count[v][c]) continue;
        paint(v, c, true);
        if (!self(self, remaining - 1, std::max(used, c + 1))) return false;
        paint(v, c, false);
        if (best.value == lower || used >= best.value) break;
      }
      return true;
    };
    best.optimal = search(search, n, 0);
    return best;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::GraphColoring;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_GRAPH_COLORING_HPP
