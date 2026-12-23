// 042  正方形の湿地保全区
#include "library/cumulative-sum-2d.hpp"
#include "library/binary-search-answer.hpp"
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
  ll b;
  cin >> b;
  VV a(h, VL(w));
  for (auto& r : a)
    for (ll& x : r) cin >> x;
  CumulativeSum2D<ll> s(a);
  auto ok = [&](int k) {
    for (int i = k; i <= h; i++)
      for (int j = k; j <= w; j++)
        if (s.query(i - k, j - k, i, j) <= b) return true;
    return false;
  };
  cout << binary_search_last_true(0, min(h, w) + 1, ok) << endl;
}
