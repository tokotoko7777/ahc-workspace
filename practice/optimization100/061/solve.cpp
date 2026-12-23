// 061  最も遠い観測塔
#include "library/point-2d.hpp"
#include "library/convex-hull.hpp"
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
  vector<Point2D<ll>> a(n);
  for (auto& p : a) cin >> p.x >> p.y;
  auto h = convex_hull(a);
  ll ans = 0;
  for (auto p : h)
    for (auto q : h) ans = max(ans, squared_distance(p, q));
  cout << ans << endl;
}
