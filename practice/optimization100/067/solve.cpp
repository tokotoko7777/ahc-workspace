// 067  海岸線からの電波
#include "library/integer-square-root.hpp"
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
  ll r;
  cin >> n >> r;
  vector<pair<ll, ll>> a;
  while (n--) {
    ll x, y;
    cin >> x >> y;
    if (abs(y) > r) {
      cout << -1 << endl;
      return 0;
    }
    ll d = floor_integer_square_root(r * r - y * y);
    a.emplace_back(x + d, x - d);
  }
  sort(a.begin(), a.end());
  ll last = -(1LL << 60);
  int ans = 0;
  for (auto [hi, lo] : a)
    if (lo > last) {
      last = hi;
      ++ans;
    }
  cout << ans << endl;
}
