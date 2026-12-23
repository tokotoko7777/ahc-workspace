// 021  往復できる観測基地
#include "library/graph-bfs.hpp"
#include <algorithm>
#include <iostream>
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
  VI back(n);
  for (int i = 0; i < n; i++)
    for (int j : g[i]) back[j].push_back(i);
  V a = graph_bfs(g, 0).distance, b = graph_bfs(back, 0).distance;
  int best = 2 * n;
  for (int i = 1; i < n; i++)
    if (a[i] >= 0 && b[i] >= 0) best = min(best, a[i] + b[i]);
  cout << (best == 2 * n ? -1 : best) << endl;
}
