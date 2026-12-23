// 005  2本の搬送列を合流
#include "library/route-merge-dp.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  V a(n), b(m);
  for (int& x : a) cin >> x;
  for (int& x : b) cin >> x;
  RouteMergeDP dp;
  cout << dp.solve(0, a, b, 0, [](int x, int y) { return abs(x - y); })->cost << endl;
}
