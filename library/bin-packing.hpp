// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/bin-packing.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_BIN_PACKING_HPP
#define AHC_WORKSPACE_LIBRARY_BIN_PACKING_HPP

// 同じ容量の箱に荷物を分割せずに詰め、使う箱の数を最小化。
// auto r = BinPacking::solve({6, 5, 3, 2, 2, 2}, 10);  // r->value == 2
// 容量は正、サイズは非負の整数。容量を超える荷物があれば nullopt。空入力なら 0 箱。
// node_limit は追加で試す割当数。0 なら FFD のみ。optimal は最適性を証明したときだけ true。
// n 個の初期解は O(n log n)。分枝限定は最悪指数時間。1 手 O(log n)、解の保存 O(n)、空間 O(n)。
#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ahc {
class BinPacking {
 public:
  struct Result {
    int value;
    std::vector<int> bin;  // bin[i] は入力の荷物 i を入れる箱の番号。使用箱は [0,value)
    bool optimal;
  };

  static std::optional<Result> solve(const std::vector<long long>& size, long long capacity,
                                     long long node_limit = 100000) {
    if (capacity <= 0 || node_limit < 0 || size.size() > std::numeric_limits<int>::max())
      throw std::invalid_argument("BinPacking: capacity, node limit or item count");
    const int n = static_cast<int>(size.size());
    if (n == 0) return Result{0, {}, true};
    if (*std::min_element(size.begin(), size.end()) < 0)
      throw std::invalid_argument("BinPacking: negative size");
    // 容量の半分を超える荷物は別々の箱が必要。総量は商と余りに分けて足す。
    int large = 0, full = 0;
    long long rest = 0;
    for (long long w : size) {
      if (w > capacity) return std::nullopt;
      large += w > capacity / 2;
      if (rest >= capacity - w) {
        ++full;
        rest -= capacity - w;
      } else {
        rest += w;
      }
    }
    const int lower = std::max({1, large, full + (rest != 0)});
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
      return size[a] != size[b] ? size[a] > size[b] : a < b;
    });

    // FFD。大きい順に、入る箱のうち番号が最小の箱を選ぶ。区間ごとの最大空き容量で探す。
    Result best{0, std::vector<int>(n), false};
    const std::size_t base = std::bit_ceil(size.size());
    std::vector<long long> tree(2 * base, capacity);
    for (int i : order) {
      std::size_t p = 1;
      while (p < base) p = 2 * p + (tree[2 * p] < size[i]);
      best.bin[i] = static_cast<int>(p - base);
      best.value = std::max(best.value, best.bin[i] + 1);
      tree[p] -= size[i];
      while ((p /= 2) != 0) tree[p] = std::max(tree[2 * p], tree[2 * p + 1]);
    }
    best.optimal = best.value == lower;
    if (best.optimal || node_limit == 0) return best;

    // 最良値より少ない箱で詰め直す。空きが小さい順に、同じ空き容量は 1 箱だけ試す。
    std::vector<long long> space(best.value - 1, capacity);
    std::set<std::pair<long long, int>> slots;
    for (int b = 0; b < best.value - 1; ++b) slots.emplace(capacity, b);
    std::vector<int> bin(n, -1), used(size.size() + 1);
    int d = 0;
    while (d >= 0 && best.value > lower) {
      const int i = order[d], prev = bin[i];
      auto next = slots.lower_bound({size[i], 0});
      if (prev >= 0) {
        slots.erase({space[prev], prev});
        space[prev] += size[i];
        slots.emplace(space[prev], prev);
        next = slots.upper_bound({space[prev], n});
      }
      // 未使用の箱は番号順に開く。最良値が下がったら使える箱の上限も下げる。
      if (used[d] >= best.value || next == slots.end() || next->second >= best.value - 1) {
        bin[i] = -1;
        --d;
        continue;
      }
      if (node_limit == 0) return best;
      --node_limit;
      const int b = next->second;
      bin[i] = b;
      slots.erase(next);
      space[b] -= size[i];
      slots.emplace(space[b], b);
      used[d + 1] = std::max(used[d], b + 1);
      if (d + 1 == n) {
        best.value = used[n];
        best.bin = bin;
      } else {
        ++d;
      }
    }
    best.optimal = true;
    return best;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::BinPacking;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_BIN_PACKING_HPP
