// 002  急ぎの立ち寄り先
#include "library/route-utils.hpp"
#include <algorithm>
#include <cmath>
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
  ll x;
  cin >> n >> x;
  VL a(n);
  for (auto& v : a) cin >> v;
  auto d = [](ll a, ll b) { return abs(a - b); };
  ll ans = 1LL << 60;
  for (int i = 1; i < n; i++) ans = min(ans, route_insertion_delta(a, i, x, d));
  cout << ans << endl;
}
