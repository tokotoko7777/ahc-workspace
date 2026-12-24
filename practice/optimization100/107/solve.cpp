// 107  残土輸送の配車と空車回送
#include "library/min-cost-flow.hpp"
#include "library/route-utils.hpp"
#include "library/simulated-annealing.hpp"
#include "library/best-keeper.hpp"
#include "library/point-2d.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int n, cap;
  cin >> n >> cap;
  vector<Point2D<int>> p(n + 1);
  V a(n);
  int total = 0;
  for (int i = 0; i < n; i++) {
    cin >> p[i].x >> p[i].y >> a[i];
    total += max(a[i], 0);
  }
  auto d = [&](int u, int v) { return manhattan_distance(p[u], p[v]); };
  struct Trip {
    int u, v, q;
  };
  auto plan = [&](bool flow) {
    vector<Trip> tr{{n, n, 0}};
    auto add = [&](int i, int j, int x) {
      for (; x > 0; x -= cap) tr.push_back({i, j, min(x, cap)});
    };
    if (flow) {
      // ① 輸送量の割当。元の辺IDから最終的に流れた量を読む。
      MinCostFlow<int, ll> f(n + 2);
      V ids;
      for (int i = 0; i < n; i++)
        if (a[i] > 0) {
          f.add_edge(n, i, a[i], 0);
          for (int j = 0; j < n; j++)
            if (a[j] < 0) ids.push_back(f.add_edge(i, j, total, d(i, j)));
        } else
          f.add_edge(i, n + 1, -a[i], 0);
      f.flow(n, n + 1, total);
      for (int id : ids) {
        auto e = f.get_edge(id);
        add(e.from, e.to, e.flow);
      }
    } else {
      V v = a;
      for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
          if (v[i] > 0 && v[j] < 0) {
            int q = min(v[i], -v[j]);
            add(i, j, q);
            v[i] -= q;
            v[j] += q;
          }
    }
    // ② 積載中の費用は便の順番に依存しない。
    int b = int(tr.size()) - 1;
    V x(b + 2);
    iota(x.begin() + 1, x.end() - 1, 1);
    auto link = [&](int i, int j) { return 20 * d(tr[i].v, tr[j].u); };
    int cur = route_length(x, link);
    for (auto z : tr) cur += (20 + z.q) * d(z.u, z.v);
    BestKeeper<int, V> best(cur, x, false);
    mt19937 rng(107);
    SimulatedAnnealing sa(2100, 1, 1);
    for (int s = 0; s < 12000; s++) {
      int l = 1 + rng() % b, r = 1 + rng() % b;
      int diff = route_relocate_delta(x, l, r, link);
      if (!sa.accept(-diff, s / 12000.0)) continue;
      if (l < r) rotate(x.begin() + l, x.begin() + l + 1, x.begin() + r + 1);
      if (l > r) rotate(x.begin() + r, x.begin() + l, x.begin() + l + 1);
      cur += diff;
      best.update(cur, x);
    }
    vector<Trip> order;
    for (int i : best.best_state)
      if (i) order.push_back(tr[i]);
    return pair{best.best_score, order};
  };
  auto a1 = plan(false), a2 = plan(true);
  auto& ans = a1.first <= a2.first ? a1 : a2;
  cout << ans.first << endl << ans.second.size() << endl;
  for (auto z : ans.second) cout << z.u << " " << z.v << " " << z.q << endl;
}
