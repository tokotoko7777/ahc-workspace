// Source: https://github.com/tokotoko7777/ahc-workspace/blob/fbfbe26165951da3b97c5783e8561213305c8fbe/library/route-merge-dp.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_ROUTE_MERGE_DP_HPP
#define AHC_WORKSPACE_ROUTE_MERGE_DP_HPP

#include <array>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace ahc {
// 2 列の内部順をそれぞれ守りながら、始点から終点までの有向費用を最小化する。
// ① RouteMergeDP dp;  // 反復の外に置く
// ② auto ans = dp.solve(start, a, b, goal, cost);  // cost(u,v) は整数、禁止辺は nullopt
// ③ if (ans) ...  // ans->order は両端を除く訪問列、ans->cost は両端までの費用
// 費用と部分和は long long の範囲内。時間と復元用メモリは O((|a|+1)(|b|+1))。
class RouteMergeDP {
  using CostValue = std::optional<long long>;
  using Cell = std::array<CostValue, 2>;
  std::vector<Cell> row_;
  std::vector<CostValue> along_b_;
  std::vector<std::array<unsigned char, 2>> prev_;

 public:
  struct Result {
    long long cost;
    std::vector<int> order;
    std::string source;  // order[t] を取り出した列 'A' か 'B'。同じ ID も区別する
  };

  template<class Cost>
  std::optional<Result> solve(int start, const std::vector<int>& a,
      const std::vector<int>& b, int goal, Cost&& cost) {
    const std::size_t n = a.size(), m = b.size(), width = m + 1;
    if (n == 0 && m == 0) {
      CostValue direct = cost(start, goal);
      if (!direct) return std::nullopt;
      return Result{*direct, {}, {}};
    }
    if (n + 1 > prev_.max_size() / width) throw std::length_error("RouteMergeDP: table");
    prev_.resize((n + 1) * width);
    row_.resize(width);
    // 同じ列を続けて取る費用は、もう一方の列から何個取ったかによらない。
    along_b_.resize(width);
    for (std::size_t j = 1; j <= m; ++j)
      along_b_[j] = cost(j == 1 ? start : b[j-2], b[j-1]);

    // (i,j) は A を i 個、B を j 個使った状態。末尾が A と B の場合を分ける。
    row_[0] = {0LL, 0LL};  // 最初の 1 個はどちらの列からでも取れる
    for (std::size_t i = 0; i <= n; ++i) {
      CostValue along_a;
      if (i) along_a = cost(i == 1 ? start : a[i-2], a[i-1]);
      for (std::size_t j = 0; j <= m; ++j) {
        if (!i && !j) continue;
        Cell next{};
        auto relax = [&](int end, int last, CostValue prefix, CostValue edge) {
          if (!prefix || !edge) return;
          long long d = *prefix + *edge;
          if (!next[end] || d < *next[end]) {
            next[end] = d;
            prev_[i * width + j][end] = static_cast<unsigned char>(last);
          }
        };
        // row_[j] はまだ前の行、row_[j-1] は今の行の左隣。
        if (i) {
          relax(0, 0, row_[j][0], along_a);
          if (j) relax(0, 1, row_[j][1], cost(b[j-1], a[i-1]));
        }
        if (j) {
          if (i) relax(1, 0, row_[j-1][0], cost(a[i-1], b[j-1]));
          relax(1, 1, row_[j-1][1], along_b_[j]);
        }
        row_[j] = next;
      }
    }

    int last = -1;
    long long best = 0;
    for (int side = 0; side < 2; ++side) {
      if (!row_[m][side]) continue;
      CostValue edge = cost(side == 0 ? a.back() : b.back(), goal);
      if (!edge) continue;
      long long d = *row_[m][side] + *edge;
      if (last < 0 || d < best) {
        best = d;
        last = side;
      }
    }
    if (last < 0) return std::nullopt;
    Result ans{best, std::vector<int>(n+m), std::string(n+m, 'A')};
    std::size_t i = n, j = m;
    for (std::size_t k = n + m; k > 0; --k) {
      int p = prev_[i * width + j][last];
      ans.source[k-1] = last == 0 ? 'A' : 'B';
      ans.order[k-1] = last == 0 ? a[--i] : b[--j];
      last = p;
    }
    return ans;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::RouteMergeDP;
#endif
#endif  // AHC_WORKSPACE_ROUTE_MERGE_DP_HPP
