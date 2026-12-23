// 049  最短の募金期間
#include "library/cumulative-sum.hpp"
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
  int n;
  ll b;
  cin >> n >> b;
  VL a(n);
  for (ll& x : a) cin >> x;
  CumulativeSum<ll> s(a);
  int best = n + 1, r = 0;
  for (int l = 0; l < n; l++) {
    while (r < n && s.query(l, r) < b) ++r;
    if (s.query(l, r) >= b) best = min(best, r - l);
  }
  cout << (best > n ? -1 : best) << endl;
}
