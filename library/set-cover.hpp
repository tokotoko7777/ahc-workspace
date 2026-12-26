// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/set-cover.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_LIBRARY_SET_COVER_HPP
#define AHC_WORKSPACE_LIBRARY_SET_COVER_HPP

// 全地点 [0,n) を 1 回以上覆うように候補を選び、費用の合計を最小化。
// auto r = SetCover::solve(3, {{0, 1}, {2}, {0, 1, 2}}, {2, 1, 4});  // r->value == 3
// sets[j] は候補 j が覆う地点（重複可）。cost[j] は非負整数、総和は long long 以内。
// 覆えない地点があれば nullopt。node_limit は分枝限定の節点数上限。0 なら貪欲＋冗長候補の削除のみ。
// 候補数 m、延べ地点数 L。初期解 O(n+m+L log(m+1))。探索は最悪指数時間。
// 1 節点の時間・全体の空間は O(n+m+L)。optimal は最適性を証明したときだけ true。
#include <algorithm>
#include <limits>
#include <optional>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ahc {
class SetCover {
 public:
  struct Result {
    long long value;
    std::vector<int> selected;  // 選んだ候補の入力番号（0 始まり）
    bool optimal;
  };

  static std::optional<Result> solve(int n, const std::vector<std::vector<int>>& sets,
                                     const std::vector<long long>& cost,
                                     long long node_limit = 100000) {
    if (n < 0 || sets.size() != cost.size() || sets.size() > std::numeric_limits<int>::max() ||
        node_limit < 0)
      throw std::invalid_argument("SetCover: dimensions or node limit");
    const int m = static_cast<int>(sets.size());
    std::vector<std::vector<int>> points(m), options(n);
    std::vector<int> gain(m), cover(n);
    // 1 地点あたりの費用を商と余りで比較。費用と地点数の積のオーバーフローを避ける。
    auto cheaper = [&](std::pair<int, int> a, std::pair<int, int> b) {
      const auto [x, i] = a;
      const auto [y, j] = b;
      if (cost[i] / x != cost[j] / y) return cost[i] / x < cost[j] / y;
      const long long l = (cost[i] % x) * y, r = (cost[j] % y) * x;
      if (l != r) return l < r;
      return x != y ? x > y : i < j;
    };
    std::set<std::pair<int, int>, decltype(cheaper)> queue(cheaper);
    long long total = 0;
    for (int j = 0; j < m; ++j) {
      if (cost[j] < 0) throw std::invalid_argument("SetCover: negative cost");
      if (cost[j] > std::numeric_limits<long long>::max() - total)
        throw std::overflow_error("SetCover: total cost");
      total += cost[j];
      for (int e : sets[j]) {
        if (e < 0 || e >= n) throw std::invalid_argument("SetCover: point");
        if (!options[e].empty() && options[e].back() == j) continue;
        points[j].push_back(e);
        options[e].push_back(j);
      }
      gain[j] = static_cast<int>(points[j].size());
      if (gain[j]) queue.emplace(gain[j], j);
    }
    for (const auto& list : options) if (list.empty()) return std::nullopt;

    // 初めて覆った地点に関係する候補だけ、未被覆地点数を更新する。
    std::vector<int> chosen;
    while (!queue.empty()) {
      const int j = queue.begin()->second;
      chosen.push_back(j);
      for (int e : points[j]) if (++cover[e] == 1) {
        for (int k : options[e]) {
          queue.erase({gain[k], k});
          if (--gain[k]) queue.emplace(gain[k], k);
        }
      }
    }
    Result best{0, {}, false};
    while (!chosen.empty()) {
      const int j = chosen.back();
      chosen.pop_back();
      if (std::all_of(points[j].begin(), points[j].end(), [&](int e) { return cover[e] > 1; })) {
        for (int e : points[j]) --cover[e];
      } else {
        best.selected.push_back(j);
        best.value += cost[j];
      }
    }
    best.optimal = best.value == 0;
    if (best.optimal || node_limit == 0) return best;

    for (auto& list : options) {
      std::sort(list.begin(), list.end(), [&](int i, int j) {
        return cost[i] != cost[j] ? cost[i] < cost[j] : i < j;
      });
    }
    std::fill(cover.begin(), cover.end(), 0);
    std::vector<int> banned(m, -1);
    std::vector<long long> residual;
    long long price = 0;
    struct Frame { int point, next; long long lower; };
    std::vector<Frame> stack;
    auto expand = [&]() {
      --node_limit;
      // 未被覆の地点に、その地点を含む全候補から差し引ける額だけを割り当てる。
      // 各候補から引く総額は費用以下なので、割り当てた額の和は追加費用の下界。
      residual = cost;
      long long lower = price;
      int pivot = -1, fewest = 0;
      for (int e = 0; e < n; ++e) if (!cover[e]) {
        int count = 0;
        long long delta = best.value - lower;
        for (int j : options[e]) if (banned[j] < 0) {
          ++count;
          delta = std::min(delta, residual[j]);
        }
        lower += delta;
        if (lower >= best.value) return;  // 候補が残っていない場合もここで打ち切る
        if (delta) {
          for (int j : options[e]) if (banned[j] < 0) residual[j] -= delta;
        }
        if (pivot < 0 || count < fewest) {
          pivot = e;
          fewest = count;
        }
      }
      if (pivot < 0) {
        best.value = price;
        best.selected = chosen;
      } else {
        stack.push_back({pivot, 0, lower});
      }
    };

    // 候補が最少の地点で分岐。先に試した候補は同じ深さの後続の枝で禁止し、重複を避ける。
    expand();
    while (!stack.empty() && best.value > 0) {
      auto& frame = stack.back();
      const int depth = static_cast<int>(stack.size());
      if (chosen.size() == stack.size()) {
        const int j = chosen.back();
        chosen.pop_back();
        price -= cost[j];
        for (int e : points[j]) --cover[e];
      }
      const auto& list = options[frame.point];
      const int end = static_cast<int>(list.size());
      while (frame.next < end && banned[list[frame.next]] >= 0) ++frame.next;
      if (frame.lower >= best.value || frame.next == end || price + cost[list[frame.next]] >= best.value) {
        for (int j : list) if (banned[j] == depth) banned[j] = -1;
        stack.pop_back();
        continue;
      }
      if (node_limit == 0) return best;
      const int j = list[frame.next++];
      banned[j] = depth;
      chosen.push_back(j);
      price += cost[j];
      for (int e : points[j]) ++cover[e];
      expand();
    }
    best.optimal = true;
    return best;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::SetCover;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_SET_COVER_HPP
