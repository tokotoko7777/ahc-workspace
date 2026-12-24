// 070  少数のセンサー
#include "library/coverage-counter.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using VL = vector<long long>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m, k;
  cin >> n >> m >> k;
  VL w(m);
  for (ll& x : w) cin >> x;
  CoverageCounter<ll> cc(w);
  auto s = cc.make_state();
  VI a(n);
  for (auto& v : a) {
    string b;
    cin >> b;
    for (int j = 0; j < m; j++)
      if (b[j] == '1') v.push_back(j);
  }
  ll ans = 0;
  auto dfs = [&](auto&& self, int l, int rem) -> void {
    if (!rem) {
      ans = max(ans, s.covered_weight);
      return;
    }
    for (int i = l; i <= n - rem; i++) {
      for (int j : a[i]) cc.add(s, j);
      self(self, i + 1, rem - 1);
      for (int j : a[i]) cc.remove(s, j);
    }
  };
  dfs(dfs, 0, k);
  cout << ans << endl;
}
