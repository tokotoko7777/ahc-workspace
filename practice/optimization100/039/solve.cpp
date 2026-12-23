// 039  時計のずれ幅
#include "library/weighted-dsu.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using VL = vector<long long>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  WeightedDsu<ll> g(n);
  while (m--) {
    int u, v, d;
    cin >> u >> v >> d;
    if (!g.unite(u, v, d)) {
      cout << -1 << endl;
      return 0;
    }
  }
  VL lo(n), hi(n);
  ll ans = 0;
  for (int i = 0; i < n; i++) {
    int j = g.leader(i);
    ll x = g.potential(i);
    lo[j] = min(lo[j], x);
    hi[j] = max(hi[j], x);
    ans = max(ans, hi[j] - lo[j]);
  }
  cout << ans << endl;
}
