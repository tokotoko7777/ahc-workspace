// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/maximum-clique.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_MAXIMUM_CLIQUE_HPP
#define AHC_WORKSPACE_LIBRARY_MAXIMUM_CLIQUE_HPP

// 無向グラフの最大クリーク。辺は同時に選べる組。頂点は [0,n)、自己ループと重複は無視。
// auto r = MaximumClique::solve(4, {{0, 1}, {1, 2}, {0, 2}, {2, 3}});  // r.value == 3
// W = ceil(n/64)。初期解 O(m + n log n + nW)、探索 1 節点 O(nW)、最悪は指数時間。
// 再帰深さは最大 n、作業領域 O(n^2)。node_limit = 0 なら次数順の貪欲解だけを返す。
#include <algorithm>
#include <bit>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ahc {
class MaximumClique {
 public:
  struct Result {
    int value = 0;
    std::vector<int> vertices;  // 選んだ頂点の元の番号
    bool optimal = false;       // これ以上大きなクリークがないと証明できた
  };

  static Result solve(int n, const std::vector<std::pair<int, int>>& edges,
                      long long node_limit = 100000) {
    if (n < 0 || node_limit < 0) throw std::invalid_argument("MaximumClique: size or limit");
    using Word = std::uint64_t;
    using Bits = std::vector<Word>;
    const int width = n / 64 + (n % 64 != 0);
    std::vector<Bits> adj(n, Bits(width));
    auto bit = [](int v) { return Word{1} << (v % 64); };
    std::vector<int> degree(n), order(n);
    for (auto [u, v] : edges) {
      if (u < 0 || u >= n || v < 0 || v >= n) throw std::invalid_argument("MaximumClique: vertex");
      if (u == v || (adj[u][v / 64] & bit(v))) continue;
      adj[u][v / 64] |= bit(v);
      adj[v][u / 64] |= bit(u);
      ++degree[u];
      ++degree[v];
    }
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int u, int v) {
      return degree[u] != degree[v] ? degree[u] > degree[v] : u < v;
    });
    Bits all(width);
    for (int v : order) all[v / 64] |= bit(v);
    Result best;
    Bits possible = all;
    for (int v : order) {
      if (!(possible[v / 64] & bit(v))) continue;
      best.vertices.push_back(v);
      for (int j = 0; j < width; ++j) possible[j] &= adj[v][j];
    }
    best.value = static_cast<int>(best.vertices.size());

    std::vector<int> clique;
    auto search = [&](auto&& self, Bits candidates) -> bool {
      const int size = static_cast<int>(clique.size());
      int left = 0;
      for (Word x : candidates) left += std::popcount(x);
      if (size + left <= best.value) return true;
      if (node_limit == 0) return false;
      --node_limit;

      // 互いに隣接しない頂点を 1 色ずつ取り出す。各色から選べるのは高々 1 頂点。
      std::vector<std::pair<int, int>> colored;
      colored.reserve(left);
      Bits uncolored = candidates;
      for (int color = 1; left > 0; ++color) {
        Bits available = uncolored;
        for (int i = 0; i < width; ++i) {
          while (available[i]) {
            const int v = i * 64 + std::countr_zero(available[i]);
            colored.emplace_back(v, color);
            --left;
            uncolored[i] &= ~bit(v);
            available[i] &= ~bit(v);
            for (int j = i; j < width; ++j) available[j] &= ~adj[v][j];
          }
        }
      }

      // 末尾から候補を消すと、残った候補全体の色数がそのまま追加数の上界になる。
      while (!colored.empty()) {
        const auto [v, bound] = colored.back();
        if (size + bound <= best.value) break;
        colored.pop_back();
        candidates[v / 64] &= ~bit(v);
        clique.push_back(v);
        if (size + 1 > best.value) best = {size + 1, clique, false};
        Bits next = candidates;
        for (int j = 0; j < width; ++j) next[j] &= adj[v][j];
        if (!self(self, std::move(next))) return false;
        clique.pop_back();
      }
      return true;
    };
    best.optimal = search(search, std::move(all));
    return best;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::MaximumClique;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_MAXIMUM_CLIQUE_HPP
