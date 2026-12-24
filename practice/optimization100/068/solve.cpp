// 068  倉庫を一つ選ぶ
#include "library/point-2d.hpp"
#include "library/top-k.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m, k;
  cin >> n >> m >> k;
  vector<Point2D<ll>> a(n);
  for (auto& p : a) cin >> p.x >> p.y;
  ll ans = 1LL << 60;
  while (m--) {
    Point2D<ll> q;
    ll v;
    cin >> q.x >> q.y >> v;
    TopK<ll, int> top(k, false);
    for (int i = 0; i < n; i++) top.add(manhattan_distance(a[i], q), i);
    for (auto e : top.entries) v += e.first;
    ans = min(ans, v);
  }
  cout << ans << endl;
}
