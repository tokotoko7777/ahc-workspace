#include "library/masked-bfs-workspace.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <queue>
#include <random>
#include <utility>
#include <vector>
using Graph = std::vector<std::vector<int>>;
using Result = std::pair<std::vector<int>, std::vector<int>>;
Result brute(const Graph& g, int s, const std::vector<int>& pass) {
  const int n = g.size();
  Result r{{}, {}};
  r.first.assign(n, -1);
  r.second.assign(n, -1);
  if (!pass[s]) return r;
  r.first[s] = 0;
  r.second[s] = s;
  std::queue<int> todo;
  todo.push(s);
  while (!todo.empty()) {
    int v = todo.front();
    todo.pop();
    for (int u : g[v]) {
      if (pass[u] && r.first[u] < 0) {
        r.first[u] = r.first[v] + 1;
        r.second[u] = v;
        todo.push(u);
      }
    }
  }
  return r;
}

int main() {
  std::mt19937 rng(189232);
  int vertices_checked = 0;
  int searches = 0;
  // Small generation forces repeated clears. Capacity > active graph;
  // masks may close/reopen nodes, and adjacency and size change between runs.
  BasicMaskedBfsWorkspace<std::uint8_t> ws(100);
  for (int k = 0; k < 3500; ++k) {
    int n = 1 + rng() % 100;
    Graph g(n);
    for (auto& edges : g) {
      int m = rng() % 30;
      for (int j = 0; j < m; ++j) edges.push_back(rng() % n);
    }
    std::vector<int> pass(n);
    for (auto& x : pass) x = rng() % 4 != 0;
    const int s = rng() % n;
    if (k % 13 == 0) pass[s] = 0;
    const bool paths = k % 3 != 0;
    if (paths) ws.run(g, s, [&](int v) { return pass[v]; });
    else ws.flood(g, s, [&](int v) { return pass[v]; });
    const auto r = brute(g, s, pass);
    for (int i = 0; i < n; ++i) {
      assert(ws.reachable(i) == (r.first[i] >= 0));
      assert(ws.distance(i) == (paths ? r.first[i] : -1));
      assert(ws.parent(i) == (paths ? r.second[i] : -1));
      ++vertices_checked;
    }
    ++searches;
  }
  // Deterministic overflow counterexample: vertex 1 has generation 1 before
  // the wrap, and must not appear in the new blocked-source search at gen 1.
  BasicMaskedBfsWorkspace<std::uint8_t> wrap(2);
  Graph path{{1}, {}};
  wrap.run(path, 0, [](int) { return true; });
  for (int i = 0; i < 254; ++i) wrap.flood(path, 0, [](int) { return false; });
  wrap.run(path, 0, [](int) { return false; });
  assert(!wrap.reachable(1) && wrap.distance(1) == -1 && wrap.parent(1) == -1);

  // Five mode queries share a graph but not result lifetime (AHC023).
  std::array<MaskedBfsWorkspace, 5> mode{
      MaskedBfsWorkspace(8), MaskedBfsWorkspace(8), MaskedBfsWorkspace(8),
      MaskedBfsWorkspace(8), MaskedBfsWorkspace(8)};
  const Graph fork{{1, 2, 3, 4, 5}, {6}, {6}, {6}, {6}, {6}, {}};
  for (int j = 0; j < 5; ++j) {
    mode[j].flood(fork, 0, [j](int v) { return v == 0 || v == j + 1 || v == 6; });
  }
  for (int j = 0; j < 5; ++j) {
    for (int v = 1; v <= 5; ++v) assert(mode[j].reachable(v) == (v == j + 1));
    assert(mode[j].reachable(6));
    assert(mode[j].parent(6) == -1);
  }
  // Equal-length routes have distinct parents when adjacency order changes.
  Graph order{{2, 1}, {3}, {3}, {}};
  MaskedBfsWorkspace tie(4);
  tie.run(order, 0, [](int) { return true; });
  assert(tie.parent(3) == 2);
  std::reverse(order[0].begin(), order[0].end());
  tie.run(order, 0, [](int) { return true; });
  assert(tie.parent(3) == 1);

  std::cout << "searches=" << searches << " labels=" << vertices_checked
            << " modes=5 rollover=ok\n";
}
