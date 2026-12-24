// 008  運転手の最長担当距離
#include "library/binary-search-answer.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using VL = vector<long long>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k;
  cin >> n >> k;
  VL a(n);
  for (auto& x : a) cin >> x;
  auto ok = [&](ll cap) {
    int cnt = 1;
    ll now = 0;
    for (ll x : a) {
      if (x > cap) return false;
      if (now + x > cap) ++cnt, now = 0;
      now += x;
    }
    return cnt <= k;
  };
  cout << binary_search_first_true(0LL, accumulate(a.begin(), a.end(), 0LL), ok) << endl;
}
