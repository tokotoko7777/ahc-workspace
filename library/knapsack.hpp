// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/knapsack.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_KNAPSACK_HPP
#define AHC_WORKSPACE_LIBRARY_KNAPSACK_HPP

// 0/1 ナップサック。各品物は最大 1 個。重さ・容量・max_cells は非負、選べる正の価値の合計は long long 以内。
// auto r = Knapsack::solve({{2, 3}, {3, 5}, {4, 6}}, 5);  // 価値 8、重さ 5
// 候補 m 個、容量 W。m(W+1) <= min(max_cells, 16000000) なら時間・追加空間 O(n + m(W+1))。
// それ以外は価値密度順の貪欲と単品の良い方。時間 O(n + m log m)、追加空間 O(n)。0 指定で DP を省く。
#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace ahc {
class Knapsack {
 public:
  struct Item {
    long long weight;
    long long value;
  };
  struct Result {
    long long value;
    long long weight;
    std::vector<int> indices;  // 選んだ品物の入力添字。先頭は 0 番
    bool optimal;
  };

  static Result solve(const std::vector<Item>& items, long long capacity,
                      long long max_cells = 8'000'000) {
    if (max_cells < 0) throw std::invalid_argument("Knapsack requires a nonnegative limit");
    if (capacity < 0) throw std::invalid_argument("Knapsack requires nonnegative capacity");
    std::vector<int> ids;
    Result r{0, 0, {}, true};
    auto take = [&](int i) {
      r.indices.push_back(i);
      r.weight += items[i].weight;
      r.value = add(r.value, items[i].value);
    };
    long long available = capacity;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
      auto [w, v] = items[i];
      if (w < 0) throw std::invalid_argument("Knapsack requires nonnegative weights");
      if (v <= 0 || w > capacity) continue;
      if (w == 0) {
        take(i);
        continue;
      }
      ids.push_back(i);
      available = w <= available ? available - w : -1;
    }
    if (available >= 0) {  // 全候補が入る。容量が巨大でも DP は不要。
      for (int i : ids) take(i);
      return r;
    }
    const int m = static_cast<int>(ids.size());
    // W+1 や m(W+1) を直接計算すると、巨大な容量でオーバーフローし得る。
    if (capacity < std::min(max_cells, 16'000'000LL) / m) {
      const int width = static_cast<int>(capacity) + 1;
      std::vector<long long> dp(width);
      std::vector<bool> chosen(m * width);
      for (int j = 0; j < m; ++j) {
        auto [weight, value] = items[ids[j]];
        const int w = static_cast<int>(weight);
        // 降順なら同じ品物を再利用しない。復元には各段の採否を 1 ビットずつ残す。
        for (int c = width - 1; c >= w; --c) {
          const long long better = add(dp[c - w], value);
          if (better > dp[c]) {
            dp[c] = better;
            chosen[j * width + c] = true;
          }
        }
      }
      int c = width - 1;
      for (int j = m - 1; j >= 0; --j) {
        if (!chosen[j * width + c]) continue;
        take(ids[j]);
        c -= static_cast<int>(items[ids[j]].weight);
      }
      return r;
    }

    r.optimal = false;
    // 比を交差積で比較する。GNU C++23 の 128 ビット整数で丸め誤差と桁あふれを防ぐ。
    std::sort(ids.begin(), ids.end(), [&](int i, int j) {
      const auto a = items[i], b = items[j];
      const auto x = static_cast<__int128_t>(a.value) * b.weight;
      const auto y = static_cast<__int128_t>(b.value) * a.weight;
      return x != y ? x > y : i < j;
    });
    const auto fixed = r.indices.size();
    const long long base = r.value;
    int best = ids.front();
    for (int i : ids) {
      if (items[i].value > items[best].value) best = i;
      if (items[i].weight <= capacity - r.weight) take(i);
    }
    if (items[best].value > r.value - base) {
      r.indices.resize(fixed);  // 重さ 0 で価値が正の品物は残す
      r.value = base;
      r.weight = 0;
      take(best);
    }
    return r;
  }

 private:
  static long long add(long long a, long long b) {
    if (b > std::numeric_limits<long long>::max() - a)
      throw std::overflow_error("Knapsack value exceeds LLONG_MAX");
    return a + b;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::Knapsack;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_KNAPSACK_HPP
