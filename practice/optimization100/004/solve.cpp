// 004  順序指定のある校正作業
#include "library/route-window-dp.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using PI = pair<int, int>;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  VI w(n, V(n));
  for (auto& row : w)
    for (int& v : row) cin >> v;
  vector<PI> req(m);
  for (auto& [a, b] : req) cin >> a >> b;
  V ids(n);
  iota(ids.begin(), ids.end(), 0);
  RouteWindowDP dp;
  auto z = dp.solve_before(ids, 0, n - 1, req, [&](int a, int b) { return w[a][b]; });
  cout << (z ? z->cost : -1) << endl;
}
