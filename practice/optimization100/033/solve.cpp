// 033  三つの集落の集合地点
#include "library/lowest-common-ancestor.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using VI = vector<vector<int>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  VI g(n);
  for (int i = 1; i < n; i++) {
    int u, v;
    cin >> u >> v;
    g[u].push_back(v);
    g[v].push_back(u);
  }
  LowestCommonAncestor lca(g);
  int q;
  cin >> q;
  ll ans = 0;
  while (q--) {
    int a, b, c;
    cin >> a >> b >> c;
    ans += (lca.distance(a, b) + lca.distance(b, c) + lca.distance(c, a)) / 2;
  }
  cout << ans << endl;
}
