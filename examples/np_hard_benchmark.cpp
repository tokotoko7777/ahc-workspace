// g++ -std=gnu++23 -O2 examples/np_hard_benchmark.cpp -o bench && ./bench
// 各問 32 ケースで探索上限 0 と既定値を比較。入力生成を除き、解の復元を含めて測る。
#include "../library/steiner-tree.hpp"
#include "../library/maximum-clique.hpp"
#include "../library/graph-coloring.hpp"
#include "../library/max-cut.hpp"
#include "../library/set-cover.hpp"
#include "../library/bin-packing.hpp"
#include "../library/makespan.hpp"
#include "../library/traveling-salesman.hpp"
#include "../library/knapsack.hpp"
#include "../library/shortest-superstring.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct Stats {
  int improved = 0, proven = 0;
  std::vector<long long> times[2];

  template<class Solver>
  void run(bool maximize, Solver solve) {
    using Clock = std::chrono::steady_clock;
    // キャッシュの温まり方を揃えるため、ケースごとに順を入れ替え、各 5 回の中央値を使う。
    std::array<long long, 5> sample[2];
    auto timed = [&](bool full, int i) {
      auto start = Clock::now();
      auto result = solve(full);
      auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start);
      sample[full][i] = ns.count();
      return result;
    };
    for (int i = 0; i < 5; ++i) {
      bool first = (times[0].size() + i) % 2;
      auto a = timed(first, i);
      auto b = timed(!first, i);
      const auto& fast = first ? b : a;
      const auto& normal = first ? a : b;
      if (fast.value != normal.value) {
        if (fast.optimal || (normal.value > fast.value) != maximize)
          throw std::logic_error("inconsistent objective");
        if (i == 0) ++improved;
      }
      if (i == 0) proven += normal.optimal;
    }
    for (int f = 0; f < 2; ++f) {
      std::sort(sample[f].begin(), sample[f].end());
      times[f].push_back(sample[f][2]);
    }
  }

  void show(const char* name) {
    std::cout << name << ',' << times[0].size() << ',' << improved << ',' << proven;
    for (auto& t : times) {
      std::sort(t.begin(), t.end());
      std::cout << ',' << (t[(t.size() - 1) / 2] + t[t.size() / 2]) / 2000.0;
    }
    std::cout << '\n';
  }
};
}  // namespace

int main() {
  std::mt19937 rng(20261227);
  auto draw = [&](int n) -> int { return rng() % n; };
  std::array<Stats, 10> stats;
  for (int rep = 0; rep < 32; ++rep) {
    // 格子は全域が連結。端点を重複なしで選ぶ。
    std::vector<std::string> grid(20, std::string(20, '.'));
    std::vector<SteinerTree::Cell> cells;
    while (cells.size() < 8) {
      SteinerTree::Cell p{draw(20), draw(20)};
      if (std::find(cells.begin(), cells.end(), p) == cells.end()) cells.push_back(p);
    }
    stats[0].run(false, [&](bool full) {
      return (full ? SteinerTree::grid(grid, cells) : SteinerTree::grid(grid, cells, 0)).value();
    });
    auto graph = [&](int n, int pct) {
      std::vector<std::pair<int, int>> edges;
      for (int v = 1; v < n; ++v)
        for (int u = 0; u < v; ++u)
          if (draw(100) < pct) edges.emplace_back(u, v);
      return edges;
    };
    auto dense = graph(40, 65);
    stats[1].run(true, [&](bool full) {
      return full ? MaximumClique::solve(40, dense) : MaximumClique::solve(40, dense, 0);
    });
    auto conflict = graph(26, 40);
    stats[2].run(false, [&](bool full) {
      return full ? GraphColoring::solve(26, conflict) : GraphColoring::solve(26, conflict, 0);
    });
    std::vector<MaxCut::Edge> edges;
    for (auto [u, v] : graph(18, 45)) edges.emplace_back(u, v, 1 + draw(20));
    stats[3].run(true, [&](bool full) {
      return full ? MaxCut::solve(18, edges) : MaxCut::solve(18, edges, 0);
    });
    std::vector<std::vector<int>> sets(28);
    std::vector<long long> cost(28);
    for (int i = 0; i < 28; ++i) {
      cost[i] = 1 + draw(20);
      for (int j = 0; j < 20; ++j)
        if (i == j || draw(100) < 25) sets[i].push_back(j);
    }
    stats[4].run(false, [&](bool full) {
      return (full ? SetCover::solve(20, sets, cost) : SetCover::solve(20, sets, cost, 0)).value();
    });
    std::vector<long long> sizes(16), jobs(14);
    for (auto& s : sizes) s = 10 + draw(51);
    for (auto& d : jobs) d = 10 + draw(91);
    stats[5].run(false, [&](bool full) {
      return (full ? BinPacking::solve(sizes, 100) : BinPacking::solve(sizes, 100, 0)).value();
    });
    stats[6].run(false, [&](bool full) {
      return full ? Makespan::solve(jobs, 4) : Makespan::solve(jobs, 4, 0);
    });
    std::vector<std::pair<int, int>> xy(13);
    for (auto& [x, y] : xy) x = draw(1000), y = draw(1000);
    std::vector<std::vector<long long>> dist(13, std::vector<long long>(13));
    for (int i = 0; i < 13; ++i)
      for (int j = 0; j < 13; ++j)
        dist[i][j] = std::abs(xy[i].first - xy[j].first) + std::abs(xy[i].second - xy[j].second);
    stats[7].run(false, [&](bool full) {
      return full ? TravelingSalesman::solve(dist) : TravelingSalesman::solve(dist, 0);
    });
    std::vector<Knapsack::Item> items;
    for (int i = 0; i < 60; ++i) items.push_back({1 + draw(50), 1 + draw(100)});
    stats[8].run(true, [&](bool full) {
      return full ? Knapsack::solve(items, 500) : Knapsack::solve(items, 500, 0);
    });
    std::vector<std::string> words(10, std::string(6, 'a'));
    for (auto& s : words)
      for (char& c : s) c = char('a' + draw(3));
    stats[9].run(false, [&](bool full) {
      return full ? ShortestSuperstring::solve(words) : ShortestSuperstring::solve(words, 0);
    });
  }
  const char* names[] = {"SteinerTree", "MaximumClique", "GraphColoring", "MaxCut", "SetCover",
                         "BinPacking", "Makespan", "TravelingSalesman", "Knapsack", "ShortestSuperstring"};
  std::cout << "problem,cases,improved,proven,fast_median_us,default_median_us\n";
  for (int i = 0; i < 10; ++i) stats[i].show(names[i]);
}
