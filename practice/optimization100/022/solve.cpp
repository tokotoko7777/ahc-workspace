// 022  特典を使える高速道路
#include "library/dijkstra.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  vector<vector<pair<int, ll>>> g(2 * n);
  while (m--) {
    int u, v;
    ll c;
    cin >> u >> v >> c;
    g[u].push_back({v, c});
    g[u + n].push_back({v + n, c});
    g[u].push_back({v + n, c / 2});
  }
  auto d = dijkstra(g, 0, 1LL << 60);
  cout << (d.reachable(2 * n - 1) ? d.distance.back() : -1) << endl;
}
