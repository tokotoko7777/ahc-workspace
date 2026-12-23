// 025  補助金のある輸送
#include "library/bellman-ford.hpp"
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
  vector<BellmanFordEdge<ll>> e;
  while (m--) {
    int u, v, c;
    cin >> u >> v >> c;
    e.push_back({u, v, c});
  }
  auto d = bellman_ford(n, e, 0, 1LL << 60);
  if (!d.reachable(n - 1))
    cout << 1000000000;
  else if (!d.shortest_path_exists(n - 1))
    cout << -1000000000;
  else
    cout << d.distance.back();
  cout << endl;
}
