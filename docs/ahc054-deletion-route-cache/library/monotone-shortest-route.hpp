#pragma once
// Deletion-only shortest-route cache. AHC054 correctness/performance note:
// https://github.com/tokotoko7777/ahc-workspace/blob/cd348fbceef0307a49c7e833da6aa4c4e3a58979/docs/ahc054-visibility-and-cycle/manual/METHOD.md
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ahc {

class MonotoneShortestRoute {
    // All four work buffers are preallocated. The forward-neighbor order
    // is fixed and defines the lexicographic tie break at each vertex.
    std::vector<int> distances_, fifo_, route_, route_index_;
    std::vector<std::uint32_t> stamp_;
    std::vector<unsigned char> blocked_;
    std::uint32_t generation_ = 0;
    int target_ = -1, top_ = -1, last_blocked_index_ = -1;
    std::uint64_t builds_ = 0, cached_ = 0, scanned_ = 0;

    void new_route(int target) {
        if (++generation_ == 0) {
            std::fill(stamp_.begin(), stamp_.end(), 0);
            generation_ = 1;
        }
        target_ = target;
        top_ = last_blocked_index_ = -1;
        ++builds_;
    }

public:
    explicit MonotoneShortestRoute(std::size_t vertices)
        : distances_(vertices), fifo_(vertices), route_(vertices),
          route_index_(vertices), stamp_(vertices), blocked_(vertices) {}

    // Discard all blockers and cached state, for a fresh graph of the same
    // size. Changing edge connectivity or adding availability requires reset.
    void reset() {
        std::fill(blocked_.begin(), blocked_.end(), 0);
        target_ = top_ = last_blocked_index_ = -1;
        builds_ = cached_ = scanned_ = 0;
    }

    void block(int v) {
        assert(v >= 0 && std::size_t(v) < blocked_.size());
        blocked_[v] = 1;
        if (top_ >= 0 && stamp_[v] == generation_)
            last_blocked_index_ = std::max(last_blocked_index_, route_index_[v]);
    }

    // graph[v] is an iterable of adjacent vertex IDs in tie-break order.
    // The graph must be unweighted and undirected; graph[v] itself must stay
    // fixed between resets. Closed vertices are supplied through block().
    // Returns -1 if inaccessible, current if already at target, else one step.
    // This is a query, not an implicit move. It can be called with
    // a new target or an arbitrary current, rebuilding when needed.
    template<class Graph>
    int next(const Graph& graph, int current, int target) {
        assert(current >= 0 && target >= 0);
        assert(std::size_t(current) < blocked_.size() &&
               std::size_t(target) < blocked_.size());
        if (blocked_[current] || blocked_[target]) return -1;
        if (current == target) return current;
        if (target == target_ && top_ >= 0 && stamp_[current] == generation_) {
            const int index = route_index_[current];
            if (index > last_blocked_index_ && index < top_) {
                ++cached_;
                return route_[index+1];
            }
        }
        new_route(target);
        std::fill(distances_.begin(), distances_.end(), -1);
        distances_[target] = 0;
        fifo_[0] = target;
        int count = 1;
        for (int i = 0; i < count; ++i) {
            const int v = fifo_[i];
            if (v == current) break;  // All strictly closer distances are final.
            ++scanned_;
            for (int u : graph[v]) {
                if (!blocked_[u] && distances_[u] < 0) {
                    distances_[u] = distances_[v] + 1;
                    fifo_[count++] = u;
                }
            }
        }
        if (distances_[current] < 0) return -1;
        for (int v = current;;) {
            stamp_[v] = generation_;
            route_[++top_] = v;
            route_index_[v] = top_;
            if (v == target) break;
            int next_v = -1;
            for (int u : graph[v]) {
                if (distances_[u] >= 0 && distances_[u] == distances_[v] - 1) {
                    next_v = u;
                    break;
                }
            }
            assert(next_v >= 0);
            v = next_v;
        }
        return route_[1];
    }

    std::uint64_t rebuilds() const noexcept { return builds_; }
    std::uint64_t cache_queries() const noexcept { return cached_; }
    std::uint64_t bfs_expansions() const noexcept { return scanned_; }
};

}  // namespace ahc
