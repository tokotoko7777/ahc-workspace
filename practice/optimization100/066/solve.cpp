// 066  移動相談所の開設費
#include "library/coordinate-compression.hpp"
#include "library/fenwick-tree.hpp"
#include <algorithm>
#include <iostream>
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
  V a(n);
  for (auto& x : a) cin >> x;
  CoordinateCompression<int> c(a);
  int m = c.size();
  FenwickTree<ll> num(m), sum(m);
  ll ans = 0;
  for (int i = 0; i < n; i++) {
    int j = c.index(a[i]);
    num.add(j, 1);
    sum.add(j, a[i]);
    int l = -1, r = m - 1;
    while (l + 1 < r) {
      int mid = (l + r) / 2;
      if (num.prefix_sum(mid + 1) * 2 >= i + 1)
        r = mid;
      else
        l = mid;
    }
    ll x = c.value(r);
    ans += x * num.query(0, r) - sum.query(0, r) + sum.query(r, m) - x * num.query(r, m);
  }
  cout << ans << endl;
}
