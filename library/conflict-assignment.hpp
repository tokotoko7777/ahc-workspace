// Source: https://github.com/tokotoko7777/ahc-workspace/blob/fbfbe26165951da3b97c5783e8561213305c8fbe/library/conflict-assignment.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_CONFLICT_ASSIGNMENT_HPP
#define AHC_WORKSPACE_CONFLICT_ASSIGNMENT_HPP

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ahc {
// 小さい割当を最小費用で修復する。各行に 1 列、列は重複不可。行間の競合も指定可能。
// ① ConflictAssignment a(n, m);  // 列数は 64 以下。最初は全て不可
// ② a.allow(i, c, cost);  // 許す (行,列) ごとに。負の費用も可
// ③ a.forbid_pair(i, c, j, d);  // i→c と j→d を同時に使えない
// ④ auto r = a.solve(5000);  // r.cost があれば r.column は合法。r.complete なら探索完了
// 行ごとの費用の任意の部分和を long long に収める。最悪は全順列を探索する。
class ConflictAssignment {
  using Mask = std::uint64_t;
  int n_, m_;
  std::vector<Mask> allowed_, banned_;
  std::vector<long long> cost_;
  static Mask bit(int c) { return Mask{1} << c; }
  int index(int i, int c) const {
    assert(0 <= i && i < n_ && 0 <= c && c < m_);
    return i * m_ + c;
  }

 public:
  struct Result {
    std::optional<long long> cost;
    std::vector<int> column;
    std::uint64_t nodes = 0;
    bool complete = true;
  };

  ConflictAssignment(int n, int m) : n_(n), m_(m) {
    if (n < 0 || n > 64 || m < 0 || m > 64)
      throw std::invalid_argument("ConflictAssignment: require 0..64 rows and columns");
    allowed_.resize(n);
    cost_.resize(n * m);
    banned_.resize(n * m * n);
  }

  void allow(int i, int c, long long cost) {
    cost_[index(i, c)] = cost;
    allowed_[i] |= bit(c);
  }
  void forbid_pair(int i, int c, int j, int d) {
    assert(i != j);
    const int a = index(i, c), b = index(j, d);
    banned_[a * n_ + j] |= bit(d);
    banned_[b * n_ + i] |= bit(c);
  }

  Result solve(std::uint64_t limit = std::numeric_limits<std::uint64_t>::max()) const {
    Result best;
    if (n_ > m_) return best;
    std::vector<std::vector<std::pair<long long,int>>> order(n_);
    for (int i = 0; i < n_; ++i) {
      order[i].reserve(std::popcount(allowed_[i]));
      for (Mask s = allowed_[i]; s; s &= s - 1) {
        int c = std::countr_zero(s);
        order[i].emplace_back(cost_[index(i, c)], c);
      }
      std::sort(order[i].begin(), order[i].end());
    }
    // 各深さの候補集合を保存。戻るときの復元操作は不要。
    std::vector<Mask> live((n_ + 1) * n_);
    std::copy(allowed_.begin(), allowed_.end(), live.begin());
    std::vector<int> x(n_, -1);
    auto dfs = [&](auto&& self, int depth, long long sum) -> void {
      if (best.nodes == limit) {
        best.complete = false;
        return;
      }
      ++best.nodes;
      if (depth == n_) {
        if (!best.cost || sum < *best.cost) {
          best.cost = sum;
          best.column = x;
        }
        return;
      }
      Mask* row = live.data() + depth * n_;
      int p = -1, fewest = 65;
      long long lower = sum, cheapest = 0;
      Mask available = 0;
      for (int i = 0; i < n_; ++i) if (x[i] < 0) {
        if (!row[i]) return;
        available |= row[i];
        int count = std::popcount(row[i]);
        if (count < fewest) {
          fewest = count;
          p = i;
        }
        // 残りの行が独立に最安の列を取れたと仮定した下界。
        for (auto [w, c] : order[i]) if (row[i] & bit(c)) {
          lower += w;
          if (i == p) cheapest = w;
          break;
        }
      }
      if (std::popcount(available) < n_ - depth) return;
      // この行を選び直した下界も費用順に増える。以降の枝を一括で捨てる。
      for (auto [w, c] : order[p]) if (row[p] & bit(c)) {
        if (best.cost && lower - cheapest + w >= *best.cost) break;
        int a = index(p, c);
        x[p] = c;
        for (int j = 0; j < n_; ++j)
          row[n_ + j] = row[j] & ~(bit(c) | banned_[a * n_ + j]);
        self(self, depth + 1, sum + w);
        x[p] = -1;
        if (!best.complete) return;
      }
    };
    dfs(dfs, 0, 0);
    return best;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::ConflictAssignment;
#endif
#endif  // AHC_WORKSPACE_CONFLICT_ASSIGNMENT_HPP
