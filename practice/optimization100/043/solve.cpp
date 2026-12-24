// 043  広告を1枚取り外す
#include "library/difference-array-2d.hpp"
#include "library/cumulative-sum-2d.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int h, w;
  cin >> h >> w;
  int n;
  cin >> n;
  vector<array<int, 4>> r(n);
  DifferenceArray2D<int> f(h, w);
  for (auto& [a, b, c, d] : r) {
    cin >> a >> b >> c >> d;
    f.add(a, b, c, d, 1);
  }
  auto x = f.build();
  int total = 0;
  for (auto& v : x)
    for (int& u : v) {
      total += u > 0;
      u = (u == 1);
    }
  CumulativeSum2D<int> s(x);
  int best = 0;
  for (auto [a, b, c, d] : r) best = max(best, total - s.query(a, b, c, d));
  cout << best << endl;
}
