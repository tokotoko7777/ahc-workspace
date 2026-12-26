// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/max-cut.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_MAX_CUT_HPP
#define AHC_WORKSPACE_LIBRARY_MAX_CUT_HPP

// 頂点 [0,n) を 2 組に分け、組をまたぐ無向辺の重みの和を最大化。片方が空でもよい。
// auto r = MaxCut::solve(3, {{0, 1, 2}, {1, 2, 3}, {2, 0, 4}});  // r.value == 7
// 重みは非負で総和が long long に収まること。多重辺は全て加算し、自己ループは無視。
// 初期解 O(m + n log n)、作業領域 O(n + m)。探索木は最大 O(2^n) 節点。
// 1 回の分岐・巻き戻しは O(1 + 頂点の次数)、解の保存は O(n)。node_limit = 0 なら貪欲法のみ。
#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

namespace ahc {
class MaxCut {
 public:
  using Edge = std::tuple<int, int, long long>;  // 両端 u, v と重み w
  struct Result {
    long long value = 0;
    std::vector<int> side;  // 頂点 v が属する組 side[v] は 0 または 1
    bool optimal = false;   // これより重いカットがないと証明できた
  };

  static Result solve(int n, const std::vector<Edge>& edges, long long node_limit = 100000) {
    if (n < 0 || node_limit < 0) throw std::invalid_argument("MaxCut: size or limit");
    std::vector<std::vector<std::pair<int, long long>>> adj(n);
    std::vector<long long> degree(n);
    long long total = 0;
    for (auto [u, v, w] : edges) {
      if (u < 0 || u >= n || v < 0 || v >= n || w < 0)
        throw std::invalid_argument("MaxCut: invalid edge");
      if (u == v || w == 0) continue;
      if (w > std::numeric_limits<long long>::max() - total)
        throw std::overflow_error("MaxCut: weight sum");
      total += w;
      adj[u].emplace_back(v, w);
      adj[v].emplace_back(u, w);
      degree[u] += w;
      degree[v] += w;
    }
    std::vector<int> order, side(n, 0);
    for (int v = 0; v < n; ++v) {
      if (degree[v] == 0) continue;
      order.push_back(v);
      side[v] = -1;
    }
    std::sort(order.begin(), order.end(), [&](int u, int v) {
      return degree[u] != degree[v] ? degree[u] > degree[v] : u < v;
    });

    // 重み付き次数の大きい順に、既に置いた頂点とのカットが増える方を選ぶ。
    Result best{0, side, false};
    for (int v : order) {
      long long weight[2]{};
      for (auto [u, w] : adj[v]) {
        if (best.side[u] != -1) weight[best.side[u]] += w;
      }
      best.side[v] = weight[0] > weight[1];
      best.value += std::max(weight[0], weight[1]);
    }
    // 正の差分だけ採用。改良を繰り返す時間を一定の走査回数で制限する。
    for (int pass = 0; node_limit > 0 && pass < 8; ++pass) {
      bool changed = false;
      for (int v : order) {
        long long gain = 0;
        for (auto [u, w] : adj[v]) gain += best.side[u] == best.side[v] ? w : -w;
        if (gain <= 0) continue;
        best.side[v] ^= 1;
        best.value += gain;
        changed = true;
      }
      if (!changed) break;
    }

    // 未配置の v から配置済みの各組への重みを保持。小さい方の重みは必ず失う。
    // 上界は全重みから、同じ組に確定した辺と未配置頂点ごとの損失下限を引いた値。
    std::vector<std::array<long long, 2>> attached(n);
    auto loss = [&](int v) { return std::min(attached[v][0], attached[v][1]); };
    struct Frame {
      long long upper;
      int tried;
    };
    std::vector<Frame> stack{{total, 0}};
    while (!stack.empty()) {
      Frame& f = stack.back();
      const auto depth = stack.size() - 1;
      if (depth == order.size() && f.upper > best.value) best = {f.upper, side, false};
      // 全ての組を反転しても同じなので、先頭頂点は組 0 に固定。
      if (f.upper <= best.value || f.tried == (depth == 0 ? 1 : 2)) {
        stack.pop_back();
        if (depth > 0) {
          const int v = order[depth - 1];
          for (auto [u, w] : adj[v]) {
            if (side[u] == -1) attached[u][side[v]] -= w;
          }
          side[v] = -1;
        }
        continue;
      }
      if (f.tried == 0) {
        if (node_limit == 0) return best;
        --node_limit;
      }
      const int v = order[depth];
      const int first = attached[v][0] > attached[v][1];
      const int s = f.tried++ == 0 ? first : 1 - first;
      side[v] = s;
      long long upper = f.upper - (attached[v][s] - loss(v));
      for (auto [u, w] : adj[v]) {
        if (side[u] != -1) continue;
        const auto old = loss(u);
        attached[u][s] += w;
        upper -= loss(u) - old;
      }
      stack.push_back({upper, 0});
    }
    best.optimal = true;
    return best;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::MaxCut;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_MAX_CUT_HPP
