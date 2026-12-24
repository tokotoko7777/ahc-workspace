// 032  通信出力の上限
#include "library/dsu.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  vector<array<int, 3>> e(m);
  for (auto& [w, u, v] : e) cin >> u >> v >> w;
  int k;
  cin >> k;
  sort(e.begin(), e.end());
  Dsu g(n);
  int ans = 0;
  for (auto [w, u, v] : e) {
    if (g.component_count() <= k) break;
    g.unite(u, v);
    ans = w;
  }
  cout << ans << endl;
}
