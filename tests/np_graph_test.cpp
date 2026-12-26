#include "../library/maximum-clique.hpp"
#include "../library/graph-coloring.hpp"
#include "../library/max-cut.hpp"

#include <algorithm>
#include <bit>
#include <cassert>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using Edges = std::vector<std::pair<int, int>>;
using Weighted = std::vector<ahc::MaxCut::Edge>;

static void check_graph(int n, const Edges& edges) {
  std::vector<std::vector<bool>> adj(n, std::vector<bool>(n));
  Edges loopless;
  for (auto [u, v] : edges) {
    if (u == v) continue;
    loopless.emplace_back(u, v);
    adj[u][v] = adj[v][u] = true;
  }
  // 全頂点集合を調べ、クリークの最大サイズと独立集合による最小分割数を求める。
  int largest = 0;
  std::vector<bool> independent(1 << n, true);
  std::vector<int> partition(1 << n, n);
  partition[0] = 0;
  for (int mask = 1; mask < (1 << n); ++mask) {
    bool clique = true;
    for (int v = 0; v < n; ++v) {
      if (!(mask >> v & 1)) continue;
      for (int u = 0; u < v; ++u) {
        if (!(mask >> u & 1)) continue;
        if (adj[u][v]) independent[mask] = false;
        else clique = false;
      }
    }
    if (clique) largest = std::max(largest, std::popcount(static_cast<unsigned>(mask)));
    for (int sub = mask; sub; sub = (sub - 1) & mask) {
      if (independent[sub]) partition[mask] = std::min(partition[mask], 1 + partition[mask ^ sub]);
    }
  }
  for (int limit : {0, 1, 4, 100000}) {
    const auto a = ahc::MaximumClique::solve(n, edges, limit);
    assert(a.value == static_cast<int>(a.vertices.size()));
    assert(a.value <= largest);
    if (a.optimal) assert(a.value == largest);
    for (int v : a.vertices) assert(0 <= v && v < n);
    for (int i = 0; i < a.value; ++i) {
      for (int j = 0; j < i; ++j) assert(adj[a.vertices[i]][a.vertices[j]]);
    }

    const auto b = ahc::GraphColoring::solve(n, loopless, limit);
    assert(static_cast<int>(b.color.size()) == n);
    assert(b.value >= partition.back() && b.value <= n);
    if (b.optimal) assert(b.value == partition.back());
    std::vector<bool> seen(b.value);
    for (int c : b.color) {
      assert(0 <= c && c < b.value);
      seen[c] = true;
    }
    assert(std::count(seen.begin(), seen.end(), true) == b.value);
    for (auto [u, v] : loopless) assert(b.color[u] != b.color[v]);
    if (limit == 100000) assert(a.optimal && b.optimal);
  }
}

static void check_cut(int n, const Weighted& edges) {
  long long best = 0, total = 0;
  for (auto [u, v, w] : edges) if (u != v) total += w;
  for (int mask = 0; mask < (1 << n); ++mask) {
    long long score = 0;
    for (auto [u, v, w] : edges) if (((mask >> u) ^ (mask >> v)) & 1) score += w;
    best = std::max(best, score);
  }
  long long previous = 0;
  for (int limit : {0, 1, 4, 100000}) {
    const auto r = ahc::MaxCut::solve(n, edges, limit);
    assert(static_cast<int>(r.side.size()) == n);
    for (int s : r.side) assert(s == 0 || s == 1);
    long long score = 0;
    for (auto [u, v, w] : edges) if (r.side[u] != r.side[v]) score += w;
    assert(score == r.value && previous <= score && score <= best);
    assert(score >= total - score);
    previous = score;
    if (r.optimal) assert(score == best);
    if (limit == 100000) assert(r.optimal);
  }
}

template <class Exception, class Call>
static void rejects(Call call) {
  try {
    call();
    assert(false);
  } catch (const Exception&) {
  }
}

int main() {
  check_graph(0, {});
  check_graph(4, {{0, 1}, {1, 0}, {1, 1}, {2, 3}});
  check_cut(0, {});
  const auto high = std::numeric_limits<long long>::max();
  check_cut(4, {{0, 1, high - 4}, {1, 0, 1}, {1, 2, 2}, {2, 0, 1}, {3, 3, 0}});
  rejects<std::invalid_argument>([] { ahc::MaximumClique::solve(-1, {}); });
  rejects<std::invalid_argument>([] { ahc::MaximumClique::solve(1, {{1, 0}}); });
  rejects<std::invalid_argument>([] { ahc::GraphColoring::solve(1, {{0, 0}}); });
  rejects<std::invalid_argument>([] { ahc::GraphColoring::solve(2, {}, -1); });
  rejects<std::invalid_argument>([] { ahc::MaxCut::solve(2, {{0, 1, -1}}); });
  rejects<std::overflow_error>([&] { ahc::MaxCut::solve(2, {{0, 1, high}, {0, 1, 1}}); });

  // 貪欲解が最適でない例。64 ビットの境界をまたいだクリークも復元する。
  for (int n : {8, 64, 65, 128, 129}) {
    const Edges edges{{0, 1}, {0, 2}, {0, 3}, {0, 4}, {5, 6}, {5, n - 1}, {6, n - 1}};
    assert(ahc::MaximumClique::solve(n, edges, 0).value == 2);
    assert(!ahc::MaximumClique::solve(n, edges, 1).optimal);
    auto r = ahc::MaximumClique::solve(n, edges);
    std::sort(r.vertices.begin(), r.vertices.end());
    assert(r.optimal && r.value == 3 && r.vertices == std::vector<int>({5, 6, n - 1}));
  }
  const Edges tricky{{1, 2}, {0, 3}, {2, 3}, {1, 4}, {3, 4}, {0, 5},
                     {1, 5}, {4, 5}, {0, 6}, {2, 6}, {5, 6}};
  check_graph(7, tricky);
  assert(ahc::GraphColoring::solve(7, tricky, 0).value == 4);
  assert(!ahc::GraphColoring::solve(7, tricky, 1).optimal);
  assert(ahc::GraphColoring::solve(7, tricky).value == 3);
  const Weighted weighted{{0, 1, 2}, {0, 2, 1}, {1, 2, 2}, {0, 3, 3}, {1, 3, 5},
                          {2, 3, 3}, {0, 4, 3}, {2, 4, 1}, {3, 4, 2}};
  check_cut(5, weighted);
  assert(ahc::MaxCut::solve(5, weighted, 0).value == 14);
  assert(ahc::MaxCut::solve(5, weighted, 1).value == 15);
  assert(ahc::MaxCut::solve(5, weighted).value == 16);

  std::mt19937 rng(20261227);
  for (int trial = 0; trial < 1200; ++trial) {
    const int n = 1 + rng() % 9;
    Edges edges;
    Weighted cut;
    for (int m = rng() % (n * n + 1); m > 0; --m) {
      const int u = rng() % n, v = rng() % n;
      edges.emplace_back(u, v);
      cut.emplace_back(u, v, rng() % 13);
    }
    check_graph(n, edges);
    check_cut(n, cut);
  }
}
