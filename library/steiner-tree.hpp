// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/steiner-tree.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_STEINER_TREE_HPP
#define AHC_WORKSPACE_LIBRARY_STEINER_TREE_HPP

// 必須頂点（端点）を全て結ぶ最小シュタイナー木。途中の頂点を自由に使える。
// auto r = SteinerTree::grid({"...", "..."}, {{0,0},{0,2},{1,1}});
// r->value は 3、r->edges は通路を作る隣接マスのペア。連結不能なら nullopt。
// solve(n, edges, terminals) は非負重みの無向グラフ用。頂点・辺 ID は 0 始まり。
// 端点数 k が上限を超える場合は近似解。上限を 0 にすると最初から近似法を使う。
// 最適性を確認できたときだけ optimal が true。入力辺の重みの総和は LLONG_MAX 未満。
#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ahc {
class SteinerTree {
 public:
  struct Edge {
    int u, v;
    long long cost;
  };
  struct Result {
    long long value;
    std::vector<int> edge_ids;
    bool optimal;
  };
  using Cell = std::pair<int, int>;  // (行, 列)
  struct GridResult {
    long long value;
    std::vector<std::pair<Cell, Cell>> edges;
    bool optimal;
  };

 private:
  static constexpr long long inf = std::numeric_limits<long long>::max();
  struct Components {
    std::vector<int> parent;
    explicit Components(int n) : parent(n, -1) {}
    int root(int v) {
      return parent[v] < 0 ? v : parent[v] = root(parent[v]);
    }
    bool join(int u, int v) {
      u = root(u);
      v = root(v);
      if (u == v) return false;
      if (parent[u] > parent[v]) std::swap(u, v);
      parent[u] += parent[v];
      parent[v] = u;
      return true;
    }
  };

  int n;
  const std::vector<Edge>& edges;
  std::vector<std::vector<int>> adj;
  std::vector<int> terminal;
  std::vector<char> required, used;

  SteinerTree(int count, const std::vector<Edge>& es, const std::vector<int>& ts)
      : n(count), edges(es), adj(n), required(n), used(edges.size()) {
    auto check = [&](int v) {
      if (v < 0 || v >= n) throw std::invalid_argument("SteinerTree: vertex");
    };
    for (int v : ts) {
      check(v);
      if (!required[v]) terminal.push_back(v);
      required[v] = true;
    }
    long long sum = 0;
    for (int i = 0; i < static_cast<int>(edges.size()); ++i) {
      const auto [u, v, w] = edges[i];
      check(u);
      check(v);
      if (w < 0) throw std::invalid_argument("SteinerTree: negative edge");
      if (w >= inf - sum) throw std::overflow_error("SteinerTree: cost sum");
      sum += w;
      adj[u].push_back(i);
      adj[v].push_back(i);
    }
  }

  int other(int id, int v) const {
    return edges[id].u == v ? edges[id].v : edges[id].u;
  }

  // 各頂点を初期距離付きの始点にする。正の parent は直前の辺 ID + 1。
  // 0 コスト辺でも親が循環しないよう、等距離なら先に決めた親を残す。
  void propagate(long long* dist, int* parent, int* owner = nullptr) const {
    using Entry = std::pair<long long, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> q;
    for (int v = 0; v < n; ++v)
      if (dist[v] < inf) q.emplace(dist[v], v);
    while (!q.empty()) {
      auto [d, v] = q.top();
      q.pop();
      if (d != dist[v]) continue;
      for (int i : adj[v]) {
        int u = other(i, v);
        if (edges[i].cost >= dist[u] - d) continue;
        dist[u] = d + edges[i].cost;
        parent[u] = i + 1;
        if (owner) owner[u] = owner[v];
        q.emplace(dist[u], u);
      }
    }
  }

  // 端点を 1 つ根に固定。dp[mask][v] は mask 内の端点と v を結ぶ最小費用。
  // まず v で 2 本の木を合流し、次に v から先の経路を多始点 Dijkstra で延ばす。
  // b = k-1。時間 O(3^b n + 2^b (n+m) log(n+m))、空間 O(2^b n + m)。
  bool exact(int masks) {
    const std::size_t stride = n;
    const int root = terminal.back();
    std::vector<long long> dp(masks * stride, inf);
    std::vector<int> parent(masks * stride);  // 負なら分割した片方の mask の符号反転
    for (int i = 0; i + 1 < static_cast<int>(terminal.size()); ++i)
      dp[(1 << i) * stride + terminal[i]] = 0;
    for (int s = 1; s < masks; ++s) {
      auto* row = dp.data() + s * stride;
      auto* prev = parent.data() + s * stride;
      for (int a = (s - 1) & s; a; a = (a - 1) & s) {
        int b = s ^ a;
        if (a > b) continue;
        const auto* x = dp.data() + a * stride;
        const auto* y = dp.data() + b * stride;
        for (int v = 0; v < n; ++v) {
          if (x[v] >= row[v] - y[v]) continue;  // 重なる経路の足し算であふれさせない
          row[v] = x[v] + y[v];
          prev[v] = -a;
        }
      }
      propagate(row, prev);
      if (row[root] == inf) return false;
    }
    std::vector<std::pair<int, int>> pending{{masks - 1, root}};
    while (!pending.empty()) {
      auto [s, v] = pending.back();
      pending.pop_back();
      int p = parent[s * stride + v];
      if (p < 0) {
        pending.emplace_back(-p, v);
        pending.emplace_back(s ^ (-p), v);
      } else if (p > 0) {
        used[p - 1] = true;
        pending.emplace_back(s, other(p - 1, v));
      }
    }
    return true;
  }

