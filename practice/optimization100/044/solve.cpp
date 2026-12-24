// 044  井戸を囲む長方形
#include "library/largest-empty-rectangle.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  struct Rect {
    int left, bottom, right, top;
    ll area() const { return 1LL * (right - left) * (top - bottom); }
  };
  int w, h, x, y, m;
  cin >> w >> h >> x >> y >> m;
  vector<Rect> r(m);
  for (auto& v : r) cin >> v.left >> v.bottom >> v.right >> v.top;
  cout << largest_empty_rectangle(Rect{0, 0, w, h}, x, y, r).area() << endl;
}
