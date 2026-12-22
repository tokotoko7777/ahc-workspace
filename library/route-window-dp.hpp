// Source: https://github.com/tokotoko7777/ahc-workspace/blob/fbfbe26165951da3b97c5783e8561213305c8fbe/library/route-window-dp.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_ROUTE_WINDOW_DP_HPP
#define AHC_WORKSPACE_ROUTE_WINDOW_DP_HPP

#include <algorithm>
#include <bit>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace ahc {
// 両端を含む区間 [l,r] の最短の訪問順を求める。両端は固定、内部 k 点だけを並べ替える。
// ① RouteWindowDP dp;  // ループの外に置いて作業領域を再利用
// ② auto ans = dp.solve(route, l, r, cost);  // cost(u,v) は整数。通れなければ nullopt
// ③ if (ans && ans->cost < old_cost) ans->apply(route);  // old_cost も区間内の辺の和
// 先行制約があるときは solve_before(route, l, r, before, cost)。before は元の位置の組。
// O(k² 2^k) 時間、O(k 2^k) 空間。辺の費用は固定で、部分和を含め long long に収める。
class RouteWindowDP {
  std::vector<long long> dp_;
  std::vector<signed char> prev_;  // -2 は未到達、-1 は左端から直接来た

 public:
  struct Result {
    long long cost;
    int left;
    std::vector<int> order;  // 内側の頂点 ID。重複する ID も出現回数を保つ
    void apply(std::vector<int>& route) const {
      std::copy(order.begin(), order.end(), route.begin() + left + 1);
    }
  };

  template<class Cost>
  std::optional<Result> solve(const std::vector<int>& route, int l, int r, Cost&& cost) {
    return run<Result>(route, l, r, {}, cost);
  }

  struct OrderedResult : Result {
    std::vector<int> positions;  // order[t] の変更前の絶対位置。重複 ID の訪問も区別
  };

  // (a,b) は「元の route[a] の訪問を route[b] より先にする」。区間外の組も検査。
  template<class Cost>
  std::optional<OrderedResult> solve_before(const std::vector<int>& route, int l, int r,
      const std::vector<std::pair<int,int>>& before, Cost&& cost) {
    return run<OrderedResult>(route, l, r, before, cost);
  }

 private:
  template<class Answer, class Cost>
  std::optional<Answer> run(const std::vector<int>& route, int l, int r,
      const std::vector<std::pair<int,int>>& before, Cost& cost) {
    if (l < 0 || r < l || r >= static_cast<int>(route.size()) || r - l > 19)
      throw std::invalid_argument("RouteWindowDP: require 0 <= l <= r < size, at most 18 inner visits");
    constexpr bool ordered = std::is_same_v<Answer, OrderedResult>;
    unsigned need[18]{};  // 内側の各訪問に必要な先行訪問の集合
    if constexpr (ordered) {
      bool possible = true;
      for (auto [a,b] : before) {
        if (a < 0 || b < 0 || a >= static_cast<int>(route.size()) || b >= static_cast<int>(route.size()))
          throw std::invalid_argument("RouteWindowDP: invalid precedence position");
        if (l < a && a < r && l < b && b < r)
          need[b-l-1] |= 1u << (a-l-1);
        else if (a >= b)
          possible = false;  // 片方でも固定なら相対順は変わらない
      }
      if (!possible) return std::nullopt;
    }
    Answer ans{};
    ans.left = l;
    if (l == r) return ans;
    const int k = r - l - 1;
    if (!k) {
      std::optional<long long> w = cost(route[l], route[r]);
      if (!w) return std::nullopt;
      ans.cost = *w;
      return ans;
    }
    const unsigned all = (1u << k) - 1;
    dp_.resize((all + 1) * k);
    prev_.assign(dp_.size(), -2);

    // 内部の各位置を別のビットとする。各有向辺の費用は 1 回だけ取り出す。
    long long w[18][18];
    unsigned to[18]{};
    for (int i = 0; i < k; ++i) {
      int u = route[l + 1 + i];
      std::optional<long long> first = cost(route[l], u);
      if (first && (!ordered || !need[i])) {
        unsigned at = (1u << i) * k + i;
        dp_[at] = *first;
        prev_[at] = -1;
      }
      for (int j = 0; j < k; ++j) if (j != i) {
        std::optional<long long> e = cost(u, route[l + 1 + j]);
        if (e) {
          w[i][j] = *e;
          to[i] |= 1u << j;
        }
      }
    }

    // (訪問済み集合 s, 最後の位置 i) から未訪問の j を 1 個追加する。
    for (unsigned s = 1; s < all; ++s) {
      for (unsigned ends = s; ends; ends &= ends - 1) {
        int i = std::countr_zero(ends);
        unsigned from = s * k + i;
        if (prev_[from] == -2) continue;
        for (unsigned rest = to[i] & ~s; rest; rest &= rest - 1) {
          int j = std::countr_zero(rest);
          if (ordered && (need[j] & ~s)) continue;
          unsigned at = (s | (1u << j)) * k + j;
          long long d = dp_[from] + w[i][j];
          if (prev_[at] == -2 || d < dp_[at]) {
            dp_[at] = d;
            prev_[at] = static_cast<signed char>(i);
          }
        }
      }
    }

    int last = -1;
    long long best = 0;
    for (int i = 0; i < k; ++i) {
      if (prev_[all * k + i] == -2) continue;
      std::optional<long long> end = cost(route[l + 1 + i], route[r]);
      if (!end) continue;
      long long d = dp_[all * k + i] + *end;
      if (last < 0 || d < best) {
        best = d;
        last = i;
      }
    }
    if (last < 0) return std::nullopt;
    ans.cost = best;
    ans.order.resize(k);
    if constexpr (ordered) ans.positions.resize(k);
    unsigned s = all;
    for (int t = k - 1; t >= 0; --t) {
      ans.order[t] = route[l + 1 + last];
      if constexpr (ordered) ans.positions[t] = l + 1 + last;
      int p = prev_[s * k + last];
      s ^= 1u << last;
      last = p;
    }
    return ans;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::RouteWindowDP;
#endif
#endif  // AHC_WORKSPACE_ROUTE_WINDOW_DP_HPP
