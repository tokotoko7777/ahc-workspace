// 090  定員ぴったりの配達班
#include "library/hungarian.hpp"
#include "library/point-2d.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;
using VL = vector<long long>;
using VI = vector<vector<int>>;
using VV = vector<vector<long long>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k;
  cin >> n >> k;
  int q = n / k;
  vector<Point2D<ll>> p(n), base(k);
  V x(n);
  for (int i = 0; i < n; i++) {
    cin >> p[i].x >> p[i].y;
    x[i] = i % k;
  }
  ll cur = 0;
  for (int pass = 0;; pass++) {
    VI xs(k), ys(k);
    for (int i = 0; i < n; i++) {
      xs[x[i]].push_back(p[i].x);
      ys[x[i]].push_back(p[i].y);
    }
    for (int j = 0; j < k; j++) {
      sort(xs[j].begin(), xs[j].end());
      sort(ys[j].begin(), ys[j].end());
      base[j] = {xs[j][q / 2], ys[j][q / 2]};
    }
    cur = 0;
    for (int i = 0; i < n; i++) cur += manhattan_distance(p[i], base[x[i]]);
    if (pass == 20) break;
    VV c(n, VL(n));
    for (int i = 0; i < n; i++)
      for (int j = 0; j < n; j++) c[i][j] = manhattan_distance(p[i], base[j / q]);
    V y = hungarian_minimum_assignment(c);
    for (int& j : y) j /= q;
    if (y == x) break;
    x = move(y);
  }
  cout << cur << endl;
  for (int j : x) cout << j << " ";
  cout << endl;
}
