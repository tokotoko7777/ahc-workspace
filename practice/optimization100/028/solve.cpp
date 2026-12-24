// 028  工事中の連絡路
#include "library/safe-interval-path.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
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
  int t, k;
  cin >> t >> k;
  SafeIntervalPath s(n, t);
  while (k--) {
    int u, v, a, b;
    cin >> u >> v >> a >> b;
    s.block_edge(u, v, a, b);
  }
  auto p = s.find(g, 0, n - 1, 0, t, 0);
  cout << (p.empty() ? -1 : p.back().first) << endl;
}
