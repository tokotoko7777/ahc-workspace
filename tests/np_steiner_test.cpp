#include "../library/steiner-tree.hpp"

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdlib>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
#include <vector>

using Tree = ahc::SteinerTree;
using Graph = std::vector<Tree::Edge>;
using Ids = std::vector<int>;

// 小さなグラフなので連結成分を配列の塗り替えで管理する。
static bool merge(Ids& part, int u, int v) {
  int old = part[u], target = part[v];
  if (old == target) return false;
  std::replace(part.begin(), part.end(), old, target);
  return true;
}

static std::optional<long long> brute(int n, const Graph& edges, const Ids& terminals) {
  std::optional<long long> best;
  Ids part(n);
  for (unsigned mask = 0; mask < (1u << edges.size()); ++mask) {
    std::iota(part.begin(), part.end(), 0);
    long long cost = 0;
    for (std::size_t i = 0; i < edges.size(); ++i) {
      if (((mask >> i) & 1u) == 0) continue;
      auto [u, v, w] = edges[i];
      cost += w;
      merge(part, u, v);
    }
    if (best && cost >= *best) continue;
    bool connected = true;
    for (int v : terminals) connected &= part[v] == part[terminals.front()];
    if (connected) best = cost;
  }
  return best;
}

static void check_tree(int n, const Graph& edges, const Ids& terminals, const Tree::Result& r) {
  Ids part(n), degree(n);
  std::iota(part.begin(), part.end(), 0);
  long long cost = 0;
  for (int id : r.edge_ids) {
    assert(0 <= id && id < static_cast<int>(edges.size()));
    auto [u, v, w] = edges[id];
    assert(merge(part, u, v));
    ++degree[u];
    ++degree[v];
    cost += w;
  }
  assert(r.value == cost);
  if (terminals.empty()) {
    assert(r.edge_ids.empty());
    return;
  }
  for (int v = 0; v < n; ++v) {
    bool required = std::find(terminals.begin(), terminals.end(), v) != terminals.end();
    if (degree[v] || required) assert(part[v] == part[terminals.front()]);
    if (!required) assert(degree[v] != 1);
  }
}

static void compare(int n, const Graph& edges, const Ids& terminals) {
  const auto expected = brute(n, edges, terminals);
  for (int limit : {10, 0}) {
    const auto answer = Tree::solve(n, edges, terminals, limit);
    assert(answer.has_value() == expected.has_value());
    if (!answer) continue;
    check_tree(n, edges, terminals, *answer);
    if (limit) assert(answer->optimal);
    if (answer->optimal) assert(answer->value == *expected);
    assert(answer->value >= *expected);
    assert(answer->value - *expected <= *expected);
  }
}

// 3×3 の各マスを壁・空き・端点の 3 通りにした全 19,683 盤面。
// 端点を含む連結なマス集合 S を選べば、全域木の辺数は |S| - 1。
// 辺の選び方や最短路に依存せず、空きマスの部分集合から最小値を求める。
static void all_tiny_grids() {
  bool connected[512]{true};
  for (unsigned mask = 1; mask < 512; ++mask) {
    unsigned seen = mask & -mask;
    for (;;) {
      unsigned around = (seen << 3) | (seen >> 3) |
                        ((seen & 0b011011011u) << 1) | ((seen & 0b110110110u) >> 1);
      unsigned next = seen | (around & mask);
      if (next == seen) break;
      seen = next;
    }
    connected[mask] = seen == mask;
  }
  for (unsigned open = 0; open < 512; ++open) {
    std::vector<std::string> board(3, "###");
    for (int i = 0; i < 9; ++i)
      if (open >> i & 1u) board[i / 3][i % 3] = '.';
    for (unsigned req = open;; req = (req - 1) & open) {
      std::vector<Tree::Cell> cells;
      for (int i = 0; i < 9; ++i)
        if (req >> i & 1u) cells.emplace_back(i / 3, i % 3);
      int best = 10;
      const unsigned free = open ^ req;
      for (unsigned extra = free;; extra = (extra - 1) & free) {
        const unsigned s = req | extra;
        if (connected[s]) best = std::min(best, std::max(0, std::popcount(s) - 1));
        if (!extra) break;
      }
      const auto answer = Tree::grid(board, cells);
      assert(answer.has_value() == (best < 10));
      if (answer) assert(answer->optimal && answer->value == best);
      if (!req) break;
    }
  }
}

int main() {
  all_tiny_grids();
  compare(0, {}, {});
  compare(1, {{0, 0, 2}}, {0, 0});
  compare(4, {{0, 3, 1}, {1, 3, 1}, {2, 3, 1}}, {0, 1, 2});
  compare(5, {{0, 3, 0}, {0, 3, 1}, {3, 2, 0}, {3, 1, 0}, {0, 2, 0}}, {0, 1, 2, 0});
  compare(5, {{0, 1, 1}, {2, 3, 1}}, {0, 1, 2});
  const auto high = std::numeric_limits<long long>::max() - 3;
  compare(4, {{0, 3, high}, {3, 1, 1}, {3, 2, 1}}, {0, 1, 2});
  bool rejected = false;
  try {
    Tree::solve(2, {{0, 1, -2}}, {0, 1});
  } catch (const std::invalid_argument&) {
    rejected = true;
  }
  assert(rejected);

  std::mt19937 rng(20261227);
  for (int rep = 0; rep < 1200; ++rep) {
    const int n = 1 + rng() % 7, m = rng() % 12, k = rng() % (n + 3);
    Graph edges;
    Ids terminals;
    for (int i = 0; i < m; ++i)
      edges.push_back({int(rng() % n), int(rng() % n), int(rng() % 8)});
    for (int i = 0; i < k; ++i) terminals.push_back(int(rng() % n));
    compare(n, edges, terminals);
  }

  const std::vector<std::string> grid{"..#..", ".....", "..#.."};
  const std::vector<Tree::Cell> cells{{0, 0}, {0, 4}, {2, 0}, {2, 4}};
  auto answer = Tree::grid(grid, cells);
  assert(answer && answer->optimal && answer->value == 8 && answer->edges.size() == 8);
  Graph graph;
  Ids edge_ids;
  for (auto [a, b] : answer->edges) {
    auto [r, c] = a;
    auto [y, x] = b;
    assert(grid.at(r).at(c) != '#' && grid.at(y).at(x) != '#');
    assert(std::abs(r - y) + std::abs(c - x) == 1);
    edge_ids.push_back(int(graph.size()));
    graph.push_back({5 * r + c, 5 * y + x, 1});
  }
  check_tree(15, graph, {0, 4, 10, 14}, {answer->value, edge_ids, answer->optimal});
  assert(!Tree::grid({".#."}, {{0, 0}, {0, 2}}));
  assert(Tree::grid({}, {})->value == 0);
  for (auto bad : {std::vector<std::string>{"#"}, std::vector<std::string>{".", ".."}}) {
    rejected = false;
    try {
      Tree::grid(bad, {{0, 0}});
    } catch (const std::invalid_argument&) {
      rejected = true;
    }
    assert(rejected);
  }

  // 端点数または表サイズで自動的に近似に切り替える。
  for (int n : {11, 100, 9000}) {
    Graph line;
    for (int i = 1; i < n; ++i) line.push_back({i - 1, i, 1});
    Ids ts(n == 9000 ? 10 : n);
    std::iota(ts.begin(), ts.end(), 0);
    ts.back() = n - 1;
    auto r = Tree::solve(n, line, ts);
    assert(r && !r->optimal && r->value == n - 1);
    check_tree(n, line, ts, *r);
  }
}
