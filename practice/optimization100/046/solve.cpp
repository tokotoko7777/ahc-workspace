// 046  閉館中の最長メンテナンス
#include "library/interval-union.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using PI = pair<int, int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int t, n;
  cin >> t >> n;
  vector<PI> a(n);
  for (auto& [l, r] : a) cin >> l >> r;
  int prev = 0, best = 0;
  for (auto [l, r] : merge_half_open_intervals(a)) {
    best = max(best, l - prev);
    prev = r;
  }
  cout << max(best, t - prev) << endl;
}
