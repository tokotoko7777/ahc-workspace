// 059  立ち寄れる幅のある足場
#include "library/segment-tree.hpp"
#include <algorithm>
#include <iostream>
#include <set>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;
using VL = vector<long long>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  V d(n), c(n);
  for (int i = 0; i < n; i++) cin >> d[i] >> c[i];
  ll inf = 1LL << 60;
  auto tree = make_segment_tree(VL(n, inf), inf, [](ll x, ll y) { return min(x, y); });
  tree.set(n - 1, c.back());
  for (int i = n - 2; i >= 0; i--)
    tree.set(i, c[i] + tree.query(i + 1, min(n, i + d[i] + 1)));
  cout << tree.query(0, 1) << endl;
}
