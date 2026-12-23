// 071  遠征のかばん
#include "library/chmin-chmax.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, w;
  cin >> n >> w;
  V dp(w + 1);
  while (n--) {
    int x, y;
    cin >> x >> y;
    for (int j = w; j >= x; j--) chmax(dp[j], dp[j - x] + y);
  }
  cout << dp[w] << endl;
}
