// 100  二人で回る巡回セールスマン
#include "library/route-utils.hpp"
#include "library/route-window-dp.hpp"
#include "library/point-2d.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int n;
  cin >> n;
  int q = n / 2;
  vector<Point2D<ll>> p(n + 1);
  for (int i = 0; i < n; i++) cin >> p[i].x >> p[i].y;
  // n は倉庫。前後の倉庫は交換しない。
  auto d = [&](int u, int v) { return manhattan_distance(p[u], p[v]); };
  V a(q + 2, n), b = a;
  iota(a.begin() + 1, a.end() - 1, 0);
  iota(b.begin() + 1, b.end() - 1, q);
  RouteWindowDP dp;
  int k = min(7, q);
  auto repair = [&](V& route) {
    for (int l = 0; l + k <= q; l++) {
      auto order = dp.solve(route, l, l + k + 1, d);
      order->apply(route);
    }
  };
  auto diff = [&](const V& r, int i, int v) {
    return d(r[i - 1], v) + d(v, r[i + 1]) - d(r[i - 1], r[i]) - d(r[i], r[i + 1]);
  };
  for (int pass = 0; pass <= 12; pass++) {
    repair(a);
    repair(b);
    if (pass == 12) break;
    ll u = route_length(a, d), v = route_length(b, d), best = max(u, v);
    int x = -1, y = -1;
    for (int i = 1; i <= q; i++)
      for (int j = 1; j <= q; j++) {
        ll cost = max(u + diff(a, i, b[j]), v + diff(b, j, a[i]));
        if (cost < best) {
          best = cost;
          x = i;
          y = j;
        }
      }
    if (x < 0) break;
    swap(a[x], b[y]);
  }
  cout << max(route_length(a, d), route_length(b, d)) << endl;
  for (auto v : {a, b}) {
    for (int j = 1; j <= q; j++) cout << v[j] << " ";
    cout << endl;
  }
}
