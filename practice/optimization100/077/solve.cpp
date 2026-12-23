// 077  長距離トラックの給油
#include "library/sliding-window-minimum.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k;
  cin >> n >> k;
  V p(k - 1, 1000001);
  while (n--) {
    int v;
    cin >> v;
    p.push_back(v);
  }
  auto v = sliding_window_minimum(p, k);
  cout << accumulate(v.begin(), v.end(), 0LL) << endl;
}
