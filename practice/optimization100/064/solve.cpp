// 064  全員が使える作業区画
#include "library/axis-aligned-rectangle.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  using R = AxisAlignedRectangle<int>;
  vector<R> a(n), pre(n + 1);
  pre[0] = {-1000000, -1000000, 1000000, 1000000};
  auto meet = [](R p, R q) {
    return R{max(p.left, q.left), max(p.bottom, q.bottom), min(p.right, q.right),
             min(p.top, q.top)};
  };
  for (int i = 0; i < n; i++) {
    auto& x = a[i];
    cin >> x.left >> x.bottom >> x.right >> x.top;
    pre[i + 1] = meet(pre[i], x);
  }
  ll ans = 0;
  R right = pre[0];
  for (int i = n - 1; i >= 0; i--) {
    R z = meet(pre[i], right);
    if (z.is_valid()) ans = max(ans, z.area());
    right = meet(right, a[i]);
  }
  cout << ans << endl;
}
