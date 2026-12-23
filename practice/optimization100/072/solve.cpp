// 072  会場を貸し出す
#include "library/coordinate-compression.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;
using VL = vector<long long>;
using PI = pair<int, int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  V a(n), b(n), w(n), times;
  for (int i = 0; i < n; i++) {
    cin >> a[i] >> b[i] >> w[i];
    times.push_back(a[i]);
    times.push_back(b[i]);
  }
  CoordinateCompression<int> c(times);
  vector<vector<PI>> jobs(c.size());
  for (int i = 0; i < n; i++) jobs[c.index(a[i])].emplace_back(c.index(b[i]), w[i]);
  VL dp(c.size());
  for (int i = 0; i < c.size(); i++) {
    if (i) dp[i] = max(dp[i], dp[i - 1]);
    for (auto [j, p] : jobs[i]) dp[j] = max(dp[j], dp[i] + p);
  }
  cout << dp.back() << endl;
}
