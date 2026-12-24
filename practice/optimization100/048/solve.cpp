// 048  回線増強を取り消す
#include "library/range-add-range-maximum.hpp"
#include "library/difference-array.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int t, n;
  cin >> t >> n;
  DifferenceArray<ll> d(t);
  vector<array<int, 3>> a(n);
  for (auto& [l, r, x] : a) {
    cin >> l >> r >> x;
    d.add(l, r, x);
  }
  RangeAddRangeMaximum<ll> s(d.build(), -(1LL << 60));
  ll best = s.all_maximum();
  for (auto [l, r, x] : a) {
    s.add(l, r, -x);
    best = min(best, s.all_maximum());
    s.add(l, r, x);
  }
  cout << best << endl;
}
