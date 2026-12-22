// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/route-window-dp.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_ROUTE_WINDOW_DP_HPP
#define AHC_WORKSPACE_ROUTE_WINDOW_DP_HPP

#include <algorithm>
#include <bit>
#include <optional>
#include <stdexcept>
#include <vector>

namespace ahc {
// 両端を含む区間 [l,r] の最短の訪問順を求める。両端は固定、内部 k 点だけを並べ替える。
// ① RouteWindowDP dp;  // ループの外に置いて作業領域を再利用
// ② auto ans = dp.solve(route, l, r, cost);  // cost(u,v) は整数。通れなければ nullopt
// ③ if (ans && ans->cost < old_cost) ans->apply(route);  // old_cost も区間内の辺の和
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
    if (l < 0 || r < l || r >= static_cast<int>(route.size()) || r - l > 19)
      throw std::invalid_argument("RouteWindowDP: require 0 <= l <= r < size, at most 18 inner visits");
    if (l == r) return Result{0, l, {}};
    const int k = r - l - 1;
    if (!k) {
      std::optional<long long> w = cost(route[l], route[r]);
      if (!w) return std::nullopt;
      return Result{*w, l, {}};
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
      if (first) {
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
    Result ans{best, l, std::vector<int>(k)};
    unsigned s = all;
    for (int t = k - 1; t >= 0; --t) {
      ans.order[t] = route[l + 1 + last];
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
