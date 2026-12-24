// Source: https://github.com/tokotoko7777/ahc-workspace/blob/fbfbe26165951da3b97c5783e8561213305c8fbe/library/safe-interval-path.hpp
// Copyright (c) 2026 tokotoko7777 and contributors (MIT)
#ifndef AHC_WORKSPACE_SAFE_INTERVAL_PATH_HPP
#define AHC_WORKSPACE_SAFE_INTERVAL_PATH_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ahc {
// 安全区間を状態にした最早到着探索。1 辺 1 時刻、空いている間は自由に待てる場合。
// ① SafeIntervalPath p(n, T);  // 絶対時刻 0..T、頂点 0..n-1
// ② p.block_vertex(v, a, b); p.block_edge(u, v, c, d);  // 両端込み。辺は出発時刻
// ③ auto path = p.find(adj, s, goal, t0, T, p.goal_from(goal));  // 居残る例
// ④ if (!path.empty()) p.block_path(path);  // 次の人のために頂点と逆方向の辺を閉じる
class SafeIntervalPath {
 public:
  struct Stay { int vertex, first, last; };  // first..last の間は同じ頂点
  using Path = std::vector<Stay>;

  SafeIntervalPath(int n, int horizon) : horizon_(horizon) {
    if (n <= 0 || horizon < 0 || horizon == inf)
      throw std::invalid_argument("safe interval dimensions");
    blocked_.resize(n);
    after_.resize(n);
  }

  void block_vertex(int v, int first, int last) {
    check(v, first, last);
    blocked_[v].emplace_back(first, last);
    after_[v] = std::max(after_[v], last + 1);
    dirty_ = true;
  }

  void block_edge(int u, int v, int first, int last) {
    check(u, first, last);
    if (!valid(v) || u == v || last >= horizon_)
      throw std::invalid_argument("directed move requires u != v and departure < horizon");
    forbidden_[key(u,v)].emplace_back(first, last);
    dirty_ = true;
  }

  // 既知の経路を制約として追加。重複は和集合にする。衝突や隣接関係の検査はしない。
  void block_path(const Path& path, bool stay = true) {
    for (std::size_t i = 0; i < path.size(); ++i) {
      const auto [v, l, r] = path[i];
      check(v, l, r);
      if (i && path[i-1].last + 1 != l)
        throw std::invalid_argument("non-contiguous path");
    }
    for (std::size_t i = 0; i < path.size(); ++i) {
      const auto [v, l, r] = path[i];
      block_vertex(v, l, stay && i + 1 == path.size() ? horizon_ : r);
      if (i && path[i-1].vertex != v) block_edge(v, path[i-1].vertex, l-1, l-1);
    }
  }

  // ゴール後に時刻 T まで残るときの到着下限。到着で消えるなら find の下限を省略する。
  int goal_from(int v) const {
    assert(valid(v));
    return after_[v];
  }

  // 初回および制約を追加した直後だけ安全区間を作り直す。到達不能なら空。
  Path find(const std::vector<std::vector<int>>& adj, int start, int goal,
            int t0, int limit, int earliest = 0) {
    if (adj.size() != blocked_.size() || !valid(start) || !valid(goal) ||
        t0 < 0 || t0 > limit || limit > horizon_ || earliest > limit) return {};
    prepare();
    const auto root = first_ending_at_least(start, t0);
    if (root == offset_[start+1] || states_[root].first > t0) return {};

    // ゴールが開いている最初の受理可能時刻。ここに着けたら最適性は確定。
    const int from = std::max(t0, earliest);
    const auto target = first_ending_at_least(goal, from);
    if (target == offset_[goal+1] || states_[target].first > limit) return {};
    const int lower = std::max(from, states_[target].first);

    using Entry = std::pair<int, std::size_t>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
    auto relax = [&](std::size_t id, int time, std::size_t parent) {
      auto& s = states_[id];
      if (time >= s.time) return;
      if (s.time == inf) touched_.push_back(id);
      s.time = time;
      s.parent = parent;
      open.emplace(time, id);
    };
    relax(root, t0, root);
    while (!open.empty()) {
      const auto [t, id] = open.top();
      open.pop();
      const auto& s = states_[id];
      if (s.time != t) continue;
      if (s.vertex == goal && earliest <= s.last)
        return restore(id, std::max(t, earliest));
      if (t == limit) continue;

      // 今の区間の最終時刻にも出発可。次の各区間へ最も早い 1 通りだけ試す。
      const int until = std::min(limit, s.last + 1);
      for (int v : adj[s.vertex]) {
        assert(valid(v));
        if (v == s.vertex) continue;
        auto edge = forbidden_.find(key(s.vertex,v));
        for (auto j = first_ending_at_least(v, t+1); j < offset_[v+1]; ++j) {
          const auto& dest = states_[j];
          if (dest.first > until) break;
          int arrival = std::max(t + 1, dest.first);
          if (arrival >= dest.time) continue;
          if (edge != forbidden_.end()) {
            const auto& bans = edge->second;
            auto it = std::lower_bound(bans.begin(), bans.end(), arrival-1,
                [](Range r, int depart) { return r.second < depart; });
            // 隣接した禁止区間も統合済み。禁止末尾の翌時刻に出発できる。
            if (it != bans.end() && it->first <= arrival-1) arrival = it->second + 2;
          }
          if (arrival > until || arrival > dest.last) continue;
          relax(j, arrival, id);
          if (j == target && arrival <= lower) return restore(j, lower);
        }
      }
    }
    return {};
  }

