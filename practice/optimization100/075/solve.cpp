// 075  隣同士で束ねる
#include "library/cumulative-sum.hpp"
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
  int n;
  cin >> n;
  VL a(n);
  for (ll& x : a) cin >> x;
  CumulativeSum<ll> s(a);
  VV dp(n, VL(n + 1));
  for (int len = 2; len <= n; len++)
    for (int l = 0; l + len <= n; l++) {
      int r = l + len;
      dp[l][r] = 1LL << 60;
      for (int k = l + 1; k < r; k++)
        dp[l][r] = min(dp[l][r], dp[l][k] + dp[k][r] + s.query(l, r));
    }
  cout << dp[0][n] << endl;
}
