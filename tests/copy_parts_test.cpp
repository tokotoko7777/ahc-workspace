// g++ -std=gnu++23 -O2 tests/copy_parts_test.cpp
#include "../library/lowlink.hpp"
#include "../library/multi-source-bfs.hpp"
#include "../library/distinct-pair.hpp"
#include "../library/edge-swap-delta.hpp"

#include <algorithm>
#include <cassert>
#include <random>
#include <utility>
#include <vector>

using Edges = std::vector<std::pair<int, int>>;

// 頂点または辺を実際に除き、残った頂点の色を辺ごとに統合する。
int count_components(int n, const Edges& edges, int vertex = -1, int edge = -1) {
  std::vector<int> color(n);
  for (int i = 0; i < n; ++i) color[i] = i;
  int count = n - (vertex != -1);
  for (int i = 0; i < static_cast<int>(edges.size()); ++i) {
    auto [u, v] = edges[i];
    if (i == edge || u == vertex || v == vertex || color[u] == color[v]) continue;
    const int old = color[v];
    for (int& c : color) if (c == old) c = color[u];
    --count;
  }
  return count;
}

void check_graph(int n, const Edges& edges) {
  ahc::Lowlink g(n, edges);
  const int base = count_components(n, edges);
  assert(g.components() == base);
  for (int v = 0; v < n; ++v) {
    const int after = count_components(n, edges, v);
    assert(g.components_after_removing(v) == after);
    assert(g.is_articulation(v) == (after > base));
  }
  for (int id = 0; id < static_cast<int>(edges.size()); ++id) {
    assert(g.is_bridge(id) == (count_components(n, edges, -1, id) > base));
  }

  // 同じ辺集合で、非対称コスト・自己ループ・多重辺を含む全交換を総当たりと照合。
  ahc::EdgeSwapDelta changes(n, edges);
  std::vector<int> x(n);
  for (int v = 0; v < n; ++v) x[v] = v % 5 - 2;
  auto cost = [](int id, int u, int v) { return (id + 1LL) * (u * v + u - 3 * v); };
  auto total = [&] {
    long long sum = 0;
    for (int i = 0; i < static_cast<int>(edges.size()); ++i)
      sum += cost(i, x[edges[i].first], x[edges[i].second]);
    return sum;
  };
  const auto original = x;
  const auto before = total();
  for (int a = 0; a < n; ++a) {
    for (int b = 0; b < n; ++b) {
      const auto delta = changes.delta(x, a, b, cost);
      assert(x == original);
      std::swap(x[a], x[b]);
      assert(delta == total() - before);
      std::swap(x[a], x[b]);
    }
  }
}

void check_sources(int n, const Edges& edges, const std::vector<int>& starts) {
  std::vector<std::vector<int>> adj(n), dist(n, std::vector<int>(n, n + 1));
  for (auto [u, v] : edges) {
    adj[u].push_back(v);
    dist[u][v] = 1;  // 有向
  }
  for (int i = 0; i < n; ++i) dist[i][i] = 0;
  for (int k = 0; k < n; ++k)
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j)
        dist[i][j] = std::min(dist[i][j], dist[i][k] + dist[k][j]);

  const auto r = ahc::multi_source_bfs(adj, starts);
  for (int v = 0; v < n; ++v) {
    int owner = -1;
    for (int s : starts) {
      if (dist[s][v] <= n && (owner < 0 || dist[s][v] < dist[owner][v])) owner = s;
    }
    assert(r.source[v] == owner);
    assert(r.distance[v] == (owner < 0 ? -1 : dist[owner][v]));
  }
}

int main() {
  check_graph(0, {});
  check_graph(1, {});
  check_graph(7, {{0, 1}, {1, 0}, {1, 1}, {1, 2}, {3, 4}, {3, 5}});
  check_graph(4, {{0, 1}, {1, 2}, {2, 0}, {2, 3}});
  check_sources(0, {}, {});
  check_sources(4, {{0, 1}, {2, 1}}, {2, 0, 2});

  std::mt19937 rng(20261222);
  for (int trial = 0; trial < 4000; ++trial) {
    const int n = 1 + rng() % 10;
    Edges edges;
    for (int m = rng() % 25; m > 0; --m) edges.emplace_back(rng() % n, rng() % n);
    check_graph(n, edges);
    std::vector<int> starts;
    for (int k = rng() % (n + 2); k > 0; --k) starts.push_back(rng() % n);
    check_sources(n, edges, starts);
  }

  assert(!ahc::distinct_pair(0, rng) && !ahc::distinct_pair(1, rng));
  for (int n = 2; n <= 8; ++n) {
    std::vector<int> seen(n * n);
    for (int trial = 0; trial < 10000; ++trial) {
      auto pair = ahc::distinct_pair(n, rng);
      assert(pair);
      const auto [a, b] = *pair;
      assert(0 <= a && a < n && 0 <= b && b < n && a != b);
      ++seen[a * n + b];
    }
    assert(std::count(seen.begin(), seen.end(), 0) == n);
  }

  // 再帰 DFS ではスタックを使い切りやすい長い一本道。
  constexpr int n = 250000;
  Edges path;
  for (int i = 1; i < n; ++i) path.emplace_back(i - 1, i);
  ahc::Lowlink line(n, path);
  assert(line.components() == 1);
  for (int i = 0; i < n; ++i) {
    assert(line.is_articulation(i) == (i > 0 && i < n - 1));
    if (i > 0) assert(line.is_bridge(i - 1));
  }
}
