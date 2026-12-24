// 074  二隻に積み分ける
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
  cin >> n;
  VL a{0}, b{0};
  ll total = 0;
  for (int i = 0; i < n; i++) {
    ll w;
    cin >> w;
    total += w;
    auto& v = i < n / 2 ? a : b;
    for (int j = int(v.size()) - 1; j >= 0; --j) v.push_back(v[j] + w);
  }
  sort(b.begin(), b.end());
  ll best = 0;
  for (ll x : a)
    if (2 * x <= total) {
      int j = binary_search_last_true(0, int(b.size()), [&](int j) {
        return j < int(b.size()) && 2 * (x + b[j]) <= total;
      });
      best = max(best, x + b[j]);
    }
  cout << total - best << endl;
}
