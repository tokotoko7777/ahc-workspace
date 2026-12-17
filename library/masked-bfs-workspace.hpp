#ifndef AHC_MASKED_BFS_WORKSPACE_HPP
#define AHC_MASKED_BFS_WORKSPACE_HPP
// Source basis: https://github.com/tokotoko7777/ahc-workspace/blob/codex/ahc054-official-audit-20261121/library/masked-bfs-workspace.hpp
// Published implementation: https://github.com/tokotoko7777/ahc-workspace/blob/4614006780319399cfe71a2741fac76d4aaa7273/library/masked-bfs-workspace.hpp
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

// Integer vertex IDs [0, graph.size()), graph[v] in fixed iteration order.
// No allocation after construction. Results belong to the latest run or flood
// on THIS object, not to a snapshot of the graph. One object per retained mask.
template<class Generation = std::uint32_t>
class BasicMaskedBfsWorkspace {
  static_assert(std::is_integral_v<Generation> &&
                std::is_unsigned_v<Generation> &&
                !std::is_same_v<Generation, bool>);
  std::vector<Generation> stamp_;
  std::vector<int> distance_, parent_, queue_;
  Generation current_ = 0;
  int size_ = 0;
  bool paths_ = false;

  static int checked_capacity(int n) {
    assert(n >= 0);
    return n;
  }

  template<bool Paths, class Graph, class Allow>
  void search(const Graph& graph, int start, const Allow& allow) {
    assert(graph.size() <= queue_.size());
    size_ = static_cast<int>(graph.size());
    assert(0 <= start && start < size_);
    if (current_ == std::numeric_limits<Generation>::max()) {
      std::fill(stamp_.begin(), stamp_.end(), Generation{0});
      current_ = 1;
    } else {
      ++current_;
    }
    paths_ = Paths;
    // Even if the source is closed, the previous results have been invalidated.
    if (!allow(start)) return;
    stamp_[start] = current_;
    if constexpr (Paths) {
      distance_[start] = 0;
      parent_[start] = start;
    }
    int end = 0;
    queue_[end++] = start;
    for (int head = 0; head < end; ++head) {
      const int v = queue_[head];
      for (int next : graph[v]) {
        assert(0 <= next && next < size_);
        if (stamp_[next] == current_ || !allow(next)) continue;
        stamp_[next] = current_;
        if constexpr (Paths) {
          distance_[next] = distance_[v] + 1;
          parent_[next] = v;
        }
        queue_[end++] = next;
      }
    }
  }

public:
  explicit BasicMaskedBfsWorkspace(int capacity)
      : stamp_(checked_capacity(capacity)), distance_(capacity),
        parent_(capacity), queue_(capacity), size_(capacity) {}

  // Parent is in the search direction. For a reverse search, choose a
  // forward neighbor by distance separately if forward tie order matters.
  template<class Graph, class Allow>
  void run(const Graph& graph, int start, const Allow& allow) {
    search<true>(graph, start, allow);
  }

  // Reachability only: does not write distance or parent for visited nodes.
  template<class Graph, class Allow>
  void flood(const Graph& graph, int start, const Allow& allow) {
    search<false>(graph, start, allow);
  }

  bool reachable(int v) const {
    assert(0 <= v && v < size_);
    return current_ != 0 && stamp_[v] == current_;
  }

  // Return -1 if unreachable, or if the latest search was reachability-only.
  int distance(int v) const {
    const bool reached = reachable(v);
    return paths_ && reached ? distance_[v] : -1;
  }
  int parent(int v) const {
    const bool reached = reachable(v);
    return paths_ && reached ? parent_[v] : -1;
  }
};
using MaskedBfsWorkspace = BasicMaskedBfsWorkspace<>;
#endif
