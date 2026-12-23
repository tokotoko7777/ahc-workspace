// 038  一方通行の宝探し
#include "library/strongly-connected-components.hpp"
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
  VL w(n);
  for (auto& x : w) cin >> x;
  VI g(n);
  while (m--) {
    int u, v;
    cin >> u >> v;
    g[u].push_back(v);
  }
  auto s = strongly_connected_components(g);
  VL dp(s.component_count());
  for (int i = 0; i < s.component_count(); i++) {
    for (int u : s.groups[i]) dp[i] += w[u];
    for (int u : s.groups[i])
      for (int v : g[u])
        if (int j = s.component_id[v]; j != i) dp[j] = max(dp[j], dp[i]);
  }
  cout << *max_element(dp.begin(), dp.end()) << endl;
}
