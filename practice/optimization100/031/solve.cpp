// 031  井戸と水道管
#include "library/kruskal.hpp"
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
  vector<KruskalEdge<ll>> e;
  for (int i = 0; i < n; i++) {
    int x;
    cin >> x;
    e.push_back({i, n, x});
  }
  while (m--) {
    int u, v, w;
    cin >> u >> v >> w;
    e.push_back({u, v, w});
  }
  cout << kruskal(n + 1, e).total_cost << endl;
}
