// 050  二つの倉庫への仕分け
#include "library/fenwick-tree.hpp"
#include "library/binary-search-answer.hpp"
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
  int n, q;
  cin >> n >> q;
  VL a(n);
  for (ll& x : a) cin >> x;
  FenwickTree<ll> f(a);
  ll ans = 0;
  while (q--) {
    int i;
    ll v;
    cin >> i >> v;
    f.add(i, v - a[i]);
    a[i] = v;
    ll tot = f.prefix_sum(n);
    if (!tot) continue;
    int j = binary_search_first_true(0, n, [&](int p) { return 2 * f.prefix_sum(p) >= tot; });
    ans += min(2 * f.prefix_sum(j) - tot, tot - 2 * f.prefix_sum(j - 1));
  }
  cout << ans << endl;
}
