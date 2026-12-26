// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/traveling-salesman.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_TRAVELING_SALESMAN_HPP
#define AHC_WORKSPACE_LIBRARY_TRAVELING_SALESMAN_HPP

// 対称巡回セールスマン。cost は対角 0、非負の n×n 対称行列。三角不等式は不要。
// n × 最大費用は long long 以内。exact_limit は非負。
// auto r = TravelingSalesman::solve(cost);  // r.tour の末尾から 0 へ戻る費用も r.value に含む
// n <= min(exact_limit, 20) で Held–Karp 法。時間 O(n² 2^n)、追加空間 O(n 2^n)。
// それ以外は最近挿入法と最大 12 回の 2-opt。時間 O(n²)、追加空間 O(n)。0 指定で DP を省く。
#include <algorithm>
#include <bit>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ahc {
class TravelingSalesman {
  using Matrix = std::vector<std::vector<long long>>;

 public:
  struct Result {
    long long value;
    std::vector<int> tour;  // 0 から始まる [0,n) の順列。終点の 0 は省略
    bool optimal;
  };

  static Result solve(const Matrix& cost, int exact_limit = 18) {
    if (exact_limit < 0) throw std::invalid_argument("TravelingSalesman requires a nonnegative limit");
    if (cost.empty()) return {0, {}, true};
    const int n = static_cast<int>(cost.size());
    for (int i = 0; i < n; ++i) {
      if (cost[i].size() != cost.size() || cost[i][i] != 0)
        throw std::invalid_argument("TravelingSalesman requires a square matrix with zero diagonal");
      for (int j = 0; j < i; ++j) {
        if (cost[i][j] < 0 || cost[i][j] != cost[j][i])
          throw std::invalid_argument("TravelingSalesman requires symmetric nonnegative costs");
        // n 本の合計と、挿入・交換で使う 2 辺の合計を long long に収める。
        if (cost[i][j] > std::numeric_limits<long long>::max() / n)
          throw std::overflow_error("TravelingSalesman requires n * max(cost) <= LLONG_MAX");
      }
    }
    if (n == 1) return {0, {0}, true};
    if (n <= std::min(exact_limit, 20)) return exact(cost);
    return heuristic(cost);
  }

 private:
  static Result exact(const Matrix& cost) {
    const int m = static_cast<int>(cost.size()) - 1;
    const unsigned all = (1u << m) - 1;
    // bit j は都市 j+1。dp[s,j] は j+1 から始め、集合 s をちょうど通って 0 へ戻る最小費用。
    std::vector<long long> dp((all + 1) * m);
    auto next = [&](int from, unsigned rest) {
      if (!rest) return std::pair{cost[from][0], 0};
      long long best = 0;
      int city = 0;
      for (unsigned t = rest; t; t &= t - 1) {
        const int j = std::countr_zero(t);
        const long long d = cost[from][j + 1] + dp[rest * m + j];
        if (!city || d < best) best = d, city = j + 1;
      }
      return std::pair{best, city};
    };
    for (unsigned s = 1; s <= all; ++s) {
      for (unsigned t = s; t; t &= t - 1) {
        const int j = std::countr_zero(t);
        dp[s * m + j] = next(j + 1, s ^ (1u << j)).first;
      }
    }
    // 同じ遷移をたどり直せば、全状態の復元先を保存しなくてよい。
    Result r{next(0, all).first, {0}, true};
    for (unsigned s = all; s;) {
      const int v = next(r.tour.back(), s).second;
      r.tour.push_back(v);
      s ^= 1u << (v - 1);
    }
    return r;
  }

  static Result heuristic(const Matrix& cost) {
    const int n = static_cast<int>(cost.size());
    std::vector<int> tour{0};
    std::vector<bool> used(n);
    used[0] = true;
    std::vector<long long> nearest = cost[0];
    for (int k = 1; k < n; ++k) {
      // 閉路に最も近い未訪問都市 v を、費用の増分が最小の辺に挿入する。
      int v = -1;
      for (int i = 1; i < n; ++i)
        if (!used[i] && (v < 0 || nearest[i] < nearest[v])) v = i;
      int after = 0;
      long long best = 0;
      for (int i = 0; i < k; ++i) {
        const int a = tour[i], b = tour[(i + 1) % k];
        const long long delta = cost[a][v] + cost[v][b] - cost[a][b];
        if (i == 0 || delta < best) best = delta, after = i;
      }
      tour.insert(tour.begin() + after + 1, v);
      used[v] = true;
      for (int i = 1; i < n; ++i) nearest[i] = std::min(nearest[i], cost[v][i]);
    }
    // 対称なので区間反転の差は両端の 2 辺だけで分かる。
    for (int step = 0; step < 12; ++step) {
      long long best = 0;
      int l = 0, r = 0;
      for (int i = 1; i < n - 1; ++i) {
        const int a = tour[i - 1], b = tour[i];
        for (int j = i + 1; j < n; ++j) {
          const int c = tour[j], d = tour[(j + 1) % n];
          const long long delta = cost[a][c] + cost[b][d] - cost[a][b] - cost[c][d];
          if (delta < best) best = delta, l = i, r = j;
        }
      }
      if (best == 0) break;
      std::reverse(tour.begin() + l, tour.begin() + r + 1);
    }
    long long value = 0;
    for (int i = 0; i < n; ++i) value += cost[tour[i]][tour[(i + 1) % n]];
    return {value, std::move(tour), false};
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::TravelingSalesman;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_TRAVELING_SALESMAN_HPP
