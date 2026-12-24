// 078  検査順の優先度
#include "library/cumulative-sum.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using VL = vector<long long>;
using PI = pair<int, int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  vector<PI> a(n);
  for (auto& [t, w] : a) cin >> t >> w;
  sort(a.begin(), a.end(),
       [](PI u, PI v) { return u.first * v.second < v.first * u.second; });
  VL t;
  for (auto p : a) t.push_back(p.first);
  CumulativeSum<ll> s(t);
  ll ans = 0;
  for (int i = 0; i < n; i++) ans += a[i].second * s.query(0, i + 1);
  cout << ans << endl;
}
