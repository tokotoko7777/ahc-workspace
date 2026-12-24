// 069  救急拠点の最悪距離
#include "library/farthest-point-sampling.hpp"
#include "library/point-2d.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k;
  cin >> n >> k;
  vector<Point2D<ll>> a(n);
  for (auto& p : a) cin >> p.x >> p.y;
  auto d = [&](int i, int j) { return manhattan_distance(a[i], a[j]); };
  auto v = farthest_point_sampling(n, k, d);
  ll ans = 0;
  for (int i = 0; i < n; i++) {
    ll z = 1LL << 60;
    for (int j : v) z = min(z, d(i, j));
    ans = max(ans, z);
  }
  cout << ans << endl;
  for (int j : v) cout << j << " ";
  cout << endl;
}
