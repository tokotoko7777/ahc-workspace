// 063  壁を抜ける配線
#include "library/point-2d.hpp"
#include "library/segment-intersection.hpp"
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
  int n, m;
  cin >> n >> m;
  using Pt = Point2D<ll>;
  vector<Pt> p(n), a(m), b(m);
  for (auto& x : p) cin >> x.x >> x.y;
  V c(m);
  for (int i = 0; i < m; i++) cin >> a[i].x >> a[i].y >> b[i].x >> b[i].y >> c[i];
  ll ans = 1LL << 60;
  for (auto x : p) {
    ll s = 0;
    for (int i = 0; i < m; i++)
      if (segments_intersect(Pt{0, 0}, x, a[i], b[i])) s += c[i];
    ans = min(ans, s);
  }
  cout << ans << endl;
}
