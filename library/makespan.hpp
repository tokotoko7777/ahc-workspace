// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/makespan.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_MAKESPAN_HPP
#define AHC_WORKSPACE_LIBRARY_MAKESPAN_HPP

// 同じ速さの機械に分割不可の仕事を割り振り、最後の仕事の終了時刻を最小化。
// auto r = Makespan::solve({3, 3, 2, 2, 2}, 2);  // r.value == 6
// machines >= 1。処理時間は非負整数、総和は long long 以内。先行制約や移動時間は扱わない。
// node_limit は追加で試す割当数。0 なら LPT のみ。optimal は最適性を証明したときだけ true。
// n 件の初期解は O(n log n)。分枝限定は最悪指数時間。1 手 O(log n)、解の保存 O(n)、空間 O(n)。
#include <algorithm>
#include <limits>
#include <numeric>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ahc {
class Makespan {
 public:
  struct Result {
    long long value;
    std::vector<int> machine;  // machine[i] は入力の仕事 i を処理する機械番号（0 始まり）
    bool optimal;
  };

  static Result solve(const std::vector<long long>& duration, int machines,
                      long long node_limit = 100000) {
    if (machines < 1 || node_limit < 0 || duration.size() > std::numeric_limits<int>::max())
      throw std::invalid_argument("Makespan: machines, node limit or job count");
    const int n = static_cast<int>(duration.size());
    if (n == 0) return {0, {}, true};
    const int m = std::min(n, machines);
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
      return duration[a] != duration[b] ? duration[a] > duration[b] : a < b;
    });

    // LPT。長い仕事から順に、その時点で最も早く空く機械に割り当てる。
    Result best{0, std::vector<int>(n), false};
    std::set<std::pair<long long, int>> queue;
    for (int b = 0; b < m; ++b) queue.emplace(0, b);
    long long total = 0;
    for (int i : order) {
      if (duration[i] < 0) throw std::invalid_argument("Makespan: negative duration");
      if (duration[i] > std::numeric_limits<long long>::max() - total)
        throw std::overflow_error("Makespan: total duration");
      total += duration[i];
      const auto [start, b] = *queue.begin();
      queue.erase(queue.begin());
      queue.emplace(start + duration[i], b);
      best.machine[i] = b;
    }
    best.value = queue.rbegin()->first;
    // 平均・最長時間のほか、長い方から m+1 件のうち 2 件は同じ機械になる。
    long long lower = std::max(duration[order[0]], total / m + (total % m != 0));
    if (n > m) lower = std::max(lower, duration[order[m - 1]] + duration[order[m]]);
    best.optimal = best.value == lower;
    if (best.optimal || node_limit == 0) return best;

    // 深さ d で前回の割当を戻し、負荷がそれより大きい機械から再開する。
    // 同じ負荷の機械同士は交換できるので 1 台だけ試す。
    queue.clear();
    for (int b = 0; b < m; ++b) queue.emplace(0, b);
    std::vector<long long> load(m), peak(duration.size() + 1);
    std::vector<int> machine(n, -1);
    int d = 0;
    while (d >= 0 && best.value > lower) {
      const int i = order[d], prev = machine[i];
      auto next = queue.begin();
      if (prev >= 0) {
        queue.erase({load[prev], prev});
        load[prev] -= duration[i];
        queue.emplace(load[prev], prev);
        next = queue.upper_bound({load[prev], m});
      }
      // 既に他の枝で更新された最良値も考慮し、この先の全候補を枝刈り。
      if (peak[d] >= best.value || next == queue.end() || next->first + duration[i] >= best.value) {
        machine[i] = -1;
        --d;
        continue;
      }
      if (node_limit == 0) return best;
      --node_limit;
      const int b = next->second;
      machine[i] = b;
      queue.erase(next);
      load[b] += duration[i];
      queue.emplace(load[b], b);
      peak[d + 1] = std::max(peak[d], load[b]);
      if (d + 1 == n) {
        best.value = peak[n];
        best.machine = machine;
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
using ahc::Makespan;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_MAKESPAN_HPP
