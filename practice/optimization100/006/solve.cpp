// 006  一方通行の寄り道修正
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
  ll best = 0;
  for (int i = 1; i < n - 1; ++i)
    for (int j = 1; j < n - 1; ++j) best = min(best, route_relocate_delta(a, i, j, d));
  cout << route_length(a, d) + best << endl;
}
