// 037  無制限の作業班
#include "library/topological-sort.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using VL = vector<long long>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  VL a(n), end(n);
  for (auto& x : a) cin >> x;
  VI g(n);
  while (m--) {
    int u, v;
    cin >> u >> v;
    g[u].push_back(v);
  }
  auto z = topological_sort(g);
  if (!z.is_dag()) {
    cout << -1 << endl;
    return 0;
  }
  for (int u : z.order) {
    end[u] += a[u];
    for (int v : g[u]) end[v] = max(end[v], end[u]);
  }
  cout << *max_element(end.begin(), end.end()) << endl;
}
