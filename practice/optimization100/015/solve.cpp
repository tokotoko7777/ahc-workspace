// 015  採算の取れる研究計画
#include "library/max-flow.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  MaxFlow<ll> f(n + 2);
  ll base = 0;
  for (int i = 0; i < n; i++) {
    ll x;
    cin >> x;
    if (x > 0)
      f.add_edge(n, i, x), base += x;
    else
      f.add_edge(i, n + 1, -x);
  }
  while (m--) {
    int u, v;
    cin >> u >> v;
    f.add_edge(u, v, base + 1);
  }
  cout << base - f.flow(n, n + 1) << endl;
}
