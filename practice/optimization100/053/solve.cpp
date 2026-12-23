// 053  短い案内テープ
#include "library/sequence-overlap.hpp"
#include "library/route-window-dp.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, l;
  cin >> n >> l;
  vector<string> s(n);
  for (auto& x : s) cin >> x;
  V p(n + 2);
  iota(p.begin() + 1, p.end() - 1, 0);
  p[0] = p.back() = n;
  RouteWindowDP dp;
  auto z = dp.solve(p, 0, n + 1, [&](int u, int v) {
    if (v == n) return 0;
    if (u == n) return l;
    return l - suffix_prefix_overlap(s[u], s[v]);
  });
  cout << z->cost << endl;
}
