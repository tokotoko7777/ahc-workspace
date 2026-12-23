// 041  屋外ステージの場所
#include "library/cumulative-sum-2d.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using VL = vector<long long>;
using VV = vector<vector<long long>>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int h, w;
  cin >> h >> w;
  int p, q;
  cin >> p >> q;
  VV a(h, VL(w));
  for (auto& r : a)
    for (ll& x : r) cin >> x;
  CumulativeSum2D<ll> s(a);
  ll best = -(1LL << 60);
  for (int y = p; y <= h; y++)
    for (int x = q; x <= w; x++) best = max(best, s.query(y - p, x - q, y, x));
  cout << best << endl;
}
