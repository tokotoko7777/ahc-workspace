// 076  増設する生産ライン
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
  int n;
  ll k;
  cin >> n >> k;
  VL a(n);
  for (ll& v : a) cin >> v;
  auto count = [](ll p, ll x) { return (p / x + 1) / 2; };
  ll price = binary_search_first_true(0LL, 2000 * k, [&](ll p) {
    ll z = 0;
    for (ll x : a) z += count(p, x);
    return z >= k;
  });
  ll ans = 0;
  for (ll x : a) {
    ll z = count(price - 1, x);
    ans += x * z * z;
    k -= z;
  }
  cout << ans + k * price << endl;
}
