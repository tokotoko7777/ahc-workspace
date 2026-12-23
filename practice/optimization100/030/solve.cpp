// 030  経由地の訪問順も決める
#include "library/graph-bfs.hpp"
#include "library/route-window-dp.hpp"
#include <algorithm>
#include <iostream>
#include <optional>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  VI g(n);
  while (m--) {
    int u, v;
    cin >> u >> v;
    g[u].push_back(v);
  }
  int k;
  cin >> k;
  V p(k + 2);
  for (int i = 1; i <= k; i++) cin >> p[i];
  p.back() = n - 1;
  VI d(n);
  for (int x : p) d[x] = graph_bfs(g, x).distance;
  RouteWindowDP dp;
  auto res = dp.solve(p, 0, k + 1, [&](int u, int v) -> optional<int> {
    if (d[u][v] < 0) return nullopt;
    return d[u][v];
  });
  cout << (res ? res->cost : -1) << endl;
}
