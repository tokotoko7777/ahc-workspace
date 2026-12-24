// 009  夜間だけの経路修復
#include "library/route-window-dp.hpp"
#include "library/route-utils.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  VI w(n, V(n));
  for (auto& r : w)
    for (int& x : r) cin >> x;
  V a(n);
  iota(a.begin(), a.end(), 0);
  auto d = [&](int i, int j) -> ll { return w[i][j]; };
  int l, r;
  cin >> l >> r;
  RouteWindowDP dp;
  dp.solve(a, l, r, d)->apply(a);
  cout << route_length(a, d) << endl;
}
