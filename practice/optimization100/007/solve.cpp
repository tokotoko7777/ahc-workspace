// 007  特急券を使う区間
#include "library/route-utils.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using VL = vector<long long>;
using PI = pair<int, int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k;
  cin >> n >> k;
  vector<PI> a(n);
  for (auto& [x, y] : a) cin >> x >> y;
  auto d = [](PI p, PI q) -> ll { return abs(p.first - q.first) + abs(p.second - q.second); };
  ll total = route_length(a, d);
  VL s(n);
  for (int i = 1; i < n; i++) s[i] = s[i - 1] + d(a[i - 1], a[i]);
  ll ans = total;
  for (int i = k; i < n; i++) ans = min(ans, total - s[i] + s[i - k] + d(a[i - k], a[i]));
  cout << ans << endl;
}
