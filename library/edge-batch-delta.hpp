// Source: https://github.com/tokotoko7777/ahc-workspace/blob/fbfbe26165951da3b97c5783e8561213305c8fbe/library/edge-batch-delta.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_EDGE_BATCH_DELTA_HPP
#define AHC_WORKSPACE_EDGE_BATCH_DELTA_HPP

#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>

namespace ahc {
// 固定グラフ上の複数頂点を同時に書き換える。差は全辺の整数コストの新−旧。
// ① EdgeBatchDelta g(n, edges);  // 辺 ID と両端の順は入力どおり
// ② std::vector<std::pair<int,int>> edits{{0, 5}, {2, 8}};  // (頂点, 新値)
// ③ auto d = g.delta(x, edits, cost);  // cost(id, 始点の値, 終点の値)
// ④ if (accept(d)) g.apply(x, edits);  // 棄却時は操作不要
class EdgeBatchDelta {
  std::vector<std::pair<int,int>> edges_;
  std::vector<std::vector<int>> incident_;
  // 今回の edits の添字かどうかは頂点番号も照合する。過去の値を消さなくてよい。
  mutable std::vector<std::size_t> pos_;

 public:
  EdgeBatchDelta(int n, std::vector<std::pair<int,int>> edges)
      : edges_(std::move(edges)), incident_(n), pos_(n) {
    for (int id = 0; id < static_cast<int>(edges_.size()); ++id) {
      const auto [u, v] = edges_[id];
      assert(0 <= u && u < n && 0 <= v && v < n);
      incident_[u].push_back(id);
      if (u != v) incident_[v].push_back(id);
    }
  }

  // 採用が少なく cost が重い場合は旧得点を保存。x や cost が外から変わったら作り直す。
  struct Cache {
    std::vector<long long> edge;
    long long total = 0;
  };

  template <class Values, class Cost>
  Cache make_cache(const Values& x, Cost&& cost) const {
    assert(x.size() == incident_.size());
    Cache cache;
    cache.edge.reserve(edges_.size());
    for (auto [u, v] : edges_) {
      long long w = cost(static_cast<int>(cache.edge.size()), x[u], x[v]);
      cache.edge.push_back(w);
      cache.total += w;
    }
    return cache;
  }

 private:
  template <class Values, class Edits, class Visit>
  void visit_changes(const Values& x, const Edits& edits, Visit&& visit) const {
    assert(x.size() == incident_.size());
    for (std::size_t i = 0; i < edits.size(); ++i) {
      const int v = edits[i].first;
      assert(0 <= v && static_cast<std::size_t>(v) < x.size());
      pos_[v] = i;
    }
    auto changed = [&](int v) {
      return pos_[v] < edits.size() && edits[pos_[v]].first == v;
    };
    using Value = typename Values::value_type;
    for (std::size_t i = 0; i < edits.size(); ++i) {
      const int p = edits[i].first;
      if (pos_[p] != i) continue;
      const Value value = edits[i].second;
      for (int id : incident_[p]) {
        const auto [u, v] = edges_[id];
        // 両端を変更する場合は始点だけが担当。自己ループは隣接表に 1 回。
        if (p != u && changed(u)) continue;
        const Value next_u = p == u ? value : x[u];
        const Value next_v = p == v ? value : (changed(v) ? edits[pos_[v]].second : x[v]);
        visit(id, u, v, next_u, next_v);
      }
    }
  }

 public:
  // 同じ頂点は最後の指定を採用。x と edits は独立のランダムアクセス列。
  // コスト・差・途中の和は long long の範囲内。作業領域を共有するので再入不可。
  template <class Values, class Edits, class Cost>
  long long delta(const Values& x, const Edits& edits, Cost&& cost) const {
    long long diff = 0;
    visit_changes(x, edits, [&](int id, int u, int v, const auto& a, const auto& b) {
      const long long before = cost(id, x[u], x[v]);
      const long long next = cost(id, a, b);
      diff += next - before;
    });
    return diff;
  }

  // 評価で x と cache は変えない。複数案を比べてから任意の 1 案を採用できる。
  template <class Values, class Edits, class Cost>
  long long cached_delta(const Values& x, const Edits& edits, Cost&& cost, const Cache& cache) const {
    assert(cache.edge.size() == edges_.size());
    long long diff = 0;
    visit_changes(x, edits, [&](int id, int, int, const auto& a, const auto& b) {
      const long long next = cost(id, a, b);
      diff += next - cache.edge[id];
    });
    return diff;
  }

  // 採用案だけを再走査して、各辺、総点、頂点をまとめて更新する。
  template <class Values, class Edits, class Cost>
  void apply_cached(Values& x, const Edits& edits, Cost&& cost, Cache& cache) const {
    assert(cache.edge.size() == edges_.size());
    long long diff = 0;
    visit_changes(x, edits, [&](int id, int, int, const auto& a, const auto& b) {
      const long long next = cost(id, a, b);
      diff += next - cache.edge[id];
      cache.edge[id] = next;
    });
    cache.total += diff;
    apply(x, edits);
  }

  template <class Values, class Edits>
  static void apply(Values& x, const Edits& edits) {
    for (const auto& [v, value] : edits) x[v] = value;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::EdgeBatchDelta;
#endif
#endif  // AHC_WORKSPACE_EDGE_BATCH_DELTA_HPP
