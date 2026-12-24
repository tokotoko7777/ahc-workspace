// 001  巡回セールスマン問題
#include "library/route-utils.hpp"
#include "library/route-window-dp.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  int n;
  cin >> n;
  V x(n), y(n);
  for (int i = 0; i < n; i++) cin >> x[i] >> y[i];
  auto d = [&](int a, int b) -> ll { return abs(x[a] - x[b]) + abs(y[a] - y[b]); };
  V tour(n + 1);
  iota(tour.begin(), tour.begin() + n, 0);
  if (n <= 16) {
    RouteWindowDP dp;
    auto result = dp.solve(tour, 0, n, d);
    result->apply(tour);
  } else {
    // 最近傍で初期解を作る。両端の0は動かさない。
    for (int i = 1; i < n; i++) {
      int best = i;
      for (int j = i + 1; j < n; j++)
        if (d(tour[i - 1], tour[j]) < d(tour[i - 1], tour[best])) best = j;
      swap(tour[i], tour[best]);
    }
    for (int pass = 0; pass < 40; ++pass) {
      ll best = 0;
      int l = -1, r = -1;
      for (int i = 1; i < n; i++)
        for (int j = i + 1; j < n; j++) {
          ll delta = route_reverse_delta(tour, i, j, d);
          if (delta < best) best = delta, l = i, r = j;
        }
      if (l < 0) break;
      reverse(tour.begin() + l, tour.begin() + r + 1);
    }
  }
  cout << route_length(tour, d) << endl;
  for (int i = 0; i <= n; i++) cout << tour[i] << (i == n ? '\n' : ' ');
}