  // 多始点 Dijkstra 1 回で各端点の領域を作る。領域をまたぐ辺と両側の
  // 最短経路をまとめて 1 本の候補とし、Kruskal 法で端点を全て結ぶ。
  // 時間 O((n+m) log(n+m))、空間 O(n+m)。既に採用した経路はたどり直さない。
  bool approximate() {
    std::vector<int> owner(n, -1), parent(n);
    std::vector<long long> dist(n, inf);
    for (int t : terminal) {
      owner[t] = t;
      dist[t] = 0;
    }
    propagate(dist.data(), parent.data(), owner.data());
    std::vector<std::pair<long long, int>> links;
    for (int i = 0; i < static_cast<int>(edges.size()); ++i) {
      const auto [u, v, w] = edges[i];
      if (owner[u] != owner[v]) links.emplace_back(dist[u] + w + dist[v], i);
    }
    std::sort(links.begin(), links.end());
    auto add_path = [&](int v) {
      while (parent[v] && !used[parent[v] - 1]) {
        int id = parent[v] - 1;
        used[id] = true;
        v = other(id, v);
      }
    };
    Components components(n);
    int remaining = static_cast<int>(terminal.size()) - 1;
    for (auto [cost, id] : links) {
      const auto [u, v, w] = edges[id];
      if (!components.join(owner[u], owner[v])) continue;
      used[id] = true;
      add_path(u);
      add_path(v);
      if (--remaining == 0) return true;
    }
    return false;
  }

  // 復元した経路の和集合から閉路と不要な葉を落とし、辺を重複なく数える。
  Result finish(bool optimal) {
    Components components(n);
    std::vector<int> degree(n);
    for (int i = 0; i < static_cast<int>(edges.size()); ++i) {
      if (!used[i]) continue;
      const auto [u, v, w] = edges[i];
      if (!components.join(u, v)) {
        used[i] = false;
        continue;
      }
      ++degree[u];
      ++degree[v];
    }
    std::queue<int> q;
    for (int v = 0; v < n; ++v)
      if (degree[v] == 1 && !required[v]) q.push(v);
    while (!q.empty()) {
      int v = q.front();
      q.pop();
      for (int i : adj[v]) {
        if (!used[i]) continue;
        int u = other(i, v);
        used[i] = false;
        if (--degree[u] == 1 && !required[u]) q.push(u);
        break;
      }
    }
    Result r{0, {}, optimal};
    for (int i = 0; i < static_cast<int>(edges.size()); ++i) {
      if (!used[i]) continue;
      r.edge_ids.push_back(i);
      r.value += edges[i].cost;
    }
    return r;
  }

 public:
  static std::optional<Result> solve(int n, const std::vector<Edge>& edges,
                                     const std::vector<int>& terminals,
                                     int exact_limit = 10) {
    if (n < 0 || exact_limit < 0 || edges.size() > std::numeric_limits<int>::max())
      throw std::invalid_argument("SteinerTree: size or limit");
    SteinerTree problem(n, edges, terminals);
    int k = static_cast<int>(problem.terminal.size());
    if (k <= 1) return Result{0, {}, true};
    // DP 表は最大 400 万状態、端点数の上限を上げても 14 個まで。
    if (k <= exact_limit && k <= 14 && n <= 4'000'000 / (1 << (k - 1))) {
      if (!problem.exact(1 << (k - 1))) return std::nullopt;
      return problem.finish(true);
    }
    if (!problem.approximate()) return std::nullopt;
    return problem.finish(k == 2);  // 端点が 2 個なら最短路
  }

  // '#' は壁。それ以外のマスの上下左右を費用 1 で結ぶ。壁上の端点は入力エラー。
  static std::optional<GridResult> grid(const std::vector<std::string>& board,
                                        const std::vector<Cell>& terminals,
                                        int exact_limit = 10) {
    const std::size_t width = board.empty() ? 0 : board.front().size();
    constexpr std::size_t max_n = std::numeric_limits<int>::max();
    if (board.size() > max_n || width > max_n ||
        (width && board.size() > max_n / width))
      throw std::invalid_argument("SteinerTree: grid size");
    const int h = static_cast<int>(board.size()), w = static_cast<int>(width);
    std::vector<int> id(h * w, -1), ts;
    std::vector<Cell> cells;
    std::vector<Edge> edges;
    for (int y = 0; y < h; ++y) {
      if (board[y].size() != width) throw std::invalid_argument("SteinerTree: ragged grid");
      for (int x = 0; x < w; ++x) {
        if (board[y][x] == '#') continue;
        int p = y * w + x, v = static_cast<int>(cells.size());
        id[p] = v;
        cells.emplace_back(y, x);
        if (y && id[p - w] >= 0) edges.push_back({id[p - w], v, 1});
        if (x && id[p - 1] >= 0) edges.push_back({id[p - 1], v, 1});
      }
    }
    for (auto [y, x] : terminals) {
      if (y < 0 || y >= h || x < 0 || x >= w || id[y * w + x] < 0)
        throw std::invalid_argument("SteinerTree: grid terminal");
      ts.push_back(id[y * w + x]);
    }
    auto result = solve(static_cast<int>(cells.size()), edges, ts, exact_limit);
    if (!result) return std::nullopt;
    GridResult r{result->value, {}, result->optimal};
    for (int i : result->edge_ids)
      r.edges.emplace_back(cells[edges[i].u], cells[edges[i].v]);
    return r;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::SteinerTree;
#endif
#endif  // AHC_WORKSPACE_LIBRARY_STEINER_TREE_HPP
