// 073  締切までの一日仕事
#include "library/dsu.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;
using PI = pair<int, int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  vector<PI> a(n);
  for (auto& [w, d] : a) cin >> d >> w;
  sort(a.rbegin(), a.rend());
  Dsu days(n + 1);
  V left(n + 1);
  iota(left.begin(), left.end(), 0);
  ll ans = 0;
  for (auto [w, d] : a) {
    int t = left[days.leader(d)];
    if (t == 0) continue;
    ans += w;
    int v = left[days.leader(t - 1)];
    days.unite(t, t - 1);
    left[days.leader(t)] = v;
  }
  cout << ans << endl;
}
