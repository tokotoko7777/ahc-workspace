// 079  空振りする探査機
#include "library/probability-move-dp.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using V = vector<int>;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k, t;
  cin >> n >> k >> t;
  V l(n + 1), r(n + 1);
  for (int i = 0; i <= n; i++) {
    l[i] = max(0, i - 1);
    r[i] = min(n, i + 1);
  }
  double best = 0;
  while (k--) {
    string s;
    cin >> s;
    ProbabilityMoveDP<> dp(n + 1, 0);
    double z = 0;
    for (char c : s) z += dp.step(c == 'L' ? l : r, 0.5, n);
    best = max(best, z);
  }
  cout << ll(best * (1LL << t)) << endl;
}
