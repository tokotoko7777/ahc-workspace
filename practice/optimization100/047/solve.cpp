// 047  最も静かな録音枠
#include "library/sliding-window-minimum.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k;
  cin >> n >> k;
  V a(n);
  for (int& x : a) cin >> x;
  auto v = sliding_window_maximum(a, k);
  cout << *min_element(v.begin(), v.end()) << endl;
}
