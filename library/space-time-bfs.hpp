// Source: https://github.com/tokotoko7777/ahc-workspace/blob/fbfbe26165951da3b97c5783e8561213305c8fbe/library/space-time-bfs.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_SPACE_TIME_BFS_HPP
#define AHC_WORKSPACE_SPACE_TIME_BFS_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace ahc {
// 1 辺 1 時刻の有向グラフ。履歴によらず (頂点, 時刻) で未来が決まる場合。
// SpaceTimeBfs bfs;
// auto path = bfs.find(adj, s, goal, t0, limit,
//     [&](int v, int t) { return !blocked[t][v]; },   // 到着時刻。始点も検査
//     [](int, int, int) { return true; });            // 辺制約なし
// path[i] が時刻 t0+i の位置。両端を含み、到達不能なら空。探索ごとに同じ bfs を再利用。
class SpaceTimeBfs {
  std::vector<int> parent_, front_, next_;
  std::vector<std::uint32_t> seen_;
  std::uint32_t stamp_ = 0;

 public:
  // step(u,v,t) は t に u を出て t+1 に v に着けるか。待機も検査する。
  // wait=false は自己ループも禁止。goal_from より早いゴール通過は許す。
  template <class Enter, class Step>
  std::vector<int> find(const std::vector<std::vector<int>>& adj, int start, int goal,
                        int t0, int limit, Enter&& enter, Step&& step,
                        bool wait = true, int goal_from = 0) {
    const std::size_t n = adj.size();
    if (t0 < 0 || limit < t0 || goal_from > limit ||
        static_cast<std::size_t>(start) >= n || static_cast<std::size_t>(goal) >= n ||
        !enter(start, t0)) return {};
    if (start == goal && t0 >= goal_from) return {start};
    seen_.resize(n);
    front_.assign(1, start);
    for (int t = t0; t < limit && !front_.empty(); ++t) {
      if (++stamp_ == 0) {
        std::fill(seen_.begin(), seen_.end(), 0);
        ++stamp_;
      }
      // 親だけは各層に保存。訪問印は次の 1 層分でよい。
      const auto depth = static_cast<std::size_t>(t - t0) + 1;
      if (depth > parent_.max_size() / n) throw std::length_error("space-time BFS");
      if (parent_.size() < depth * n) parent_.resize(depth * n);
      int* pred = parent_.data() + (depth - 1) * n;
      next_.clear();
      for (int u : front_) {
        auto push = [&](int v) {
          assert(static_cast<std::size_t>(v) < n);
          if (seen_[v] == stamp_ || !enter(v, t + 1) || !step(u, v, t)) return;
          seen_[v] = stamp_;
          pred[v] = u;
          next_.push_back(v);
        };
        for (int v : adj[u]) if (v != u) push(v);
        if (wait) push(u);
        if (seen_[goal] == stamp_ && t + 1 >= goal_from) {
          std::vector<int> path(depth + 1);
          path[depth] = goal;
          for (auto i = depth; i > 0; --i) path[i - 1] = parent_[(i - 1) * n + path[i]];
          return path;
        }
      }
      front_.swap(next_);
    }
    return {};
  }
};

// 複数人を順番に計画する場合だけ使う。時刻 0..limit、頂点 0..n-1。
// PathReservations r(n, limit);
// auto p = bfs.find(adj, s, goal, t0, limit,
//     [&](int v,int t){ return r.free(v,t); },
//     [&](int u,int v,int t){ return r.no_swap(u,v,t); }, true, r.goal_from(goal));
// if (!p.empty()) r.reserve(t0, p);  // デフォルトは到着後も居残る
class PathReservations {
  int n_, limit_;
  std::vector<int> from_, last_;
  std::size_t id(int v, int t) const {
    assert(0 <= v && v < n_ && 0 <= t && t <= limit_);
    return static_cast<std::size_t>(t) * n_ + v;
  }

 public:
  PathReservations(int n, int limit) : n_(n), limit_(limit) {
    if (n <= 0 || limit < 0 || limit == std::numeric_limits<int>::max())
      throw std::invalid_argument("reservation dimensions");
    if (static_cast<std::size_t>(limit + 1) > from_.max_size() / n)
      throw std::length_error("reservation table");
    from_.assign(static_cast<std::size_t>(limit + 1) * n, -1);
    last_.assign(n, -1);
  }
  bool free(int v, int t) const { return from_[id(v, t)] < 0; }
  // 相手が t に v を出て t+1 に u に着くかを逆引きする。
  bool no_swap(int u, int v, int t) const {
    assert(0 <= t && t < limit_);
    return u == v || from_[id(u, t + 1)] != v;
  }
  int goal_from(int v) const {
    assert(0 <= v && v < n_);
    return last_[v] + 1;
  }

  // 衝突・範囲外なら何も書かず false。辺の存在や壁は呼び出し側で確認。
  bool reserve(int t0, const std::vector<int>& path, bool stay = true) {
    if (t0 < 0 || t0 > limit_ || path.empty() ||
        path.size() > static_cast<std::size_t>(limit_ - t0 + 1)) return false;
    const int end = t0 + (static_cast<int>(path.size()) - 1);
    for (int t = t0; t <= end; ++t) {
      const int v = path[t - t0];
      if (v < 0 || v >= n_ || !free(v, t) ||
          (t > t0 && !no_swap(path[t - t0 - 1], v, t - 1))) return false;
    }
    if (stay && last_[path.back()] > end) return false;
    int prev = path.front();
    for (int t = t0; t <= (stay ? limit_ : end); ++t) {
      const int v = t <= end ? path[t - t0] : path.back();
      from_[id(v, t)] = prev;
      last_[v] = std::max(last_[v], t);
      prev = v;
    }
    return true;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::PathReservations;
using ahc::SpaceTimeBfs;
#endif

#endif  // AHC_WORKSPACE_SPACE_TIME_BFS_HPP