  // 必要なときだけ時刻ごとの頂点列に展開。大きな待機は Stay のまま扱う。
  static std::vector<int> expand(const Path& path) {
    std::vector<int> out;
    for (auto [v, l, r] : path) out.insert(out.end(), r - l + 1, v);
    return out;
  }

 private:
  using Range = std::pair<int,int>;
  static constexpr int inf = std::numeric_limits<int>::max();
  struct State {
    int vertex, first, last;
    int time = inf;
    std::size_t parent = 0;
  };
  int horizon_;
  bool dirty_ = true;
  std::vector<std::vector<Range>> blocked_;
  std::unordered_map<std::uint64_t, std::vector<Range>> forbidden_;
  std::vector<int> after_;
  std::vector<State> states_;
  std::vector<std::size_t> offset_, touched_;

  bool valid(int v) const { return static_cast<std::size_t>(v) < blocked_.size(); }
  void check(int v, int l, int r) const {
    if (!valid(v) || l < 0 || l > r || r > horizon_)
      throw std::invalid_argument("invalid vertex or closed time interval");
  }
  static std::uint64_t key(int u, int v) {
    return (static_cast<std::uint64_t>(u) << 32) | static_cast<unsigned>(v);
  }
  static void merge(std::vector<Range>& ranges) {
    std::sort(ranges.begin(), ranges.end());
    std::size_t count = 0;
    for (auto [l,r] : ranges) {
      if (count && l <= ranges[count-1].second + 1)
        ranges[count-1].second = std::max(ranges[count-1].second, r);
      else ranges[count++] = {l,r};
    }
    ranges.resize(count);
  }
  void prepare() {
    if (!dirty_) {
      for (auto j : touched_) states_[j].time = inf;
      touched_.clear();
      return;
    }
    touched_.clear();
    states_.clear();
    offset_.clear();
    for (int v = 0; valid(v); ++v) {
      offset_.push_back(states_.size());
      merge(blocked_[v]);
      int first = 0;
      for (auto [l,r] : blocked_[v]) {
        if (first < l) states_.push_back({v, first, l-1});
        first = r + 1;
      }
      if (first <= horizon_) states_.push_back({v, first, horizon_});
    }
    offset_.push_back(states_.size());
    for (auto& edge : forbidden_) merge(edge.second);
    dirty_ = false;
  }
  std::size_t first_ending_at_least(int v, int t) const {
    auto it = std::lower_bound(states_.begin() + offset_[v], states_.begin() + offset_[v+1],
        t, [](const State& s, int time) { return s.last < time; });
    return it - states_.begin();
  }
  Path restore(std::size_t j, int end) const {
    Path path;
    for (;;) {
      const auto& s = states_[j];
      path.push_back({s.vertex, s.time, end});
      if (s.parent == j) break;
      end = s.time - 1;
      j = s.parent;
    }
    std::reverse(path.begin(), path.end());
    return path;
  }
};
}  // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::SafeIntervalPath;
#endif
#endif  // AHC_WORKSPACE_SAFE_INTERVAL_PATH_HPP
