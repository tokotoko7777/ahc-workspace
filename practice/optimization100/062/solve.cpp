// 062  三角形の展示広場
#include "library/point-2d.hpp"
#include "library/convex-hull.hpp"
#include <algorithm>
#include <cmath>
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
  vector<Point2D<ll>> a(n);
  for (auto& p : a) cin >> p.x >> p.y;
  auto h = convex_hull(a);
  ll ans = 0;
  for (auto p : h)
    for (auto q : h)
      for (auto r : h) ans = max(ans, abs(cross(p, q, r)));
  cout << ans << endl;
}
